import boost.ut;
import opensf.common.error;
import opensf.fabrictypes;

namespace
{
    using namespace Common;
    using boost::ut::expect;

    boost::ut::suite<"ErrorCodeModule"> const tests = []
    {
        using boost::ut::operator""_test;

        "ErrorCodeModule/PublicErrorsRoundTrip"_test = []
        {
            auto const hr = static_cast<int>(FABRIC_ERROR_CODE::FABRIC_E_TIMEOUT);
            auto error = ErrorCode::FromHResult(hr);
            expect(error.IsError(ErrorCodeValue::Timeout));
            expect(error.ToHResult() == hr);
        };

        "ErrorCodeModule/InternalErrorsMapToPublicCodes"_test = []
        {
            ErrorCode error(ErrorCodeValue::HostingServiceTypeAlreadyRegisteredToSameRuntime);
            expect(error.ToHResult() == static_cast<int>(FABRIC_ERROR_CODE::FABRIC_E_SERVICE_TYPE_ALREADY_REGISTERED));
            expect(error.ReadValue() == ErrorCodeValue::HostingServiceTypeAlreadyRegisteredToSameRuntime);
        };
    };
}
