import std;
import boost.ut;
import opensf.ktl;

#if defined(KFinally) || defined(K_FORCE_SHARED) || defined(_new) || defined(KInvariant)
#error The KTL module must not depend on compatibility macros
#endif

using boost::ut::expect;
using boost::ut::fatal;

void CheckScopeExit()
{
    using Source = ktl::AwaitableCompletionSource<ktl::StatusCode>;
    Source::SPtr source;
    expect(Source::Create(KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, source) == ktl::status::success) << fatal;
    auto pending = source->GetAwaitable();
    auto status = ktl::status::success;
    try
    {
        ktl::ScopeExit publish([&] { source->TrySetResult(status); });
        static_assert(!std::is_copy_constructible_v<decltype(publish)>);
        ktl::ScopeExit fail([&] {
            status = ktl::file::to_status(std::make_error_code(std::errc::permission_denied));
        });
        throw ktl::Exception(ktl::status::cancelled);
    }
    catch (ktl::Exception const& error)
    {
        expect(error.GetStatus() == ktl::status::cancelled);
    }
    expect(source->IsCompleted()) << fatal;
    expect(ktl::SyncAwait(pending) == ktl::status::access_denied);
}

void CheckRuntime()
{
    auto const before = KtlSystemBase::CountOfSystemInstances.load();
    auto id = opensf::new_guid();
    auto childId = opensf::new_guid();
    {
        KtlSystemBase parent(id, 1);
        expect(ktl::status::succeeded(parent.Status())) << fatal;
        parent.Activate(5000);
        expect(parent.Status() == ktl::status::success && parent.GetStrictAllocationChecks()) << fatal;
        expect(KtlSystemBase::TryFindKtlSystem(id) == &parent);

        auto& allocator = parent.NonPagedAllocator();
        KBuffer::SPtr buffer;
        expect(KBuffer::Create(16, buffer, allocator) == ktl::status::success) << fatal;
        expect(parent.RegisterGlobalObject(L"object-\u03a9", *buffer) == ktl::status::success) << fatal;
        expect(parent.RegisterGlobalObject(L"object-\u03a9", *buffer) == ktl::status::object_name_collision);
        buffer.Reset();
        auto retained = parent.GetGlobalObject<KBuffer>(L"object-\u03a9");
        expect(retained && retained->QuerySize() == 16 && !parent.GetGlobalObjectSharedBase(L"object-\u03aa")) << fatal;
        parent.UnregisterGlobalObject(L"object-\u03a9");
        expect(!parent.GetGlobalObjectSharedBase(L"object-\u03a9") && retained->IsUnique());
        retained.Reset();

        auto cleanup = new (KTL_TAG_TEST, allocator) KtlSystemChildCleanup(parent);
        expect(cleanup != nullptr) << fatal;
        auto child = new (KTL_TAG_TEST, allocator) KtlSystemChild(
            childId, {cleanup, &KtlSystemChildCleanup::RunCleanup});
        expect(child && ktl::status::succeeded(child->Status())) << fatal;
        child->Activate(5000);
        expect(child->Status() == ktl::status::success && KtlSystemBase::TryFindKtlSystem(childId) == child) << fatal;
        child->Shutdown();

        // Parent heap drain waits for asynchronous child cleanup, including its work item.
        parent.Deactivate(5000);
        expect(parent.Status() == ktl::status::success && !KtlSystemBase::TryFindKtlSystem(childId));
    }
    expect(!KtlSystemBase::TryFindKtlSystem(id) && KtlSystemBase::CountOfSystemInstances == before);
}

void CheckInstrumentation()
{
    KInstrumentedComponent::SPtr component;
    expect(KInstrumentedComponent::Create(component, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST)
        == ktl::status::success) << fatal;
    expect(component->SetComponentName(L"sample") == ktl::status::success) << fatal;
    component->AccountForOperationStart();
    component->AccountForOperationEnd(7, 13);
    component->AccountForOperationStart();
    component->AccountForOperationEnd(3, 5);

    static thread_local std::string trace;
    static thread_local std::uint16_t level;
    RegisterKtlTraceCallback([](const wchar_t*, std::uint16_t severity, const char* message) {
        trace = message;
        level = severity;
    });
    component->Report();
    bool reported = level == levelInfo && trace.starts_with(
        "sample: 2 Operations, 18 Total Size, 5 Min Size, 13 Max Size, 10 Total ms, 3 Min ms, 7 Max ms");
    auto here = std::source_location::current();
    KDbgCheckpoint(42u, "sample");
    RegisterKtlTraceCallback(nullptr);
    expect(reported);
    expect(level == levelNoise && trace == std::format(
        "Checkpoint Id: 42 Message: sample\n  Function: CheckInstrumentation Line: {}\n  File: {}\n",
        here.line() + 1, here.file_name()));

    component->ResetSample();
    KInstrumentedOperation operation(*component);
    operation.BeginOperation();
    operation.EndOperation(23);
    std::uint64_t sample, minSize, maxSize, minTime, maxTime, minBetween, maxBetween;
    std::uint32_t count;
    std::int64_t size, time, between;
    component->GetResults(sample, count, minSize, maxSize, size, time, minTime, maxTime,
        between, minBetween, maxBetween);
    expect(count == 1 && size == 23 && minSize == 23 && maxSize == 23);
    expect(minTime == maxTime && std::cmp_equal(time, minTime));
    expect(between == 0 && minBetween == 0 && maxBetween == 0);
}
