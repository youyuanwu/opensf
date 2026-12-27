#include "retail/native/ServiceHost.h"
#include <csignal>

import std;
import boost.ut;

int main()
{
    using namespace boost::ut;

    "ShutdownSignalsAndFactoryFailureWakeTheSameHost"_test = []
    {
        auto failure = ServiceHost::CreateExitEvent();
        for (int signal : {SIGINT, SIGTERM})
        {
            expect(std::raise(signal) == 0) << fatal;
            expect(ServiceHost::WaitForExit(*failure) == 0);
            expect(!failure->IsSet());
        }

        std::jthread callback([&] { failure->Set().ReadValue(); });
        expect(ServiceHost::WaitForExit(*failure) == 2);
        expect(failure->IsSet());
    };
}
