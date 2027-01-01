// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#ifdef PLATFORM_UNIX
#include <span>
import opensf.asio;
#endif

namespace Transport
{
    using ConstBuffer = Common::const_buffer;
    using MutableBuffer = Common::mutable_buffer;

#ifdef PLATFORM_UNIX
    using SendDescriptor = asio::const_buffer;
    using ReceiveDescriptor = asio::mutable_buffer;

    inline SendDescriptor ToSendDescriptor(ConstBuffer buffer)
    {
        return {buffer.data(), buffer.size()};
    }

    inline std::span<SendDescriptor> ConsumeSentBytes(std::span<SendDescriptor> buffers, size_t sent)
    {
        while (!buffers.empty() && sent >= buffers.front().size())
        {
            sent -= buffers.front().size();
            buffers = buffers.subspan(1);
        }
        if (sent)
        {
            CODING_ERROR_ASSERT(!buffers.empty());
            buffers.front() += sent;
        }
        return buffers;
    }
#else
    using SendDescriptor = ConstBuffer;
    using ReceiveDescriptor = MutableBuffer;
    inline ConstBuffer ToSendDescriptor(ConstBuffer buffer) { return buffer; }
#endif
}
