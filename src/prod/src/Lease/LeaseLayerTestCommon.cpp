// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Endpoint.h"
#include "Common/Environment.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "LeaseLayerTestCommon.h"

import std;
import opensf.asio;
import opensf.common.strings;
import opensf.common.tracing;

namespace LeaseLayerTestCommon
{
   void PrintLeaseTaefTestSummary(LONG passCount, LONG failCount)
    {
        Trace.WriteInfo(TraceType, "Pass Count: {0}", passCount);
        Trace.WriteInfo(TraceType, "Fail Count: {0}", failCount);
        
        if (failCount != 0)
        {
            Trace.WriteInfo(TraceType, "[FAIL]");
        }
        else
        {
            Trace.WriteInfo(TraceType, "[PASS]");          
        }
    }
   
    bool GetAddressesHelper(
       TRANSPORT_LISTEN_ENDPOINT & socketAddress1, 
       TRANSPORT_LISTEN_ENDPOINT & socketAddress2, 
       TRANSPORT_LISTEN_ENDPOINT & socketAddress6_1, 
       TRANSPORT_LISTEN_ENDPOINT & socketAddress6_2,
       bool & foundV4,
       bool & foundV6
       )    
    {
        std::wstring host = L"localhost";
#if !defined(PLATFORM_UNIX)
        Common::Environment::GetMachineFQDN(host);
#endif
        asio::io_context io;
        asio::ip::tcp::resolver resolver(io);
        std::error_code error;
        auto addresses = resolver.resolve(Common::StringUtility::Utf16ToUtf8(host), "",
            asio::ip::tcp::resolver::address_configured, error);
        if (error)
        {
            Trace.WriteInfo(TraceType, "Cannot resolve {0}: {1}", host, error.message());
            return false;
        }

        for (auto const & entry : addresses)
        {
            auto address = entry.endpoint().address();
            bool ipv4 = address.is_v4();
            auto & found = ipv4 ? foundV4 : foundV6;
            if (found) continue;

            auto & first = ipv4 ? socketAddress1 : socketAddress6_1;
            auto & second = ipv4 ? socketAddress2 : socketAddress6_2;
            auto text = Common::StringUtility::Utf8ToUtf16(address.to_string());
            if (text.size() >= std::size(first.Address)) return false;
            first = {};
            std::ranges::copy(text, first.Address);
            first.ResolveType = ipv4 ? AF_INET : AF_INET6;
            first.Port = 20018;
            second = first;
            second.Port = 20019;
            found = true;
            if (foundV4 && foundV6) break;
        }
        return foundV4 || foundV6;
    }

}
