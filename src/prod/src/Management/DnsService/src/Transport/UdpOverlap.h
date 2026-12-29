// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

import opensf.asio;

namespace DNS
{
    using UdpHandle = asio::ip::udp::socket::native_handle_type;

#if !defined(PLATFORM_UNIX)
    struct UDP_OVERLAPPED : OVERLAPPED
    {
        IUdpAsyncOp* _pOverlapOp;

        explicit UDP_OVERLAPPED(IUdpAsyncOp* op) : OVERLAPPED{}, _pOverlapOp(op) {}
    };
#endif
}
