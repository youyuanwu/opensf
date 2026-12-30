// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ErrorCode.h"
#include "TransactionSettings.h"

import std;
import opensf.fabrictypes;

using namespace Common;
using namespace Store;

TransactionSettings::TransactionSettings()
    : serializationBlockSize_(0)
{
} 

TransactionSettings::TransactionSettings(Common::Win32ULong serializationBlockSize)
    : serializationBlockSize_(serializationBlockSize)
{
} 

ErrorCode TransactionSettings::FromPublicApi(/* [in] */ FABRIC_KEY_VALUE_STORE_TRANSACTION_SETTINGS const& publicSettings)
{
    serializationBlockSize_ = publicSettings.SerializationBlockSize;

    return ErrorCodeValue::Success;
}
