#include "Transport/ComponentImports.h"

import std;
import boost.ut;
import opensf.asio;
import opensf.transport.endpoints;

namespace
{
    boost::ut::suite<"ListenSocket"> const tests = []
    {
        using namespace boost::ut;
        using namespace Transport;
        using namespace std::chrono_literals;

        "ListenSocket/ClosePendingAcceptAndRebind"_test = []
        {
            std::atomic_int callbacks{0};
            auto first = std::make_shared<ListenSocket>(
                Common::Endpoint(L"127.0.0.1"),
                [&](IListenSocket &, Common::ErrorCode const &) { ++callbacks; }, L"first");
            expect(first->Open().IsSuccess()) << fatal;
            expect(first->SubmitAccept().IsSuccess()) << fatal;
            auto endpoint = first->ListenEndpoint();
            expect(first->Close().IsSuccess()) << fatal;

            // Keep the closed listener alive until the next accept completes so
            // cancellation cannot be hidden by destruction of the first listener.
            std::promise<bool> accepted;
            auto result = accepted.get_future();
            auto next = std::make_shared<ListenSocket>(
                endpoint,
                [&](IListenSocket & listener, Common::ErrorCode const & error)
                {
                    accepted.set_value(error.IsSuccess() && listener.AcceptedRemoteEndpoint().IsLoopback()
                        && !listener.AcceptedSocket().closed());
                }, L"next");
            expect(next->Open().IsSuccess()) << fatal;
            expect(next->SubmitAccept().IsSuccess()) << fatal;
            asio::io_context context;
            asio::ip::tcp::socket client(context);
            client.connect({asio::ip::address_v4::loopback(), endpoint.Port});
            expect(result.wait_for(5s) == std::future_status::ready) << fatal;
            expect(result.get());
            expect(next->Close().IsSuccess());
            expect(callbacks.load() == 0);
        };
    };
}
