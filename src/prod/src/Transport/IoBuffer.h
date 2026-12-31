// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#ifdef PLATFORM_UNIX
#include <span>
#include <sys/uio.h>
#endif

namespace Transport
{
    using ConstBuffer = Common::const_buffer;
    using MutableBuffer = Common::mutable_buffer;

#ifdef PLATFORM_UNIX
    using SendDescriptor = iovec;
    using ReceiveDescriptor = iovec;

    inline iovec ToSendDescriptor(ConstBuffer buffer)
    {
        // writev shares iovec with readv but does not modify the payload.
        return {const_cast<std::byte*>(buffer.data()), buffer.size()};
    }

    inline iovec ToReceiveDescriptor(MutableBuffer buffer)
    {
        return {buffer.data(), buffer.size()};
    }

    inline std::span<iovec> ConsumeSentBytes(std::span<iovec> buffers, size_t sent)
    {
        while (!buffers.empty() && sent >= buffers.front().iov_len)
        {
            sent -= buffers.front().iov_len;
            buffers = buffers.subspan(1);
        }
        if (sent)
        {
            CODING_ERROR_ASSERT(!buffers.empty());
            auto & first = buffers.front();
            first.iov_base = static_cast<std::byte*>(first.iov_base) + sent;
            first.iov_len -= sent;
        }
        return buffers;
    }
#else
    using SendDescriptor = ConstBuffer;
    using ReceiveDescriptor = MutableBuffer;
    inline ConstBuffer ToSendDescriptor(ConstBuffer buffer) { return buffer; }
    inline MutableBuffer ToReceiveDescriptor(MutableBuffer buffer) { return buffer; }
#endif
}
