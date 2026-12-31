// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTime.h"
#include "ServiceModel/federation/NodeId.h"
#include "TestHookContext.h"
#include "Common/ErrorCode.h"
#include "Common/RwLock.h"
#include "Common/Global.h"
#include "Common/TextTraceComponent.h"
#include "FaultInjector.h"

import std;
import opensf.common.tracing;

using namespace Common;

namespace TestHooks
{
    StringLiteral const TraceComponent("FaultInjector");

    GlobalWString FaultInjector::ReplicatedStoreOpenTag = make_global<std::wstring>(L"REStore.Open");
    GlobalWString FaultInjector::ReplicatedStoreApplyTag = make_global<std::wstring>(L"REStore.Apply");
    GlobalWString FaultInjector::FabricTest_BeginUpdateEpochTag = make_global<std::wstring>(L"provider.beginupdateepoch");
    GlobalWString FaultInjector::FabricTest_EndUpdateEpochTag = make_global<std::wstring>(L"provider.endupdateepoch");
    GlobalWString FaultInjector::FabricTest_GetCopyStateTag = make_global<std::wstring>(L"provider.getcopystate");

    class FaultInjector::ErrorEntry
    {
    public:
        ErrorEntry(
            ErrorCodeValue::Enum error, 
            bool isTransient, 
            TimeSpan const expiration,
            std::wstring const & nodeId,
            std::wstring const & service)
            : error_(error)
            , isTransient_(isTransient)
            , expiration_(DateTime::Now() + expiration)
            , nodeId_(nodeId)
            , service_(service)
        {
        }

        __declspec(property(get=get_Error)) ErrorCodeValue::Enum Error;
        __declspec(property(get=get_IsTransient)) bool IsTransient;
        __declspec(property(get=get_IsExpired)) bool IsExpired;

        ErrorCodeValue::Enum get_Error() const { return error_; }
        bool get_IsTransient() const { return isTransient_; }
        bool get_IsExpired() const { return (DateTime::Now() > expiration_); }

        bool Match(std::wstring const & nodeId, std::wstring const & service)
        {
            if (!nodeId_.empty() && 
                !nodeId.empty() && 
                nodeId_ != nodeId)
            {
                return false;
            }

            if (!service_.empty() && 
                !service.empty() &&
                service_ != service)
            {
                return false;
            }

            return true;
        }

        void WriteTo(/* [in] */ TextWriter & w, FormatOptions const &) const
        {
            w.Write("[error={0} transient={1} exp={2} node='{3}' service='{4}']",
                error_,
                isTransient_,
                expiration_,
                nodeId_,
                service_);
        }

    private:
        ErrorCodeValue::Enum error_;
        bool isTransient_;
        DateTime expiration_;

        std::wstring nodeId_;
        std::wstring service_;
    };

    FaultInjector::FaultInjector()
        : errors_()
        , errorsLock_()
    {
    }

    FaultInjector & FaultInjector::GetGlobalFaultInjector()
    {
        static auto singleton = make_global<FaultInjector>();
        return *singleton;
    }

    void FaultInjector::InjectPermanentError(
        std::wstring const & key,
        ErrorCodeValue::Enum error)
    {
        InjectError(key, error, false, TimeSpan::Zero, L"", L"");
    }

    void FaultInjector::InjectPermanentError(
        std::wstring const & key,
        ErrorCodeValue::Enum error,
        std::wstring const & service)
    {
        InjectError(key, error, false, TimeSpan::Zero, L"", service);
    }

    void FaultInjector::InjectPermanentError(
        std::wstring const & key,
        ErrorCodeValue::Enum error,
        std::wstring const & nodeId,
        std::wstring const & service)
    {
        InjectError(key, error, false, TimeSpan::Zero, nodeId, service);
    }

    void FaultInjector::InjectTransientError(
        std::wstring const & key,
        ErrorCodeValue::Enum error,
        TimeSpan const expiration)
    {
        InjectError(key, error, true, expiration, L"", L"");
    }

    void FaultInjector::InjectError(
        std::wstring const & key,
        ErrorCodeValue::Enum error,
        bool isTransient,
        TimeSpan const expiration,
        std::wstring const & nodeId,
        std::wstring const & serviceName)
    {
        AcquireWriteLock lock(errorsLock_);

        auto entry = std::make_shared<ErrorEntry>(error, isTransient, expiration, nodeId, serviceName);

        WriteWarning(
            TraceComponent,
            "Injecting fault: tag='{0}' fault='{1}'",
            key,
            *entry);

        errors_.erase(key);
        errors_.insert(std::make_pair(key, std::move(entry)));
    }

    void FaultInjector::RemoveError(
        std::wstring const & key)
    {
        AcquireWriteLock lock(errorsLock_);

        InnerRemoveError(key);
    }

    void FaultInjector::InnerRemoveError(
        std::wstring const & key)
    {
        errors_.erase(key);

        WriteInfo(
            TraceComponent,
            "Removed fault: tag='{0}'",
            key);
    }

    bool FaultInjector::TryReadError(
        std::wstring const & key,
        /* [out] */ ErrorCodeValue::Enum & error)
    {
        return this->TryReadError(key, L"", L"", error);
    }

    bool FaultInjector::TryReadError(
        std::wstring const & key,
        TestHookContext const & testHookContext,
        /* [out] */ ErrorCodeValue::Enum & error)
    {
        return this->TryReadError(
            key, 
            testHookContext.NodeId.ToString(),
            testHookContext.ServiceName,
            error);
    }

    bool FaultInjector::TryReadError(
        std::wstring const & key,
        std::wstring const & nodeId,
        std::wstring const & service,
        /* [out] */ ErrorCodeValue::Enum & error)
    {
        bool shouldRemove = false;
        {
            AcquireReadLock lock(errorsLock_);

            auto findIt = errors_.find(key);
            if (findIt == errors_.end())
            {
                WriteNoise(
                    TraceComponent,
                    "No faults found: tag='{0}'",
                    key);
                
                return false;
            }

            auto const & entry = findIt->second;

            if (!entry->Match(nodeId, service))
            {
                WriteNoise(
                    TraceComponent,
                    "No faults found: tag='{0}' nodeId='{1}' service='{2}' entry='{3}'",
                    key,
                    nodeId,
                    service,
                    *entry);
                
                return false;
            }

            error = entry->Error;

            WriteWarning(
                TraceComponent,
                "Read fault: tag='{0}' entry='{1}'",
                key,
                *entry);

            if (entry->IsTransient && entry->IsExpired)
            {
                shouldRemove = true;
            }
        }

        if (shouldRemove)
        {
            AcquireWriteLock lock(errorsLock_);

            auto findIt = errors_.find(key);

            if (findIt != errors_.end())
            {
                InnerRemoveError(key);
            }
        }

        return true;
    }
}
