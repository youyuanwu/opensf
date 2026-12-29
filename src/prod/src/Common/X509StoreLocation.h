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

    namespace X509StoreLocation
    {
        enum Enum
        {
            // Native system store flags, not the public FABRIC_X509_STORE_LOCATION values.
            CurrentUser = 1 << 16,
            LocalMachine = 2 << 16
        };
		
        Common::ErrorCode Parse(std::wstring const & providerString, Enum & result);
        Common::ErrorCode FromPublic(::FABRIC_X509_STORE_LOCATION publicEnum, X509StoreLocation::Enum & internalEnum);
        ::FABRIC_X509_STORE_LOCATION ToPublic(X509StoreLocation::Enum internalEnum);

        Common::ErrorCode PlatformValidate(Enum e);

        void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
    }
}

#define PLATFORM_VALIDATE(e) { auto err = Common::X509StoreLocation::PlatformValidate(e); if (!err.IsSuccess()) return err; }
