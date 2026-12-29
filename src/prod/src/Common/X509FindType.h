// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#if defined(OPENSF_IMPORT_FABRIC_TYPES)
import opensf.fabrictypes;
#else
#include <FabricTypes.h>
#endif
#include "Common/ErrorCode.h"

namespace Common
{
    class TextWriter;

    namespace X509FindType
    {
        enum Enum
        {
            // Native certificate search flags, distinct from the public Fabric enum.
            FindByThumbprint = 0x00010000,
            FindBySubjectName = 0x00020007,
            FindByCommonName = 0x00030007,
            FindByExtension = FABRIC_X509_FIND_TYPE_FINDBYEXTENSION,
        };

        Common::ErrorCode Parse(std::wstring const & providerString, Enum & result);
        Common::ErrorCode FromPublic(::FABRIC_X509_FIND_TYPE publicEnum, X509FindType::Enum & internalEnum);
        ::FABRIC_X509_FIND_TYPE ToPublic(X509FindType::Enum internalEnum);
		std::wstring EnumToString(Common::X509FindType::Enum value);
        void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
    }
}
