#include "Common/StringUtility.h"
#include "Common/ErrorCode.h"
#include "Common/RwLock.h"
#include "Hosting2/OperationStatus.h"
#include "Hosting2/OperationStatusMap.h"

import std;
import boost.ut;
import opensf.common.tracing;

namespace
{
    using namespace boost::ut;
    using namespace Hosting2;

    const suite<"OperationStatusMap"> tests = []
    {
        "OperationStatusMap/TraceOwnsUnsignedCountsAfterRemoval"_test = []
        {
            Common::TraceEventContext context(1);
            {
                OperationStatusMap statuses;
                statuses.Initialize(L"Package");
                statuses.Set(L"package", Common::ErrorCodeValue::Success, OperationState::Completed,
                    0x80000001u, 0xffffffffu);
                statuses.FillEventData(context);

                OperationStatus removed;
                expect(statuses.TryRemove(L"PACKAGE", removed)) << fatal;
                expect(removed.FailureCount == 0x80000001u);
                expect(removed.InternalFailureCount == 0xffffffffu);
            }

            auto const & field = context.GetEvents()[0];
            auto text = std::wstring_view(reinterpret_cast<wchar_t const *>(field.Ptr), field.Size / sizeof(wchar_t));
            expect(text.contains(L"Id=Package, Status="));
            expect(text.contains(L"FailureCount = 2147483649,InternalFailureCount = 4294967295,"));
            expect(text.ends_with(L'\0'));
        };
    };
}
