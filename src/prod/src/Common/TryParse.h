// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <iosfwd>
#include "Common/StringLiteral.h"

namespace Common
{
    bool TryParseUInt64(std::wstring const & str, /* [out] */ std::uint64_t & value, unsigned int base = 0 /* will figure out base */);
    bool TryParseUInt64(std::string const & str, /* [out] */ std::uint64_t & value, unsigned int base = 0);

    bool TryParseInt64(std::wstring const & str, /* [out] */ std::int64_t & value, unsigned int base = 0);
    bool TryParseInt64(std::string const & str, /* [out] */ std::int64_t & value, unsigned int base = 0);

    bool TryParseDouble(std::wstring const & str, double& value);
    bool TryParseDouble(std::string const & str, double& value);

    bool TraceParseReturn(bool retval, StringLiteral traceType, std::string const & input, const char* targetType, unsigned int base = 0);
    bool TraceParseReturn(bool retval, StringLiteral traceType, std::wstring const & input, const char* targetType, unsigned int base = 0);
}
