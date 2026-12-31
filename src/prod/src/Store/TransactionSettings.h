// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Store
{
    class TransactionSettings
    {
    public:
        TransactionSettings();
        TransactionSettings(std::uint32_t serializationBlockSize);

        __declspec(property(get=get_SerializationBlockSize)) std::uint32_t SerializationBlockSize;
        std::uint32_t get_SerializationBlockSize() const { return serializationBlockSize_; }

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_KEY_VALUE_STORE_TRANSACTION_SETTINGS const&);

    private:
        std::uint32_t serializationBlockSize_;
    };
}
