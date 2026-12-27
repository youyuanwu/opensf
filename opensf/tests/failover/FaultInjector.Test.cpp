#include <map>
#include "Common/DateTime.h"
#include "ServiceModel/federation/NodeId.h"
#include "test/TestHooks/TestHookContext.h"
#include "Common/ErrorCode.h"
#include "Common/RwLock.h"
#include "Common/Global.h"
#include "Common/TextTraceComponent.h"
#include "test/TestHooks/FaultInjector.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using TestHooks::FaultInjector;

    const suite<"FaultInjector"> tests = []
    {
        "FaultInjector/ConcurrentCallersShareInjectedErrors"_test = []
        {
            std::array<FaultInjector *, 4> instances{};
            std::latch start(instances.size());
            {
                std::vector<std::jthread> callers;
                for (auto & instance : instances)
                {
                    callers.emplace_back([&] {
                        start.arrive_and_wait();
                        instance = &FaultInjector::GetGlobalFaultInjector();
                    });
                }
            }

            std::wstring const tag = L"FM.Test.SharedFault";
            instances.front()->InjectPermanentError(tag, Common::ErrorCodeValue::StoreWriteConflict);
            for (auto instance : instances)
            {
                Common::ErrorCodeValue::Enum error{};
                expect(instance->TryReadError(tag, error));
                expect(error == Common::ErrorCodeValue::StoreWriteConflict);
            }
            instances.back()->RemoveError(tag);
            Common::ErrorCodeValue::Enum error{};
            expect(!FaultInjector::GetGlobalFaultInjector().TryReadError(tag, error));
        };
    };
}
