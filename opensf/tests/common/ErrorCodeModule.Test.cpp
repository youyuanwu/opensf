import std;
import boost.ut;
import opensf.common.error;
import opensf.fabrictypes;

#if defined(FABRIC_INVALID_SEQUENCE_NUMBER) || defined(FAILED) || defined(__fabrictypes_h__)
#error The SDK module must not leak SDK or PAL macros
#endif

namespace
{
    using namespace Common;
    using boost::ut::expect;

    boost::ut::suite<"ErrorCodeModule"> const tests = []
    {
        using boost::ut::operator""_test;

        "ErrorCodeModule/PublicErrorsRoundTrip"_test = []
        {
            FABRIC_NODE_TRANSITION_RESULT result{};
            result.ErrorCode = static_cast<int>(FABRIC_E_TIMEOUT);
            auto error = ErrorCode::FromHResult(result.ErrorCode);
            expect(error.IsError(ErrorCodeValue::Timeout));
            expect(error.ToHResult() == result.ErrorCode);
        };

        "ErrorCodeModule/InternalErrorsMapToPublicCodes"_test = []
        {
            ErrorCode error(ErrorCodeValue::HostingServiceTypeAlreadyRegisteredToSameRuntime);
            expect(error.ToHResult() == static_cast<int>(FABRIC_ERROR_CODE::FABRIC_E_SERVICE_TYPE_ALREADY_REGISTERED));
            expect(error.ReadValue() == ErrorCodeValue::HostingServiceTypeAlreadyRegisteredToSameRuntime);
        };

        "ErrorCodeModule/StringValidationPreservesBounds"_test = []
        {
            expect(ParameterValidator::IsValid(nullptr).IsError(ErrorCodeValue::ArgumentNull));
            expect(ParameterValidator::IsValid(L"abc", 3, 4).IsSuccess());
            expect(ParameterValidator::IsValid(L"abcd", 3, 4).IsError(ErrorCodeValue::InvalidArgument));
            std::size_t length = 0;
            expect(ParameterValidator::IsValidTruncated(L"abc\0def", 3, length).IsSuccess());
            expect(length == 3u);
        };
    };
}
