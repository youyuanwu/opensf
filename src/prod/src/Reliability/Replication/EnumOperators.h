// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/ComPointerFwd.h"
#include "Common/Win32Types.h"

struct IFabricOperationData;
struct IFabricBatchOperationData;

Common::TextWriter& operator << (/* [in] */ Common::TextWriter & w, FABRIC_OPERATION_TYPE const & val);
Common::TextWriter& operator << (/* [in] */ Common::TextWriter & w, FABRIC_OPERATION_METADATA const & val);
Common::TextWriter& operator << (/* [in] */ Common::TextWriter & w, FABRIC_SERVICE_PARTITION_ACCESS_STATUS const & val);
Common::TextWriter& operator << (/* [in] */ Common::TextWriter & w, FABRIC_REPLICA_SET_QUORUM_MODE const & val);
Common::TextWriter& operator << (/* [in] */ Common::TextWriter & w, FABRIC_EPOCH const & val);

bool operator == (FABRIC_EPOCH const & a, FABRIC_EPOCH const & b);
bool operator != (FABRIC_EPOCH const & a, FABRIC_EPOCH const & b);
bool operator < (FABRIC_EPOCH const & a, FABRIC_EPOCH const & b);
bool operator <= (FABRIC_EPOCH const & a, FABRIC_EPOCH const & b);

Common::SfResult ValidateOperation(
    Common::ComPointer<IFabricOperationData> const & operationPointer, 
    std::int64_t maxSize,
    /* [out][optional] */ std::wstring & errorMessage);

Common::SfResult ValidateBatchOperation(
    Common::ComPointer<IFabricBatchOperationData> const & batchOperationPointer, 
    std::int64_t maxSize,
    /* [out][optional] */ std::wstring & errorMessage);
