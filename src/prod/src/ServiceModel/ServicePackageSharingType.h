// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <string>
import opensf.fabrictypes;

namespace Common
{
    class ErrorCode;
    class TextWriter;
}

namespace ServiceModel
{
    namespace ServicePackageSharingType
    {
        enum Enum
        {
            None = 0x0000,
            All = 0x0001,
            Code = 0x0002,
            Config = 0x0004,
            Data = 0x0008
        };

        void WriteToTextWriter(Common::TextWriter & w, Enum const & val);
        Common::ErrorCode FromString(std::wstring const & value, /* [out] */ Enum & val);
        Common::ErrorCode FromPublic(FABRIC_PACKAGE_SHARING_POLICY_SCOPE sharingScope, /* [out] */ Enum & val);
        Common::ErrorCode ToPublic(Enum const & val, /* [out] */ FABRIC_PACKAGE_SHARING_POLICY_SCOPE & sharingScope);
    };
}
