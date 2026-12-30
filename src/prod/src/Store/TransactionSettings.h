// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Win32Types.h"

namespace Store
{
    class TransactionSettings
    {
    public:
        TransactionSettings();
        TransactionSettings(Common::Win32ULong serializationBlockSize);

        __declspec(property(get=get_SerializationBlockSize)) Common::Win32ULong SerializationBlockSize;
        Common::Win32ULong get_SerializationBlockSize() const { return serializationBlockSize_; }

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_KEY_VALUE_STORE_TRANSACTION_SETTINGS const&);

    private:
        Common::Win32ULong serializationBlockSize_;
    };
}
