// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/StringLiteral.h"
#include "Transport/Constants.h"

import std;

namespace Transport
{
    using namespace Common;

    StringLiteral const Constants::TcpTrace("Tcp");
    StringLiteral const Constants::MemoryTrace("Memory");
    StringLiteral const Constants::DemuxerTrace("Demuxer");
    StringLiteral const Constants::ConfigTrace("Config");
    Global<std::wstring> const Constants::ClaimsTokenError = make_global<std::wstring>(L"ClaimsTokenError");
    Global<std::wstring> const Constants::ConnectionAuth = make_global<std::wstring>(L"ConnectionAuth");
    StringLiteral const Constants::PartitionIdString("PartitionId");
    Global<std::wstring> const Constants::PartitionIdWString = make_global<std::wstring>(L"PartitionId");
    Global<std::wstring> const Constants::ClaimsMessageAction = make_global<std::wstring>(L"Claims");
    Global<std::wstring> const Constants::ReconnectAction = make_global<std::wstring>(L"Reconnect");
}
