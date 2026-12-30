// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include <vector>
#if defined(PLATFORM_UNIX)
#include <sys/socket.h>
#else
#include <windows.h>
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
            /* [out] */ std::vector<std::wstring> & list
            );

        ErrorCode GetDnsServersPerAdapter(
            /* [out] */ std::map<std::wstring, std::vector<std::wstring>> & map
            );

        ErrorCode GetIpAddressesPerAdapter(
            /* [out] */ std::map<std::wstring, std::vector<Common::IPPrefix>> & map,
            bool byFriendlyName = false
            );

        ErrorCode GetIpAddressOnAdapter(
            /* [in] */ std::wstring adapterName,
            decltype(sockaddr::sa_family) addressFamily,
            /* [out] */ std::wstring & ipAddress
        );

        ErrorCode GetAdapterAddressOnTheSameNetwork(
            /* [in] */ std::wstring input,
            /* [out] */ std::wstring& output
            );

        ErrorCode GetGatewaysPerAdapter(
            /* [out] */ std::map<std::wstring, std::vector<std::wstring>> &map
            );

        ErrorCode GetFirstNonLoopbackAddress(
            std::map<std::wstring, std::vector<Common::IPPrefix>> addressesPerAdapter,
            /* [out] */ std::wstring &nonLoopbackIp
            );
    }
}
