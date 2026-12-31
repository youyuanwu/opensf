import std;
import boost.ut;
import opensf.win32.errors;
import opensf.win32.scalars;
import opensf.fabriccommon;
import opensf.async;

namespace
{
    using namespace opensf;

    struct Context final : implements<IFabricAsyncOperationContext>
    {
        explicit Context(bool sync = false) : synchronous(sync) {}
        ~Context() override { if (destroyed) { ++*destroyed; } }

        HRESULT begin(IFabricAsyncOperationCallback * cb, IFabricAsyncOperationContext ** result)
        {
            callback.copy_from(cb);
            AddRef();
            *result = this;
            return Common::HResultValues::Success;
        }

        void complete()
        {
            done = true;
            callback->Invoke(this);
        }

        BOOLEAN __cdecl IsCompleted() override { return synchronous || done; }
        BOOLEAN __cdecl CompletedSynchronously() override { return synchronous; }
        HRESULT __cdecl get_Callback(IFabricAsyncOperationCallback ** result) override
        {
            return callback.copy_to(result);
        }
        HRESULT __cdecl Cancel() override
        {
            ++cancels;
            if (!ignoreCancel) { complete(); }
            return Common::HResultValues::Success;
        }

        com_ptr<IFabricAsyncOperationCallback> callback;
        bool synchronous;
        bool ignoreCancel = false;
        std::atomic<bool> done = false;
        int cancels = 0;
        int * destroyed = nullptr;
    };

    stdexec::sender auto scalar(com_ptr<Context> context)
    {
        return async_com<int>(
            [context](auto cb, auto out) { return context->begin(cb, out); },
            [](auto, int & value) { value = 42; return Common::HResultValues::Success; });
    }

    exec::task<int> query(com_ptr<Context> context)
    {
        co_return 1 + co_await scalar(context);
    }

    struct Receiver
    {
        using receiver_concept = stdexec::receiver_tag;
        stdexec::inplace_stop_token token;
        std::function<void(HRESULT)> complete;

        auto get_env() const noexcept { return stdexec::prop{stdexec::get_stop_token, token}; }
        void set_value() && noexcept { complete(Common::HResultValues::Success); }
        void set_stopped() && noexcept { complete(opensf::win32::FalseResult); }
        void set_error(hresult_error error) && noexcept { complete(error.code()); }
        void set_error(std::exception_ptr) && noexcept { complete(opensf::win32::Unexpected); }
    };
}

int main()
{
    using namespace boost::ut;
    using namespace opensf;

    "InlineCompletionWaitsForSuccessfulBegin"_test = []
    {
        int begins = 0;
        int ends = 0;
        bool returned = false;
        auto sender = async_com<com_ptr<IFabricAsyncOperationContext>, int>(
            [&](auto cb, auto out)
            {
                ++begins;
                auto context = make_self<Context>(true);
                cb->Invoke(context.get());
                returned = true;
                return context->begin(cb, out);
            },
            [&](auto context, auto & result, int & count)
            {
                expect(returned);
                result.copy_from(context);
                count = ++ends;
                return Common::HResultValues::Success;
            });
        expect(eq(begins, 0));
        auto [result, count] = stdexec::sync_wait(std::move(sender)).value();
        expect(eq(begins, 1));
        expect(eq(count, 1));
        expect(result->IsCompleted() != 0);
        expect(eq(ends, 1));
    };

    "ComposeSynchronousAndWorkerCompletion"_test = []
    {
        std::future<void> worker;
        auto sender = async_com<int>(
            [&](auto cb, auto out)
            {
                auto context = make_self<Context>();
                auto hr = context->begin(cb, out);
                worker = std::async(std::launch::async, [context] { context->complete(); });
                return hr;
            },
            [](auto, int & value) { value = 7; return Common::HResultValues::Success; });
        auto [a, b] = stdexec::sync_wait(stdexec::when_all(
            std::move(sender), query(make_self<Context>(true)))).value();
        worker.get();
        expect(eq(a, 7));
        expect(eq(b, 43));
    };

    "FailedOrMalformedBeginNeverCallsEnd"_test = []
    {
        int ends = 0;
        for (HRESULT hr : {Common::HResultValues::ArgumentNull, Common::HResultValues::Success})
        {
            auto sender = async_com(
                [hr](auto cb, auto)
                {
                    cb->Invoke(make_self<Context>().get());
                    return hr;
                },
                [&](auto) { ++ends; return Common::HResultValues::Success; });
            try
            {
                (void)stdexec::sync_wait(std::move(sender));
                expect(false) << "Expected Begin failure";
            }
            catch (hresult_error const & error)
            {
                expect(eq(error.code(), hr < 0 ? hr : Common::HResultValues::InvalidArgument));
            }
        }
        expect(eq(ends, 0));
    };

    "EarlyAsyncCallbackWaitsForBegin"_test = []
    {
        bool returned = false;
        int ends = 0;
        auto sender = async_com(
            [&](auto cb, auto out)
            {
                auto context = make_self<Context>();
                std::thread([&] { cb->Invoke(context.get()); }).join();
                returned = true;
                return context->begin(cb, out);
            },
            [&](auto) { ++ends; return returned ? Common::HResultValues::Success : Common::HResultValues::OperationFailed; });
        expect(stdexec::sync_wait(std::move(sender)).has_value());
        expect(eq(ends, 1));
    };

    "EndPreservesUnrequestedAbortAndExceptions"_test = []
    {
        auto begin = [](auto cb, auto out) { return make_self<Context>(true)->begin(cb, out); };
        try
        {
            (void)stdexec::sync_wait(async_com(begin, [](auto) { return Common::HResultValues::OperationCanceled; }));
            expect(false) << "Expected End failure";
        }
        catch (hresult_error const & error)
        {
            expect(eq(error.code(), Common::HResultValues::OperationCanceled));
        }
        expect(throws<std::logic_error>([&]
        {
            (void)stdexec::sync_wait(async_com(begin, [](auto) -> HRESULT { throw std::logic_error("End"); }));
        }));
    };

    "StopBeforeOrDuringBegin"_test = []
    {
        for (bool before : {true, false})
        {
            stdexec::inplace_stop_source source;
            auto context = make_self<Context>();
            int begins = 0;
            int ends = 0;
            auto sender = async_com(
                [&](auto cb, auto out)
                {
                    ++begins;
                    source.request_stop();
                    return context->begin(cb, out);
                },
                [&](auto) { ++ends; return Common::HResultValues::OperationCanceled; });
            if (before) { source.request_stop(); }
            auto result = stdexec::sync_wait(std::move(sender) | stdexec::write_env(
                stdexec::prop{stdexec::get_stop_token, source.get_token()}));
            expect(!result);
            expect(eq(begins, before ? 0 : 1));
            expect(eq(ends, begins));
            expect(eq(context->cancels, begins));
        }
    };

    "IgnoredStopWaitsForEndAndReleasesContext"_test = []
    {
        int destroyed = 0;
        auto context = make_self<Context>();
        context->destroyed = &destroyed;
        context->ignoreCancel = true;
        stdexec::inplace_stop_source source;
        int completions = 0;
        auto op = stdexec::connect(async_com(
            [&](auto cb, auto out) { return context->begin(cb, out); },
            [](auto) { return Common::HResultValues::Success; }),
            Receiver{source.get_token(), [&](HRESULT hr) { expect(eq(hr, Common::HResultValues::Success)); ++completions; }});
        stdexec::start(op);
        source.request_stop();
        expect(eq(context->cancels, 1));
        expect(eq(completions, 0));
        auto callback = context->callback;
        auto borrowed = context.get();
        context.reset();
        expect(eq(destroyed, 0));
        callback->Invoke(borrowed);
        callback->Invoke(nullptr);
        expect(eq(completions, 1));
        expect(eq(destroyed, 1));
    };

    "InlineCancelCanDestroyOperationInReceiver"_test = []
    {
        stdexec::inplace_stop_source source;
        auto context = make_self<Context>();
        auto sender = async_com(
            [&](auto cb, auto out) { return context->begin(cb, out); },
            [](auto) { return Common::HResultValues::OperationCanceled; });
        using Operation = stdexec::connect_result_t<decltype(sender), Receiver>;
        std::unique_ptr<Operation> op;
        HRESULT result = Common::HResultValues::OperationFailed;
        op.reset(new Operation(stdexec::connect(std::move(sender),
            Receiver{source.get_token(), [&](HRESULT hr) { result = hr; op.reset(); }})));
        stdexec::start(*op);
        source.request_stop();
        expect(!op);
        expect(eq(result, opensf::win32::FalseResult));
        expect(eq(context->cancels, 1));
    };

    "RacingStopAndCompletionEndExactlyOnce"_test = []
    {
        std::atomic<int> ends = 0;
        std::atomic<int> successes = 0;
        for (int i = 0; i < 100; ++i)
        {
            stdexec::inplace_stop_source source;
            auto context = make_self<Context>();
            auto op = stdexec::connect(async_com(
                [&](auto cb, auto out) { return context->begin(cb, out); },
                [&](auto) { ++ends; return Common::HResultValues::Success; }),
                Receiver{source.get_token(), [&](HRESULT hr) { if (hr == Common::HResultValues::Success) { ++successes; } }});
            stdexec::start(op);
            std::barrier race(2);
            std::thread stop([&] { race.arrive_and_wait(); source.request_stop(); });
            race.arrive_and_wait();
            context->complete();
            stop.join();
            if (ends != i + 1 || successes != i + 1) { break; }
        }
        expect(eq(ends.load(), 100));
        expect(eq(successes.load(), 100));
    };
}
