#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include "Common/ErrorCode.h"
#include "serialization/inc/FabricIOBuffer.h"

import opensf.fabrictypes;
import opensf.win32.errors;

namespace Store
{
    inline Common::ErrorCode CollectOperationBuffers(
        FABRIC_OPERATION_DATA_BUFFER const * source,
        std::uint32_t count,
        std::vector<Serialization::FabricIOBuffer> & buffers,
        std::uint32_t & totalSize)
    {
        buffers.clear();
        totalSize = 0;
        if (count && !source) return Common::ErrorCodeValue::ArgumentNull;

        std::span segments(source, count);
        std::uint32_t size = 0;
        for (auto const & segment : segments)
        {
            if (segment.BufferSize && !segment.Buffer) return Common::ErrorCodeValue::ArgumentNull;
            if (segment.BufferSize > UINT32_MAX - size)
                return Common::ErrorCode::FromWin32Error(opensf::win32::ArithmeticOverflow);
            size += segment.BufferSize;
        }

        buffers.reserve(count);
        for (auto const & segment : segments)
            buffers.emplace_back(reinterpret_cast<std::byte *>(segment.Buffer), segment.BufferSize);
        totalSize = size;
        return Common::ErrorCodeValue::Success;
    }
}
