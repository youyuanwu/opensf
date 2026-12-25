#include <boost/ut.hpp>
#include <atomic>
#include <barrier>
#include <exec/static_thread_pool.hpp>
#include <exec/task.hpp>
#include <functional>
#include <memory>
#include <semaphore>
#include <thread>
#include <opensf/async_context.h>
#include <opensf/async_com.h>

namespace
{
    using namespace opensf;

    struct Callback final : implements<IFabricAsyncOperationCallback>
    {
        explicit Callback(std::function<void(IFabricAsyncOperationContext *)> action)
            : action(std::move(action)) {}
        void STDMETHODCALLTYPE Invoke(IFabricAsyncOperationContext * context) override { action(context); }
        std::function<void(IFabricAsyncOperationContext *)> action;
    };

    exec::task<int> Compute(std::binary_semaphore & gate)
    {
        gate.acquire();
        co_return 42;
    }

    exec::task<void> Fail()
    {
        throw hresult_error(E_ACCESSDENIED);
        co_return;
    }

    exec::task<void> Suspend(stdexec::run_loop & loop)
    {
        co_await stdexec::schedule(loop.get_scheduler());
    }
}

int main()
{
    using namespace boost::ut;
    using namespace opensf;
    using namespace std::chrono_literals;

    "ReentrantEndDuringInlineCompletion"_test = []
    {
        int calls = 0;
        int result = 0;
        auto callback = make<Callback>([&](auto context)
        {
            ++calls;
            expect(context->CompletedSynchronously() != 0);
            expect(eq(end_async(context, &result), S_OK));
        });
        com_ptr<IFabricAsyncOperationContext> context;
        auto hr = begin_async<int>(stdexec::inline_scheduler{}, [] { return stdexec::just(17); },
            callback.get(), context.put());
        expect(fatal(eq(hr, S_OK)));
        expect(eq(calls, 1));
        expect(eq(result, 17));
        expect(context->CompletedSynchronously() != 0);
        expect(eq(end_async(context.get(), &result), FABRIC_E_INVALID_OPERATION));
        expect(eq(context->get_Callback(callback.put()), S_OK));
        expect(!callback);
    };

    "EarlyAndWrongEndsDoNotConsumeResult"_test = []
    {
        exec::static_thread_pool pool(1);
        std::binary_semaphore gate(0), complete(0);
        bool synchronous = true;
        auto callback = make<Callback>([&](auto context)
        {
            synchronous = context->CompletedSynchronously();
            complete.release();
        });
        com_ptr<IFabricAsyncOperationContext> context;
        struct Open {};
        auto hr = begin_async<int, Open>(pool.get_scheduler(), [&] { return Compute(gate); },
            callback.get(), context.put(), callback.get());
        expect(fatal(eq(hr, S_OK)));
        int result = 0;
        expect(!context->IsCompleted());
        expect(eq(end_async<int, Open>(context.get(), &result, callback.get()), FABRIC_E_OPERATION_NOT_COMPLETE));
        gate.release();
        expect(fatal(complete.try_acquire_for(5s)));
        expect(!synchronous);
        expect(eq(end_async<int>(context.get(), &result, callback.get()), E_INVALIDARG));
        expect(eq(end_async<int, Open>(context.get(), &result), E_INVALIDARG));
        expect(eq(end_async<int, Open>(context.get(), &result, callback.get()), S_OK));
        expect(eq(result, 42));
    };

    "ExceptionsAndStoppedBecomeHRESULTs"_test = []
    {
        auto check = [](auto start, HRESULT expected)
        {
            com_ptr<IFabricAsyncOperationContext> context;
            auto hr = begin_async(stdexec::inline_scheduler{}, start, nullptr, context.put());
            expect(fatal(eq(hr, S_OK)));
            expect(eq(end_async(context.get()), expected));
        };
        check(Fail, E_ACCESSDENIED);
        check([]() -> exec::task<void> { throw std::bad_alloc(); }, E_OUTOFMEMORY);
        check([]() -> exec::task<void> { throw std::logic_error("failure"); }, E_FAIL);
        check([] { return stdexec::just_stopped(); }, E_ABORT);
    };

    "CancelReachesSuspendedTaskAfterCallerDropsReferences"_test = []
    {
        stdexec::run_loop loop;
        auto lifetime = std::make_shared<int>(1);
        std::weak_ptr<int> weak = lifetime;
        auto owner = make<Callback>([lifetime](auto) {});
        lifetime.reset();
        HRESULT status = E_FAIL;
        int calls = 0;
        auto callback = make<Callback>([&, raw = owner.get()](auto context)
        {
            ++calls;
            expect(!weak.expired());
            status = end_async<void>(context, nullptr, raw);
        });
        com_ptr<IFabricAsyncOperationContext> context;
        auto hr = begin_async(stdexec::inline_scheduler{}, [&] { return Suspend(loop); },
            callback.get(), context.put(), owner.get());
        expect(fatal(eq(hr, S_OK)));
        expect(!context->IsCompleted());
        owner.reset();
        callback.reset();
        expect(eq(context->Cancel(), S_OK));
        expect(eq(context->Cancel(), S_OK));
        context.reset();
        loop.finish();
        loop.run();
        expect(eq(calls, 1));
        expect(eq(status, E_ABORT));
        expect(weak.expired());
    };

    "BothDirectionsComposeOnApplicationScheduler"_test = []
    {
        exec::static_thread_pool pool(1);
        auto caller = std::this_thread::get_id();
        auto sender = async_com<std::thread::id>(
            [&](auto cb, auto out)
            {
                return begin_async<std::thread::id>(pool.get_scheduler(),
                    [] { return stdexec::just(std::this_thread::get_id()); }, cb, out);
            },
            [](auto context, auto & id) { return end_async(context, &id); });
        auto [worker] = stdexec::sync_wait(std::move(sender)).value();
        expect(worker != caller);
    };

    "CancellationRacingCompletionStillNotifiesOnce"_test = []
    {
        for (int i = 0; i < 50; ++i)
        {
            stdexec::run_loop loop;
            std::atomic<int> calls = 0;
            std::atomic<HRESULT> status = E_FAIL;
            auto callback = make<Callback>([&](auto context)
            {
                status = end_async(context);
                ++calls;
            });
            com_ptr<IFabricAsyncOperationContext> context;
            auto hr = begin_async(stdexec::inline_scheduler{}, [&] { return Suspend(loop); }, callback.get(), context.put());
            expect(fatal(eq(hr, S_OK)));
            std::barrier race(2);
            std::jthread stop([&] { race.arrive_and_wait(); context->Cancel(); });
            loop.finish();
            race.arrive_and_wait();
            loop.run();
            stop.join();
            expect(eq(calls.load(), 1));
            expect(status == S_OK || status == E_ABORT);
        }
    };
}
