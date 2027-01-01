import std;
import boost.ut;
import opensf.ktl.deferred;
import opensf.ktl.queues;
import opensf.ktl.quota;

using boost::ut::expect;
using boost::ut::fatal;

namespace
{
    struct Item
    {
        unsigned key;
        KListEntry link{};

        unsigned GetAsyncOrderedGateKey() const { return key; }
        unsigned GetNextAsyncOrderedGateKey() const { return key + 1; }
    };

    struct QuotaGate final : KQuotaGate
    {
        std::uint32_t GetNumberOfWaiters()
        {
            std::lock_guard guard(_ThisLock);
            return _Waiters.Count();
        }
    };

    void WaitForWaiters(auto& queue, unsigned count)
    {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (queue.GetNumberOfWaiters() != count && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::yield();
        }
        expect(queue.GetNumberOfWaiters() == count) << fatal;
    }
}

void CheckAsyncQueue()
{
    using Queue = KAsyncQueue<Item, 2>;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    Item low{1}, high{2}, another{3};
    Queue::SPtr queue;
    expect(ktl::status::succeeded(Queue::Create(KTL_TAG_TEST, allocator, ktl::LinkOffset(&low, &Item::link), queue))) << fatal;
    KSynchronizer stopped;
    expect(queue->Activate(nullptr, stopped) == ktl::status::pending) << fatal;
    Queue::DequeueOperation::SPtr operation;
    expect(ktl::status::succeeded(queue->CreateDequeueOperation(operation))) << fatal;

    queue->PauseDequeue();
    auto pending = operation->StartDequeueAsync(nullptr);
    WaitForWaiters(*queue, 1);
    expect(queue->Enqueue(low) == ktl::status::success && queue->Enqueue(high, 0) == ktl::status::success) << fatal;
    expect(!pending.IsReady() && queue->GetNumberOfQueuedItems() == 2);
    queue->ResumeDequeue();
    expect(ktl::SyncAwait(pending) == ktl::status::success && &operation->GetDequeuedItem() == &high) << fatal;
    expect(queue->Enqueue(high, 0) == ktl::status::success && queue->Enqueue(another) == ktl::status::success) << fatal;

    std::vector<unsigned> dropped;
    Queue::DroppedItemCallback drop([&](Queue&, Item& item) { dropped.push_back(item.key); });
    expect(queue->CancelAllEnqueued(drop) == ktl::status::success) << fatal;
    expect(dropped == std::vector<unsigned>{2, 1, 3});
    expect(queue->Enqueue(low) == ktl::status::success) << fatal;
    queue->Deactivate(drop);
    expect(stopped.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(dropped == std::vector<unsigned>{2, 1, 3, 1});
    expect(queue->Enqueue(high) == K_STATUS_SHUTDOWN_PENDING);

    queue->Reuse();
    expect(queue->Activate(nullptr, stopped) == ktl::status::pending) << fatal;
    operation->Reuse();
    expect(ktl::SyncAwait(operation->StartDequeueAsync(nullptr)) == K_STATUS_SHUTDOWN_PENDING);
    expect(queue->Enqueue(high) == ktl::status::success) << fatal;
    queue->Deactivate();
    Item result{};
    expect(ktl::SyncAwait(queue->StartDequeueAsync(result, nullptr)) == ktl::status::success && result.key == 2);
    expect(stopped.WaitForCompletion(5000) == ktl::status::success);
}

void CheckQueueHandoff()
{
    struct Queue final : KAsyncQueue<Item>
    {
        explicit Queue(Item& item) : KAsyncQueue(KTL_TAG_TEST, ktl::LinkOffset(&item, &Item::link)) {}

        void OnUnsafeItemDequeued(Item&, std::uint32_t) override
        {
            drained = GetNumberOfWaiters() == 0 && GetNumberOfQueuedItems() == 0;
        }

        bool drained = false;
    };

    Item item{1}, result{};
    KSharedPtr<Queue> queue = new (KTL_TAG_TEST, KtlSystem::GlobalNonPagedAllocator()) Queue(item);
    expect(queue && ktl::status::succeeded(queue->Status())) << fatal;
    KSynchronizer stopped;
    expect(queue->Activate(nullptr, stopped) == ktl::status::pending) << fatal;
    queue->PauseDequeue();
    auto pending = queue->StartDequeueAsync(result, nullptr);
    WaitForWaiters(*queue, 1);
    expect(queue->Enqueue(item) == ktl::status::success) << fatal;
    queue->ResumeDequeue();
    expect(ktl::SyncAwait(pending) == ktl::status::success && queue->drained);
    auto waiting = queue->StartDequeueAsync(result, nullptr);
    WaitForWaiters(*queue, 1);
    queue->Deactivate();
    expect(ktl::SyncAwait(waiting) == K_STATUS_SHUTDOWN_PENDING);
    expect(stopped.WaitForCompletion(5000) == ktl::status::success);
}

void CheckOrderedGate()
{
    using Gate = KAsyncOrderedGate<Item, unsigned>;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    Item first{1}, second{2}, duplicate{2}, result{};
    Gate::SPtr gate;
    expect(ktl::status::succeeded(Gate::Create(KTL_TAG_TEST, allocator, ktl::LinkOffset(&first, &Item::link), gate))) << fatal;
    KSynchronizer stopped;
    expect(gate->ActivateGate(1, nullptr, stopped) == ktl::status::pending) << fatal;
    Gate::OrderedDequeueOperation::SPtr operation;
    expect(ktl::status::succeeded(gate->CreateOrderedDequeueOperation(operation))) << fatal;
    gate->PauseDequeue();
    auto pending = gate->StartDequeueAsync(result, nullptr);
    WaitForWaiters(*gate, 1);
    auto following = operation->StartDequeueAsync(nullptr);
    WaitForWaiters(*gate, 2);
    expect(gate->EnqueueOrdered(second) == ktl::status::success) << fatal;
    expect(gate->EnqueueOrdered(duplicate) == ktl::status::object_name_collision);
    gate->ResumeDequeue();
    expect(!pending.IsReady() && !following.IsReady());
    gate->PauseDequeue();
    expect(gate->EnqueueOrdered(first) == ktl::status::success) << fatal;
    expect(gate->GetNumberOfWaiters() == 2);
    gate->ResumeDequeue();
    expect(ktl::SyncAwait(pending) == ktl::status::success && result.key == 1);
    expect(ktl::SyncAwait(following) == ktl::status::success && &operation->GetDequeuedItem() == &second);
    expect(gate->EnqueueOrdered(first) == ktl::status::object_name_invalid);
    Item third{3};
    auto direct = gate->StartDequeueAsync(result, nullptr);
    WaitForWaiters(*gate, 1);
    expect(gate->EnqueueOrdered(third) == ktl::status::success) << fatal;
    expect(ktl::SyncAwait(direct) == ktl::status::success && result.key == 3);
    gate->DeactivateGate();
    expect(stopped.WaitForCompletion(5000) == ktl::status::success);
}

void CheckQuotaGate()
{
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    KSharedPtr<QuotaGate> gate = new (KTL_TAG_TEST, allocator) QuotaGate();
    expect(gate && ktl::status::succeeded(gate->Status())) << fatal;
    KSynchronizer stopped, cancelled;
    expect(gate->Activate(1, nullptr, stopped) == ktl::status::pending) << fatal;
    KQuotaGate::AcquireContext::SPtr first;
    expect(ktl::status::succeeded(gate->CreateAcquireContext(first))) << fatal;
    first->StartAcquire(2, nullptr, cancelled);
    WaitForWaiters(*gate, 1);
    auto second = gate->StartAcquireAsync(1, nullptr);
    WaitForWaiters(*gate, 2);
    expect(!second.IsReady() && gate->GetFreeQuanta() == 1);
    first->Cancel();
    expect(cancelled.WaitForCompletion(5000) == ktl::status::cancelled) << fatal;
    expect(ktl::SyncAwait(second) == ktl::status::success && gate->GetFreeQuanta() == 0);
    gate->ReleaseQuanta(1);
    first->Reuse();
    auto pending = first->StartAcquireAsync(2, nullptr);
    WaitForWaiters(*gate, 1);
    gate->Deactivate();
    expect(ktl::SyncAwait(pending) == K_STATUS_SHUTDOWN_PENDING);
    expect(stopped.WaitForCompletion(5000) == ktl::status::success) << fatal;
    gate->Reuse();
    expect(gate->Activate(2, nullptr, stopped) == ktl::status::pending) << fatal;
    first->Reuse();
    expect(ktl::SyncAwait(first->StartAcquireAsync(2, nullptr)) == K_STATUS_SHUTDOWN_PENDING);
    expect(gate->GetFreeQuanta() == 2);
    gate->Deactivate();
    expect(stopped.WaitForCompletion(5000) == ktl::status::success);
}

void CheckDeferredJump()
{
    struct Receiver
    {
        KEvent ready, done;
        std::string received;
    } receiver;
    {
        KDeferredJump<void(Receiver*, std::string const&)> jump(
            +[](Receiver* target, std::string const& value) {
                target->ready.WaitUntilSet();
                target->received = value;
                target->done.SetEvent();
            }, KtlSystem::GlobalNonPagedAllocator());
        std::string source = "submitted";
        expect(jump(&receiver, source) == ktl::status::success) << fatal;
        source.clear();
    }
    receiver.ready.SetEvent();
    expect(receiver.done.WaitUntilSet(5000) && receiver.received == "submitted");
}
