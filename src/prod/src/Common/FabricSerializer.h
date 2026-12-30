// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>
#include "Common/NtStatusInterop.h"
import opensf.fabrictypes;
#include <stddef.h>
#include "Common/ByteBufferTypes.h"
#include "Common/ErrorCode.h"
#include "Common/FabricSerializationHelper.h"
#include "Common/SizeEstimationMacros.h"

namespace Common
{

const SfStatus K_STATUS_NULL_REF_POINTER = KtlStatusCode(STATUS_SEVERITY_ERROR, FacilityKtl, 39);
const SfStatus K_STATUS_OTHER_SERIALIZATION_ERRORS = KtlStatusCode(STATUS_SEVERITY_ERROR, FacilityKtl, 40);

    struct FabricSerializer
    {
        static ErrorCode Serialize(Serialization::IFabricSerializable const * serializable, ByteBuffer & bytes);

        static ErrorCode Serialize(Serialization::IFabricSerializable const * serializable, KBuffer::SPtr & bytes);

        static SfStatus Serialize(Serialization::IFabricSerializable const * serializable, KBuffer & bytes);

        // This serializer method is used by the replicated store to serialize atomic replication operations to avoid an extra memory copy
        static ErrorCode Serialize(Serialization::IFabricSerializable const * serializable, Serialization::IFabricSerializableStreamUPtr & streamUPtr, Win32ULong maxGrowBy = 0);

        static ErrorCode Deserialize(Serialization::IFabricSerializable & serializable, ByteBuffer & bytes);

        static ErrorCode Deserialize(Serialization::IFabricSerializable & serializable, Win32ULong size, void * buffer);

        // This de-serializer method is used by the replicated store to deserialize atomic replication operations to avoid an extra memory copy
        static ErrorCode Deserialize(Serialization::IFabricSerializable & serializable, Win32ULong size, std::vector<Serialization::FabricIOBuffer> const & buffers);

        static ErrorCode GetOperationBuffersFromSerializableStream(Serialization::IFabricSerializableStreamUPtr const & streamUPtr, std::vector<FABRIC_OPERATION_DATA_BUFFER> & buffers, Win32ULong & totalSize);

        static ErrorCode EstimateSize(Serialization::IFabricSerializable const & object, size_t & size);

        static Serialization::IFabricSerializableStreamUPtr CreateSerializableStream();

        static SfStatus CreateKBufferFromStream(Serialization::IFabricSerializableStream const& stream, KBuffer::SPtr& mergeBuffer);

    private:
        static SfStatus InnerGetOperationBuffersFromSerializableStream(Serialization::IFabricSerializableStreamUPtr const & streamUPtr, std::vector<FABRIC_OPERATION_DATA_BUFFER> & buffers, Win32ULong & totalSize);

        // This serializer method is used by the replicated store to serialize atomic replication operations to avoid a memory copy
        static SfStatus InnerSerialize(Serialization::IFabricSerializable const * serializable, Serialization::IFabricSerializableStreamUPtr & streamUPtr, Win32ULong maxGrowBy = 0);

        static SfStatus InnerSerialize(Serialization::IFabricSerializable const * serializable, ByteBuffer & bytes);

        static SfStatus InnerDeserialize(Serialization::IFabricSerializable & serializable, Win32ULong size, void * buffer);

        static SfStatus InnerDeserialize(Serialization::IFabricSerializable & serializable, Win32ULong size, std::vector<Serialization::FabricIOBuffer> const & buffers);
    };

}
