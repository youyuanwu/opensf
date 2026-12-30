// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include "Common/ErrorCode.h"
#include "Common/GlobalFwd.h"
#include "Common/IntegerTypes.h"
#include "Common/RwLock.h"

namespace Common
{
    class TestPortHelper
    {
    public:
        typedef std::map<uint16/*port*/, int/*owner process id*/> PortMap;

        static void GetPorts(uint16 numberOfPorts, uint16 & startPort);
        static uint16 GetNextLeasePort();
        static PortMap GetPortsInUse();
        static ErrorCode GetTcpPortOwnerInfo(uint16 port, /* [out] */ std::wstring & ownerInfo);
        static ErrorCode GetTcp6PortOwnerInfo(uint16 port, /* [out] */ std::wstring & ownerInfo);
        static ErrorCode GetTcpPortOwnerInfo(uint16 port, /* [out] */ std::string & ownerInfo);
        static std::string GetTcpPortOwnerInfo(uint16 port);
        static std::string GetNetStatTcp();

    private:
        TestPortHelper();

        static Common::GlobalWString EnvVarName_WinFabTestPorts;

        static const uint16 DefaultStartPort;
        static const uint16 DefaultEndPort;
        static const uint16 DefaultEndLeasePort;

        static uint16 startPort_;
        static uint16 endPort_;
        static uint16 endLeasePort_;
        static uint16 currentIndex_;
        static uint16 leaseIndex_;

        static ExclusiveLock portLock_;
    };
}
