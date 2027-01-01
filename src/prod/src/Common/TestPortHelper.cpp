// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TestPortHelper.h"
import opensf.win32.scalars;
import opensf.win32.errors;
#include <netinet/in.h>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/ByteBuffer.h"
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Global.h"
#include "Common/OperationFlags.h"
#include "Common/Parse.h"
#include "Common/ProcessUtility.h"
#include "Common/RwLock.h"
#include "Common/StringLiteral.h"
#include "Common/Types.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.process;

using namespace Common;

GlobalWString TestPortHelper::EnvVarName_WinFabTestPorts = make_global<std::wstring>(L"WinFabTestPorts");
std::uint16_t const TestPortHelper::DefaultStartPort = 22000;
std::uint16_t const TestPortHelper::DefaultEndPort = 22979;
std::uint16_t const TestPortHelper::DefaultEndLeasePort = 22999;

std::uint16_t TestPortHelper::startPort_ = 0;
std::uint16_t TestPortHelper::endPort_ = 0;
std::uint16_t TestPortHelper::endLeasePort_ = 0;
std::uint16_t TestPortHelper::currentIndex_ = 0;
std::uint16_t TestPortHelper::leaseIndex_ = 0;

ExclusiveLock TestPortHelper::portLock_;

StringLiteral const TraceComponent("TestPortHelper");
WStringLiteral const TraceTypeGetPorts(L"GetPorts");
WStringLiteral const TraceGetPortOwnerInfo(L"GetPortOwnerInfo");

static const int GetTcpTableRetryLimit = 3;

std::uint16_t TestPortHelper::GetNextLeasePort()
{
    std::uint16_t nextPort = endPort_ + 1 + leaseIndex_;
    if (nextPort == endLeasePort_)
    {
        leaseIndex_ = 0;
    }
    else
    {
        ++leaseIndex_;
    }

    return nextPort;
}

void TestPortHelper::GetPorts(std::uint16_t numberOfPorts, std::uint16_t & startPort)
{
    AcquireExclusiveLock grab(portLock_);
    if(startPort_ == 0 && endPort_ == 0)
    {
        std::wstring ports;
        if(Environment::GetEnvironmentVariableW(TestPortHelper::EnvVarName_WinFabTestPorts, ports, NOTHROW()))
        {
            StringCollection portsCollection;
            StringUtility::Split<std::wstring>(ports, portsCollection, L",");
            if(portsCollection.size() == 2)
            {
                startPort_ = static_cast<std::uint16_t>(Int32_Parse(portsCollection[0]));
                endLeasePort_ = static_cast<std::uint16_t>(Int32_Parse(portsCollection[1]));
                ASSERT_IF(endLeasePort_ - startPort_ < 500, "Not enough ports supplied to TestPortHelpers");
                endPort_ = endLeasePort_ - 20;
            }
            else
            {
                Trace.WriteWarning(
                    TraceComponent,
                    std::wstring(TraceTypeGetPorts.begin()),
                    "Invalid environment {0}. Reverting to default",
                    ports);
                startPort_ = TestPortHelper::DefaultStartPort;
                endPort_ = TestPortHelper::DefaultEndPort;
                endLeasePort_ = TestPortHelper::DefaultEndLeasePort;
            }
        }
        else
        {
            Trace.WriteNoise(
                TraceComponent,
                std::wstring(TraceTypeGetPorts.begin()),
                "Env {0} not set. Reverting to default",
                TestPortHelper::EnvVarName_WinFabTestPorts);
            startPort_ = TestPortHelper::DefaultStartPort;
            endPort_ = TestPortHelper::DefaultEndPort;
            endLeasePort_ = TestPortHelper::DefaultEndLeasePort;
        }

        currentIndex_ = startPort_;
    }

    ASSERT_IF(numberOfPorts > (endPort_ - startPort_) + 1, "Cannot assign {0} ports at TestPortHelper", numberOfPorts);

    if((currentIndex_ + numberOfPorts - 1) <= endPort_)
    {
        Trace.WriteInfo(
            TraceComponent,
            std::wstring(TraceTypeGetPorts.begin()),
            "Allocating test ports from [{0}, {1}]: start = {2} count = {3}",
            startPort_,
            endPort_,
            currentIndex_,
            numberOfPorts);

        startPort = currentIndex_;
        currentIndex_  = currentIndex_ + numberOfPorts;
    }
    else
    {
        Trace.WriteInfo(
            TraceComponent,
            std::wstring(TraceTypeGetPorts.begin()),
            "Allocating overflow test ports from [{0}, {1}]: count = {2}",
            startPort_,
            endPort_,
            numberOfPorts);

        startPort = startPort_;
        currentIndex_ = startPort_ + numberOfPorts;
    }
}

#if !defined(PLATFORM_UNIX)
template <typename TTcpTable, typename TTcpRow>
ErrorCode GetTcpPortOwnerInfoImpl(
    ULONG (*TcpTableFunc) (TTcpTable* tcpTable, PULONG sizePointer, BOOL order),
    std::uint16_t port,
    std::wstring _Out_ & ownerInfo)
{
    ownerInfo.clear();

    ULONG buffSize = 0;
    auto const getSizeErr = TcpTableFunc(nullptr, &buffSize, false);
    if (getSizeErr != ERROR_INSUFFICIENT_BUFFER)
    {
        Trace.WriteWarning(
            TraceComponent,
            TraceGetPortOwnerInfo.begin(),
            "GetTcpTable() for buffer size failed with {0}",
            getSizeErr);

        return ErrorCode::FromWin32Error(getSizeErr);
    }

    std::vector<std::byte> buffer;
    for(int i = 0; ; ++i)
    {
        buffer.resize(buffSize);
        auto const getTableErr = TcpTableFunc(reinterpret_cast<TTcpTable*>(buffer.data()), &buffSize, false);
        if (getTableErr == NO_ERROR) break;

        if ((getTableErr == ERROR_INSUFFICIENT_BUFFER) && (i < GetTcpTableRetryLimit)) continue;

        Trace.WriteWarning(
            TraceComponent,
            TraceGetPortOwnerInfo.begin(),
            "GetTcpTable() failed with {0}",
            getSizeErr);

        return ErrorCode::FromWin32Error(getSizeErr);
    }

    TTcpTable const & socketTable = reinterpret_cast<TTcpTable&>(buffer.front());
    for (std::uint32_t ix = 0; ix < socketTable.dwNumEntries; ++ix)
    {
        TTcpRow const & tcpRow = socketTable.table[ix];
        std::uint16_t localPort = ntohs(static_cast<std::uint16_t>(tcpRow.dwLocalPort));
        if (localPort == port)
        {
            ownerInfo = wformatString("process {0}", tcpRow.dwOwningPid);
            if (tcpRow.dwOwningPid != 0) // 0 means socket is in wait states
            {
                std::wstring processImageName;
                if (ProcessUtility::GetProcessImageName(tcpRow.dwOwningPid, processImageName).IsSuccess())
                {
                    ownerInfo += L' ';
                    ownerInfo += std::move(processImageName);
                }
            }

            return ErrorCode();
        }
    }

    return ErrorCodeValue::OperationFailed;
}
#endif

template <typename TTcpTable, typename TTcpRow>
TestPortHelper::PortMap GetPortsInUseImpl(ULONG(*TcpTableFunc) (TTcpTable* tcpTable, PULONG sizePointer, BOOL order))
{
    TestPortHelper::PortMap portsInUse;

    ULONG buffSize = 0;
    auto const getSizeErr = TcpTableFunc(nullptr, &buffSize, false);
    if (getSizeErr != opensf::win32::InsufficientBuffer)
    {
        Trace.WriteWarning(
            TraceComponent,
            TraceGetPortOwnerInfo.begin(),
            "GetTcpTable() for buffer size failed with {0}",
            getSizeErr);

        return portsInUse; 
    }

    ByteBuffer buffer;
    for(int i = 0; ; ++i)
    {
        buffer.resize(buffSize);
        auto const getTableErr = TcpTableFunc(reinterpret_cast<TTcpTable*>(buffer.data()), &buffSize, false);
        if (getTableErr == opensf::win32::Success) break;

        if ((getTableErr == opensf::win32::InsufficientBuffer) && (i < GetTcpTableRetryLimit)) continue;

        Trace.WriteWarning(
            TraceComponent,
            TraceGetPortOwnerInfo.begin(),
            "GetTcpTable() failed with {0}",
            getSizeErr);

        return portsInUse; 
    }

    TTcpTable const & socketTable = reinterpret_cast<TTcpTable&>(buffer.front());
    for (std::uint32_t ix = 0; ix < socketTable.dwNumEntries; ++ix)
    {
        TTcpRow const & tcpRow = socketTable.table[ix];
        std::uint16_t localPort = ntohs(static_cast<std::uint16_t>(tcpRow.dwLocalPort));
        portsInUse.insert(std::make_pair(localPort, tcpRow.dwOwningPid));
    }

    return portsInUse;
}
 
#ifdef PLATFORM_UNIX


//
// copied from iphlpapi.h {
//

#define ANY_SIZE 1

typedef enum {
    MIB_TCP_STATE_CLOSED     =  1,
    MIB_TCP_STATE_LISTEN     =  2,
    MIB_TCP_STATE_SYN_SENT   =  3,
    MIB_TCP_STATE_SYN_RCVD   =  4,
    MIB_TCP_STATE_ESTAB      =  5,
    MIB_TCP_STATE_FIN_WAIT1  =  6,
    MIB_TCP_STATE_FIN_WAIT2  =  7,
    MIB_TCP_STATE_CLOSE_WAIT =  8,
    MIB_TCP_STATE_CLOSING    =  9,
    MIB_TCP_STATE_LAST_ACK   = 10,
    MIB_TCP_STATE_TIME_WAIT  = 11,
    MIB_TCP_STATE_DELETE_TCB = 12,
} MIB_TCP_STATE;

typedef enum  { 
  TcpConnectionOffloadStateInHost      = 0,
  TcpConnectionOffloadStateOffloading  = 1,
  TcpConnectionOffloadStateOffloaded   = 2,
  TcpConnectionOffloadStateUploading   = 3,
  TcpConnectionOffloadStateMax         = 4
} TCP_CONNECTION_OFFLOAD_STATE;

typedef struct _MIB_TCPROW2 {
  std::uint32_t                dwState;
  std::uint32_t                dwLocalAddr;
  std::uint32_t                dwLocalPort;
  std::uint32_t                dwRemoteAddr;
  std::uint32_t                dwRemotePort;
  std::uint32_t                dwOwningPid;
  TCP_CONNECTION_OFFLOAD_STATE dwOffloadState;
} MIB_TCPROW2, *PMIB_TCPROW2;

typedef struct _MIB_TCPTABLE2 {
  std::uint32_t dwNumEntries;
  MIB_TCPROW2   table[ANY_SIZE];
} MIB_TCPTABLE2, *PMIB_TCPTABLE2;

typedef struct _MIB_TCP6ROW2 {
  in6_addr                     LocalAddr;
  std::uint32_t                dwLocalScopeId;
  std::uint32_t                dwLocalPort;
  in6_addr                     RemoteAddr;
  std::uint32_t                dwRemoteScopeId;
  std::uint32_t                dwRemotePort;
  MIB_TCP_STATE                State;
  std::uint32_t                dwOwningPid;
  TCP_CONNECTION_OFFLOAD_STATE dwOffloadState;
} MIB_TCP6ROW2, *PMIB_TCP6ROW2;

typedef struct _MIB_TCP6TABLE2 {
  std::uint32_t dwNumEntries;
  MIB_TCP6ROW2  table[ANY_SIZE];
} MIB_TCP6TABLE2, *PMIB_TCP6TABLE2;

// } iphlpapi.h

static std::vector<std::string> ReadProcLines(std::string const & path)
{
    std::ifstream procFile(path, std::ifstream::in);
    std::vector<std::string> lines;

    // ignore the header line
    std::string line;
    if (!std::getline(procFile, line))
    {
        return lines;
    }

    while (std::getline(procFile, line))
    {
        StringUtility::TrimWhitespaces(line);
        if (line.empty()) continue;

        lines.emplace_back(std::move(line));
    }

    return lines;
}

template <typename TTcpTable, typename TTcpRow>
ULONG GetTcpTableImpl(
    /* [in] */ std::string const & procFile,
    /* [out] */ TTcpTable * TcpTable,
    /* [in][out] */ PULONG SizePointer,
    /* [in] */ BOOL Order)
{
    Invariant(!Order);

    if (!SizePointer)
    {
        return opensf::win32::InvalidParameter;
    }

    auto lines = ReadProcLines(procFile);
    if (lines.empty())
    {
        return opensf::win32::Success;
    }

    std::size_t const sizeNeeded = sizeof(TTcpTable) + (lines.size() - 1) * sizeof(TTcpRow);
    if (*SizePointer < sizeNeeded)
    {
        // Request space larger than needed in case the number of rows grow for next call
        *SizePointer = sizeNeeded * 2;
        return opensf::win32::InsufficientBuffer;
    }

    TcpTable->dwNumEntries = 0;
    *SizePointer = sizeof(TTcpTable) - sizeof(TTcpRow);
    for(auto const & line : lines)
    {
        std::vector<std::string> tokens;
        StringUtility::Split<std::string>(line, tokens, " :");
        if (tokens.size() < 3) continue;

        std::uint16_t port = 0;
        std::stringstream(tokens[2]) >> std::hex >> port;
        TcpTable->table[TcpTable->dwNumEntries] = { .dwLocalPort = htons(port) };
        ++ TcpTable->dwNumEntries;
        *SizePointer += sizeof(TTcpRow);
    }

    return opensf::win32::Success;
}

ULONG GetTcpTable2(/* [out] */ PMIB_TCPTABLE2 TcpTable, /* [in][out] */ PULONG SizePointer, /* [in] */ BOOL Order)
{
    return GetTcpTableImpl<MIB_TCPTABLE2, MIB_TCPROW2>("/proc/net/tcp", TcpTable, SizePointer, Order);
}

ULONG GetTcp6Table2(/* [out] */ PMIB_TCP6TABLE2 TcpTable, /* [in][out] */ PULONG SizePointer, /* [in] */ BOOL Order)
{
    return GetTcpTableImpl<MIB_TCP6TABLE2, MIB_TCP6ROW2>("/proc/net/tcp6", TcpTable, SizePointer, Order);
}

std::string TestPortHelper::GetNetStatTcp()
{
    auto output = opensf::os::capture_process(std::vector<std::string>{"netstat", "-a", "-t", "-p"});
    return output ? std::move(output->out) : std::string{};
}

std::string TestPortHelper::GetTcpPortOwnerInfo(std::uint16_t port)
{
    std::string owner;
    GetTcpPortOwnerInfo(port, owner);
    return owner;
}

ErrorCode TestPortHelper::GetTcpPortOwnerInfo(std::uint16_t port, std::string & ownerInfo)
{
    ownerInfo.clear();

    auto output = opensf::os::capture_process(std::vector<std::string>{"netstat", "-t", "-l", "-n", "-p"});
    if (!output) { return ErrorCode::FromErrno(output.error().value()); }
    if (output->status != 0) { return ErrorCodeValue::OperationFailed; }
    auto suffix = ":" + std::to_string(port);
    std::istringstream lines(std::move(output->out));
    for (std::string line; std::getline(lines, line);)
    {
        std::istringstream fields(line);
        std::string protocol, rx, tx, local, remote, state;
        if (fields >> protocol >> rx >> tx >> local >> remote >> state &&
            local.ends_with(suffix) && state == "LISTEN" && fields >> ownerInfo)
            return ErrorCode::Success();
    }
    return ErrorCodeValue::NotFound;
}

#else

ErrorCode TestPortHelper::GetTcpPortOwnerInfo(std::uint16_t port, std::wstring & ownerInfo)
{
    return GetTcpPortOwnerInfoImpl<MIB_TCPTABLE2, MIB_TCPROW2>(::GetTcpTable2, port, ownerInfo);
}

ErrorCode TestPortHelper::GetTcp6PortOwnerInfo(std::uint16_t port, std::wstring & ownerInfo)
{
    return GetTcpPortOwnerInfoImpl<MIB_TCP6TABLE2, MIB_TCP6ROW2>(::GetTcp6Table2, port, ownerInfo);
}

#endif

TestPortHelper::PortMap TestPortHelper::GetPortsInUse()
{
    auto portsInUse = GetPortsInUseImpl<MIB_TCPTABLE2, MIB_TCPROW2>(::GetTcpTable2);
    auto portsInUseIpV6 = GetPortsInUseImpl<MIB_TCP6TABLE2, MIB_TCP6ROW2>(::GetTcp6Table2);
    portsInUse.insert(portsInUseIpV6.begin(), portsInUseIpV6.end()); 
    return portsInUse;
}
