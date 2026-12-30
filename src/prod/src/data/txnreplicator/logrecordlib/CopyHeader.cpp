// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "CopyTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;
using namespace Data::Utilities;

CopyHeader::CopyHeader(
    /* [in] */ std::uint32_t version,
    /* [in] */ CopyStage::Enum copyStage,
    /* [in] */ std::int64_t primaryReplicaId)
    : version_(version)
    , copyStage_(copyStage)
    , primaryReplicaId_(primaryReplicaId)
{
}

CopyHeader::~CopyHeader()
{
}

CopyHeader::SPtr CopyHeader::Create(
    /* [in] */ std::uint32_t version,
    /* [in] */ CopyStage::Enum copyStage,
    /* [in] */ std::int64_t primaryReplicaId,
    /* [in] */ KAllocator & allocator)
{
    CopyHeader* pointer = _new(COPYHEADER_TAG, allocator)CopyHeader(
        version, 
        copyStage, 
        primaryReplicaId);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return CopyHeader::SPtr(pointer);
}

CopyHeader::SPtr CopyHeader::Deserialize(
    /* [in] */ OperationData const & operationData,
    /* [in] */ KAllocator & allocator)
{
    KBuffer::CSPtr buffer = operationData[0];
    BinaryReader br(*buffer, allocator);

    std::uint32_t copyMetadataVersion;
    std::int32_t copyStageLong;
    std::int64_t copyPrimaryReplicaId;
    CopyStage::Enum copyStage;

    br.Read(copyMetadataVersion);

    br.Read(copyStageLong);
    copyStage = static_cast<CopyStage::Enum>(copyStageLong);

    br.Read(copyPrimaryReplicaId);

    ASSERT_IFNOT(
        copyMetadataVersion != 1 || buffer->QuerySize() == br.Position,
        "Invalid copy header during deserialization, version:{0}", 
        copyMetadataVersion);

    return Create(copyMetadataVersion, copyStage, copyPrimaryReplicaId, allocator);
}

KBuffer::SPtr CopyHeader::Serialize(
    /* [in] */ CopyHeader const & copyHeader,
    /* [in] */ KAllocator & allocator)
{
    BinaryWriter bw(allocator);

    bw.Write(copyHeader.version_);
    bw.Write(copyHeader.copyStage_);
    bw.Write(copyHeader.primaryReplicaId_);

    KBuffer::SPtr buffer;
    ktl::StatusCode status = KBuffer::Create(bw.Position, buffer, allocator);

    ASSERT_IFNOT(
        status == STATUS_SUCCESS,
        "CopyHeader::Serialize failed to allocate KBuffer with status {0:x}",
        status);

    buffer = bw.GetBuffer(0);

    return buffer;
}
