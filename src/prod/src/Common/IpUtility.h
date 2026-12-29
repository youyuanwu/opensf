// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include <vector>
#include <windows.h>
#if defined(PLATFORM_UNIX)
#include <sys/socket.h>
#else
#include <winsock2.h>
#include <ws2def.h>
#endif
#include "Common/ErrorCode.h"
#include "Common/IpAddressPrefix.h"

namespace Common
{
    namespace IpUtility
    {
        ErrorCode GetDnsServers(
            __out std::vector<std::wstring> & list
            );

        ErrorCode GetDnsServersPerAdapter(
            __out std::map<std::wstring, std::vector<std::wstring>> & map
            );

        ErrorCode GetIpAddressesPerAdapter(
            __out std::map<std::wstring, std::vector<Common::IPPrefix>> & map,
            bool byFriendlyName = FALSE
            );

        ErrorCode GetIpAddressOnAdapter(
            __in std::wstring adapterName,
            decltype(sockaddr::sa_family) addressFamily,
            __out std::wstring & ipAddress
        );

        ErrorCode GetAdapterAddressOnTheSameNetwork(
            __in std::wstring input,
            __out std::wstring& output
            );

        ErrorCode GetGatewaysPerAdapter(
            __out std::map<std::wstring, std::vector<std::wstring>> &map
            );

        ErrorCode GetFirstNonLoopbackAddress(
            std::map<std::wstring, std::vector<Common::IPPrefix>> addressesPerAdapter,
            __out std::wstring &nonLoopbackIp
            );
    }
}
