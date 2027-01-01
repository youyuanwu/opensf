#include "Common/EventLoop.h"
#include "Common/ErrorCode.h"

import std;
import boost.ut;
import opensf.os.ipc_event;

static const boost::ut::suite<"EventLoopTests"> tests = []
{
    using namespace boost::ut;
    using namespace std::chrono_literals;
    using Common::EventLoop;
    namespace event = opensf::os::ipc_event;

    "EventLoopTests/UnregisterWhileAsyncCallbackRuns"_test = []
    {
        struct CallbackState
        {
            std::promise<void> started;
            std::promise<void> finished;
            ~CallbackState() { finished.set_value(); }
        };

        auto fd = event::create().value();
        EventLoop loop;
        auto state = std::make_shared<CallbackState>();
        auto started = state->started.get_future();
        auto finished = state->finished.get_future();
        std::promise<void> resume;
        auto context = loop.RegisterFd(fd, EventLoop::Readable, true,
            [state, gate = resume.get_future().share()](int, unsigned) {
                state->started.set_value();
                gate.wait_for(5s);
            });
        state.reset();
        expect(loop.Activate(context).IsSuccess() && !event::signal(fd)) << fatal;
        expect(started.wait_for(2s) == std::future_status::ready) << fatal;
        loop.UnregisterFd(context, false);
        expect(finished.wait_for(0s) == std::future_status::timeout);

        // The still-signaled descriptor can be registered again while the old callback runs.
        std::promise<void> replaced;
        auto replacement = loop.RegisterFd(fd, EventLoop::Readable, false,
            [&](int, unsigned) { replaced.set_value(); });
        expect(loop.Activate(replacement).IsSuccess()) << fatal;
        expect(replaced.get_future().wait_for(2s) == std::future_status::ready);
        loop.UnregisterFd(replacement, true);
        resume.set_value();
        expect(finished.wait_for(2s) == std::future_status::ready);
        expect(!event::close(fd));
    };
};
