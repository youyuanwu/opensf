// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <stddef.h>
#include <vector>
#include "Common/ByteBufferTypes.h"
#include "Common/Win32Types.h"
#include "serialization/inc/Serialization.h"

struct FABRIC_OPERATION_DATA_BUFFER;
class KBuffer;

namespace Common
{
    class ErrorCode;

    struct FabricSerializer
    {
        static ErrorCode Serialize(Serialization::IFabricSerializable const * serializable, ByteBuffer & bytes);

        static ErrorCode Deserialize(Serialization::IFabricSerializable & serializable, ByteBuffer & bytes);

        static ErrorCode Deserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, void * buffer);

        static ErrorCode EstimateSize(Serialization::IFabricSerializable const & object, size_t & size);

    protected:
        // Keep the original symbols, but expose stream ownership only through KtlFabricSerializer.
        static ErrorCode Serialize(Serialization::IFabricSerializable const * serializable, KSharedPtr<KBuffer> & bytes);

        static SfStatus Serialize(Serialization::IFabricSerializable const * serializable, KBuffer & bytes);

        // This serializer method is used by the replicated store to serialize atomic replication operations to avoid an extra memory copy
        static ErrorCode Serialize(Serialization::IFabricSerializable const * serializable, Serialization::IFabricSerializableStreamUPtr & streamUPtr, std::uint32_t maxGrowBy = 0);

        // This de-serializer method is used by the replicated store to deserialize atomic replication operations to avoid an extra memory copy
        static ErrorCode Deserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, std::vector<Serialization::FabricIOBuffer> const & buffers);

        static ErrorCode GetOperationBuffersFromSerializableStream(Serialization::IFabricSerializableStreamUPtr const & streamUPtr, std::vector<FABRIC_OPERATION_DATA_BUFFER> & buffers, std::uint32_t & totalSize);

        static Serialization::IFabricSerializableStreamUPtr CreateSerializableStream();

        static SfStatus CreateKBufferFromStream(Serialization::IFabricSerializableStream const& stream, KSharedPtr<KBuffer>& mergeBuffer);

    private:
        static SfStatus InnerGetOperationBuffersFromSerializableStream(Serialization::IFabricSerializableStreamUPtr const & streamUPtr, std::vector<FABRIC_OPERATION_DATA_BUFFER> & buffers, std::uint32_t & totalSize);

        // This serializer method is used by the replicated store to serialize atomic replication operations to avoid a memory copy
        static SfStatus InnerSerialize(Serialization::IFabricSerializable const * serializable, Serialization::IFabricSerializableStreamUPtr & streamUPtr, std::uint32_t maxGrowBy = 0);

        static SfStatus InnerSerialize(Serialization::IFabricSerializable const * serializable, ByteBuffer & bytes);

        static SfStatus InnerDeserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, void * buffer);

        static SfStatus InnerDeserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, std::vector<Serialization::FabricIOBuffer> const & buffers);
    };

}
