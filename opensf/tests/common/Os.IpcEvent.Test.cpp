import std;
import boost.ut;
import opensf.os;

namespace ipc = opensf::os::ipc_event;
using namespace boost::ut;
using namespace std::chrono_literals;

namespace
{
    std::future<std::error_code> wait(ipc::service & service, ipc::handle event, std::stop_token stop = {})
    {
        auto result = std::make_shared<std::promise<std::error_code>>();
        auto ready = result->get_future();
        auto error = service.async_wait(event, [result](std::error_code ec) { result->set_value(ec); }, stop);
        expect(!error) << fatal;
        return ready;
    }
}

int main()
{
    "SignalsCoalesceAndCancellationDoesNotConsumeTheNextSignal"_test = []
    {
        ipc::service service;
        auto event = ipc::create().value();
        expect(!ipc::signal(event) && !ipc::signal(event)) << fatal;
        expect(!wait(service, event).get());
        std::stop_source stop;
        auto pending = wait(service, event, stop.get_token());
        expect(pending.wait_for(20ms) == std::future_status::timeout);
        stop.request_stop();
        expect(pending.get() == std::errc::operation_canceled);
        expect(!ipc::signal(event)) << fatal;
        expect(service.async_wait(event, [](auto) { std::terminate(); }, stop.get_token())
            == std::errc::operation_canceled);
        expect(!wait(service, event).get());
        expect(!ipc::close(event));
    };

    "ConcurrentWaitsCancelIndependently"_test = []
    {
        ipc::service service;
        auto event = ipc::create().value();
        std::stop_source stop;
        auto first = wait(service, event, stop.get_token());
        auto second = wait(service, event);
        stop.request_stop();
        expect(first.get() == std::errc::operation_canceled);
        expect(!ipc::signal(event)) << fatal;
        expect(!second.get());
        expect(!ipc::close(event));
    };

    "ServiceShutdownDrainsPendingWaitsAfterOwnerClose"_test = []
    {
        std::vector<std::future<std::error_code>> results;
        {
            ipc::service service;
            auto event = ipc::create().value();
            for (int i = 0; i < 16; ++i) results.push_back(wait(service, event));
            expect(!ipc::close(event));
        }
        for (auto & result : results)
        {
            expect(result.wait_for(0s) == std::future_status::ready) << fatal;
            expect(result.get() == std::errc::operation_canceled);
        }
    };
}
