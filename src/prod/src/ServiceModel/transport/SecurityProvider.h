// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <vector>

namespace Transport
{
    namespace SecurityProvider
    {
        #include "SecurityProviderEnum.h"

        std::uint8_t EnumToMask(Enum e, std::uint8_t inputMask = 0);
        std::uint8_t EnumsToMask(std::vector<Enum> es);
        std::vector<Enum> MaskToEnums(std::uint8_t mask);

        void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
        void WriteMaskToTextWriter(Common::TextWriter & w, std::uint8_t e);

        wchar_t * GetSspiProviderName(Enum e);
        Common::ErrorCode FromCredentialType(std::wstring const & credentialTypeString, Enum & result);
        Common::ErrorCode FromPublic(::FABRIC_SECURITY_CREDENTIAL_KIND publicEnum, Enum & internalEnum);
        ::FABRIC_SECURITY_CREDENTIAL_KIND ToPublic(Enum internalEnum, ::FABRIC_SECURITY_CREDENTIAL_KIND convertedFrom);

        DECLARE_ENUM_STRUCTURED_TRACE(SecurityProvider);
    }
}
