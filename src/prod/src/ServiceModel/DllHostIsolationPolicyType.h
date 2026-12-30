// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <string>
import opensf.fabrictypes;
#include "ServiceModel/CodePackageIsolationPolicyTypeEnum.h"

namespace Common
{
    class ErrorCode;
    class TextWriter;
}

namespace ServiceModel
{
    namespace CodePackageIsolationPolicyType
    {
        std::wstring ToString(Enum const & val);
        Common::ErrorCode FromPublicApi(FABRIC_DLLHOST_ISOLATION_POLICY const & publicVal, /* [out] */ Enum & val);
        FABRIC_DLLHOST_ISOLATION_POLICY ToPublicApi(Enum const & val);

        bool TryParseFromString(std::wstring const& string, /* [out] */ Enum & val);
    };
}
