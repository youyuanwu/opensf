// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

import opensf.asio;

namespace Transport
{
    using ConstBuffer = Common::const_buffer;
    using MutableBuffer = Common::mutable_buffer;

    using SendDescriptor = asio::const_buffer;
    using ReceiveDescriptor = asio::mutable_buffer;

    inline SendDescriptor ToSendDescriptor(ConstBuffer buffer)
    {
        return {buffer.data(), buffer.size()};
    }
}
