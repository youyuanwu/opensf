#pragma once

#include <ktl.h>
#include "serialization/inc/Serialization.h"
#include "Common/FabricSerializer.h"

namespace Common
{
    struct KtlFabricSerializer final : private FabricSerializer
    {
        using FabricSerializer::Serialize;
        using FabricSerializer::Deserialize;
        using FabricSerializer::CreateSerializableStream;
        using FabricSerializer::CreateKBufferFromStream;
        using FabricSerializer::GetOperationBuffersFromSerializableStream;
    };
}
