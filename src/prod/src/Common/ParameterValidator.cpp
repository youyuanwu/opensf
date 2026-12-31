// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ParameterValidator.h"
#include <climits>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/macro.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "inc/resourceids.h"

import std;
import opensf.common.tracing;

namespace Common
{
    const std::size_t ParameterValidator::MinStringSize = 1;
    const std::size_t ParameterValidator::MaxStringSize = 4 * 1024;
    const std::size_t ParameterValidator::MaxConnectionStringSize = 4 * 1024;
    const std::size_t ParameterValidator::MaxNameSize = 4 * 1024;
    const std::size_t ParameterValidator::MaxEndpointSize = 4 * 1024 * 1024;
    const std::size_t ParameterValidator::MaxFilePathSize = 32 * 1024;

    StringLiteral const TraceCategory("ParameterValidator");

    ErrorCode ParameterValidator::IsValid(
        wchar_t const * param,
        std::size_t minAllowedLength,
        std::size_t maxAllowedLength)
    {
        std::size_t length;
        return IsValid(param, minAllowedLength, maxAllowedLength, length);
    }

    ErrorCode ParameterValidator::IsValidTruncated(
        wchar_t const * param,
        std::size_t minAllowedLength,
        /* [in][out] */ std::size_t & length)
    {
        // Keep the original StrSafe character limit for truncated input.
        return IsValid(param, minAllowedLength, INT_MAX, length);
    }

    ErrorCode ParameterValidator::IsValid(
        wchar_t const * param,
        std::size_t minAllowedLength,
        std::size_t maxAllowedLength,
        /* [in][out] */ std::size_t & length)
    {
        if (param == nullptr)
        {
            return ErrorCodeValue::ArgumentNull;
        }

        length = 0;
        while (length < maxAllowedLength && param[length] != L'\0') ++length;
        if (length == maxAllowedLength)
        {
            return TraceAndCreateError(
                ErrorCodeValue::InvalidArgument, 
                wformatString(GET_COMMON_RC(String_Too_Long2), std::wstring(param, maxAllowedLength), maxAllowedLength));
        }

        if (length < minAllowedLength)
        {
            return TraceAndCreateError(
                ErrorCodeValue::InvalidArgument,
                wformatString(GET_COMMON_RC(String_Too_Short), std::wstring(param), minAllowedLength));
        }

        return ErrorCodeValue::Success;
    }

    ErrorCode ParameterValidator::ValidatePercentValue(unsigned char percentValue, Common::WStringLiteral const & parameterName)
    {
        if (percentValue > 100)
        {
            return TraceAndCreateError(
                ErrorCodeValue::InvalidArgument, 
                wformatString("{0} {1}={2}.", GET_COMMON_RC(Invalid_Percent_Value), parameterName, percentValue));
        }
        else
        {
            return ErrorCodeValue::Success;
        }
    }

    ErrorCode ParameterValidator::TraceAndCreateError(ErrorCodeValue::Enum error, std::wstring && errorMessage)
    {
        Trace.WriteWarning(TraceCategory, "{0}", errorMessage);

        return ErrorCode(error, std::move(errorMessage));
    }
}
