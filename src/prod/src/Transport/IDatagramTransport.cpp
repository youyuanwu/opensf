// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SystemHealthReportCode.h"
#include "Transport/ComponentImports.h"
#include "Transport/DatagramDeclarations.h"
#include "Transport/EventTypes.h"
#include "Transport/TcpIoContext.h"
#include "Transport/TransportConfig.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Transport;
using namespace Common;

namespace
{
    bool perMessageTraceDisabled[Actor::EndValidEnum];
    const StringLiteral TraceType("PerMessageTracing");

    void InitializePerMessageTracing()
    {
        auto disableList = TransportConfig::GetConfig().PerMessageTraceDisableList;
        std::vector<std::wstring> tokens;
        StringUtility::Split<std::wstring>(disableList, tokens, L",");
        if (tokens.empty())
        {
            textTrace.WriteInfo(TraceType, "no actor is disabled");
            return;
        }

        std::map<std::wstring, Actor::Enum, IsLessCaseInsensitiveComparer<std::wstring>> actorMap;
        for (int actor = Actor::Empty; actor < Actor::EndValidEnum; ++actor)
        {
            perMessageTraceDisabled[actor] = false;

            std::wstring key;
            StringWriter sw(key);
            Actor::WriteToTextWriter(sw, (Actor::Enum)actor);
            actorMap.emplace(std::move(key), (Actor::Enum)actor);
        }

        for (auto const & token : tokens)
        {
            auto iter = actorMap.find(token);
            if (iter != actorMap.cend())
            {
                perMessageTraceDisabled[iter->second] = true;
                textTrace.WriteInfo(TraceType, "disabled for actor {0}", iter->second);
                continue;
            }

            textTrace.WriteError(TraceType, "skipped invalid actor {0}", token);
        }
    }
}

#ifdef PLATFORM_UNIX

asio::io_context & Transport::TcpIoContext()
{
    struct Service
    {
        asio::io_context context;
        decltype(asio::make_work_guard(context)) work = asio::make_work_guard(context);
        std::thread worker{[this] { context.run(); }};
    };

    static auto service = make_global<Service>();
    return service->context;
}

EventLoopPool* IDatagramTransport::GetDefaultTransportEventLoopPool()
{
    static auto eventLoopPool = make_global<EventLoopPool>(L"Transport");
    return eventLoopPool.get();
}

#endif

IDatagramTransport::IDatagramTransport()
{
    static std::once_flag once;
    std::call_once(once, InitializePerMessageTracing);
}

IDatagramTransport::~IDatagramTransport()
{
}

bool IDatagramTransport::IsPerMessageTraceDisabled(Actor::Enum actor)
{
    return (Actor::Empty <= actor) && (actor < Actor::EndValidEnum) && perMessageTraceDisabled[actor];
}

ISendTarget::SPtr IDatagramTransport::ResolveTarget(
    std::wstring const & address,
    std::wstring const & targetId,
    std::uint64_t instance)
{
    return Resolve(address, targetId, L"", instance);
}

ISendTarget::SPtr IDatagramTransport::ResolveTarget(
    std::wstring const & address,
    std::wstring const & targetId,
    std::wstring const & sspiTarget,
    std::uint64_t instance)
{
    return Resolve(address, targetId, sspiTarget, instance);
}

ISendTarget::SPtr IDatagramTransport::ResolveTarget(NamedAddress const & namedAddress)
{
    return Resolve(namedAddress.Address, namedAddress.Name, L"", 0);
}

std::wstring IDatagramTransport::TargetAddressToTransportAddress(std::wstring const & targetAddress)
{
    // Need to parse "targetAddress" since there may be things following transport address, e.g. replication passing something like this:
    // "host.bricks.com:49904/4216d69d-e661-4f48-9f4c-89d7172a57ab-129722966844577360". The guid suffix is for replication demuxing.
    // As long as we want to share ISendTarget for the same TCP transport address, we should get rid of such suffixes.
    auto spliterPosition = targetAddress.find_first_of(L'/');
    if (spliterPosition == std::wstring::npos)
    {
        return targetAddress;
    }

    return targetAddress.substr(0, spliterPosition);
}

void IDatagramTransport::Test_Reset()
{
    Common::Assert::CodingError("Not implemented");
}

namespace
{
    auto healthCallbackLock = make_global<RwLock>();
    auto healthCallback = make_global<IDatagramTransport::HealthReportingCallback>();
    StringLiteral const TraceHealth("Health");
}

void IDatagramTransport::SetHealthReportingCallback(HealthReportingCallback && callback)
{
    AcquireWriteLock grab(*healthCallbackLock);

    if (*healthCallback)
    {
        textTrace.WriteInfo(TraceHealth, "healthCallback already set");
        return;
    }

    *healthCallback = std::move(callback);
}

void IDatagramTransport::RerportHealth(SystemHealthReportCode::Enum reportCode, std::wstring const & dynamicProperty, std::wstring const & description, TimeSpan ttl)
{
    HealthReportingCallback callback;
    {
        AcquireReadLock grab(*healthCallbackLock);
        callback = *healthCallback;
    }

    if (!callback)
    {
        textTrace.WriteNoise(
            TraceHealth,
            "ingnore health report as healthCallback is empty, reportCode = {0}, dynamicProperty = '{1}', description = {2}, ttl = {3}",
            reportCode, dynamicProperty, description, ttl);
        return;
    }

    callback(reportCode, dynamicProperty, description, ttl);
}
