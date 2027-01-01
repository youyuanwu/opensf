#include "Common/NtStatusInterop.h"
#include "Common/ServicePlacementPolicyHelper.h"

import std;
import boost.ut;
import opensf.fabrictypes;
import opensf.common.error;
import opensf.common.formatting;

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

        "ErrorCodeModule/StatusConversionPreservesFacility"_test = []
        {
            constexpr SfStatus status = static_cast<SfStatus>(0xc000000du);
            auto error = NtStatusInterop::ToErrorCode(status);
            expect(error.ToHResult() == static_cast<SfResult>(0xd000000du));
            expect(NtStatusInterop::Matches(error, status));
            expect(NtStatusInterop::FromErrorCode(error) == status);
            expect(NtStatusInterop::ToErrorCode(1).IsSuccess());
        };

        "ErrorCodeModule/Win32ConversionPreservesEncodedFailures"_test = []
        {
            auto denied = ErrorCode::FromWin32Error(5u);
            expect(denied.ToHResult() == static_cast<SfResult>(0x80070005u));
            expect(denied.IsWin32Error(5u));

            constexpr std::uint32_t encoded = 0x81234567u;
            auto error = ErrorCode::FromWin32Error(encoded);
            expect(error.ToHResult() == static_cast<SfResult>(encoded));
            expect(error.IsWin32Error(encoded));
            expect(!error.IsWin32Error(0x4567u));
        };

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

        "ErrorCodeModule/PlacementPolicyResults"_test = []
        {
            FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN_DESCRIPTION required{L"fd:/rack1", nullptr};
            FABRIC_SERVICE_PLACEMENT_POLICY_DESCRIPTION policy{FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN, &required};
            std::wstring domain;
            expect(ServicePlacementPolicyHelper::PolicyDescriptionToDomainName(policy, domain) == HResultValues::Success);
            std::wstring constraints;
            expect(ServicePlacementPolicyHelper::PolicyDescriptionToPlacementConstraints(
                policy.Type, domain, constraints) == HResultValues::Success);
            expect(constraints == L"FaultDomain ^ fd:/rack1");

            policy.Type = FABRIC_PLACEMENT_POLICY_INVALID;
            auto error = ErrorCode::FromHResult(ServicePlacementPolicyHelper::PolicyDescriptionToDomainName(policy, domain));
            expect(error.IsError(ErrorCodeValue::InvalidArgument));
            expect(wformatString("{0}", error) == L"E_INVALIDARG");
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
