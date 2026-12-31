// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include "Common/ErrorCode.h"
#include "Common/GlobalFwd.h"
#include "Common/RwLock.h"

namespace Common
{
    class TestPortHelper
    {
    public:
        typedef std::map<std::uint16_t/*port*/, int/*owner process id*/> PortMap;

        static void GetPorts(std::uint16_t numberOfPorts, std::uint16_t & startPort);
        static std::uint16_t GetNextLeasePort();
        static PortMap GetPortsInUse();
        static ErrorCode GetTcpPortOwnerInfo(std::uint16_t port, /* [out] */ std::wstring & ownerInfo);
        static ErrorCode GetTcp6PortOwnerInfo(std::uint16_t port, /* [out] */ std::wstring & ownerInfo);
        static ErrorCode GetTcpPortOwnerInfo(std::uint16_t port, /* [out] */ std::string & ownerInfo);
        static std::string GetTcpPortOwnerInfo(std::uint16_t port);
        static std::string GetNetStatTcp();

    private:
        TestPortHelper();

        static Common::GlobalWString EnvVarName_WinFabTestPorts;

        static const std::uint16_t DefaultStartPort;
        static const std::uint16_t DefaultEndPort;
        static const std::uint16_t DefaultEndLeasePort;

        static std::uint16_t startPort_;
        static std::uint16_t endPort_;
        static std::uint16_t endLeasePort_;
        static std::uint16_t currentIndex_;
        static std::uint16_t leaseIndex_;

        static ExclusiveLock portLock_;
    };
}
