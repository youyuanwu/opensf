// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

// TestLeaseAgent.cpp : Defines the entry point for the console application.
//

#include "Common/AssertWF.h"
#include "Common/WaitHandle.h"
#include "Common/RwLock.h"
#include "Common/Stopwatch.h"
#include "Common/Threadpool.h"
#include "Transport/TransportFwd.h"
#include "LeaseAgent/DummyLeaseDriver.h"

import std;
import opensf.common.tracing;
import opensf.os.error;
import opensf.win32.errors;

using namespace Common;

static TextTraceWriter const WriteLeaseInfo(TraceTaskCodes::Lease, LogLevel::Info);

struct AppContext
{
public:
    AppContext()
        : count_(0), closed_(false)
    {
    }

    std::wstring Name;
    std::wstring Socket;
    Dummy_LEASING_APPLICATION_EXPIRED_CALLBACK AppFailureCallback;
    Dummy_LEASING_APPLICATION_LEASE_ESTABLISHED_CALLBACK AppEstablishCallback;
    Dummy_REMOTE_LEASING_APPLICATION_EXPIRED_CALLBACK RemoteAppFailureCallback;
    PVOID Context;

    bool StartCallback()
    {
        if (closed_)
        {
            return false;
        }

        ++count_;

        return true;
    }

    void EndCallback()
    {
        --count_;
        ASSERT_IF(count_ < 0, "app context count less than 0");

        if (closed_ && count_ == 0)
        {
            closeEvent_.Set();
        }
    }

    bool Close()
    {
        ASSERT_IF(closed_, "app context already closed");
        closed_ = true;

        return (count_ == 0);
    }

    void WaitCallbacks()
    {
        closeEvent_.WaitOne();
    }

private:
    int count_;
    bool closed_;
    ManualResetEvent closeEvent_;
};

typedef std::shared_ptr<AppContext> AppContextSPtr;

struct LeaseContext
{
    AppContextSPtr Subject;
    AppContextSPtr Monitor;
};

typedef std::shared_ptr<LeaseContext> LeaseContextSPtr;

static AppContextSPtr NullApp(nullptr);
static std::vector<AppContextSPtr> apps;
static std::vector<LeaseContextSPtr> leases;
static RwLock leaseLock;

static std::vector<AppContextSPtr>::iterator FindApp(std::wstring const & name)
{
    return std::find_if(apps.begin(), apps.end(), [name](AppContextSPtr const & x) -> bool
    {
        return (x->Name == name); 
    });
}

static AppContextSPtr const & GetApp(std::wstring const & name)
{
    auto it = FindApp(name);
    if (it == apps.end())
    {
        return NullApp;
    }

    return *it;
}

static AppContextSPtr const & GetApp(HANDLE appHandle)
{
    AppContext* app = (AppContext*) appHandle;
    AppContextSPtr const & result = GetApp(app->Name);
    if (result.get() != app)
    {
        return NullApp;
    }
    return result;
}

HANDLE __cdecl Dummy_RegisterLeasingApplication(
    /* [in] */ LPCWSTR SocketAddress,
    /* [in] */ LPCWSTR LeasingApplicationIdentifier,
    /* [in] */ PLEASE_CONFIG_DURATIONS,
    /* [in] */ LONG, // LeaseSuspendDurationMilliseconds
    /* [in] */ LONG, // ArbitrationDurationMilliseconds
    /* [in] */ LONG, // NumOfLeaseRetry
    /* [in] */ Dummy_LEASING_APPLICATION_EXPIRED_CALLBACK LeasingApplicationExpired,
    /* [in] */ Dummy_REMOTE_LEASING_APPLICATION_EXPIRED_CALLBACK RemoteLeasingApplicationExpired,
    /* [in] */ Dummy_LEASING_APPLICATION_ARBITRATE_CALLBACK ,
    /* [in][optional] */ Dummy_LEASING_APPLICATION_LEASE_ESTABLISHED_CALLBACK LeasingApplicationLeaseEstablished,
    /* [in][optional] */ PVOID context,
    /* [out][optional] */ PLONGLONG Instance
    )
{
    AcquireExclusiveLock lock(leaseLock);
    std::wstring socket(SocketAddress);
    std::wstring name(LeasingApplicationIdentifier);

    if (GetApp(name))
    {
        return NULL;
    }

    AppContextSPtr app = std::make_shared<AppContext>();
    app->Name = std::move(name);
    app->Socket = std::move(socket);
    app->AppEstablishCallback = LeasingApplicationLeaseEstablished;
    app->AppFailureCallback = LeasingApplicationExpired;
    app->RemoteAppFailureCallback = RemoteLeasingApplicationExpired;
    app->Context = context;

    *Instance = 1;

    AppContext* result = app.get();

    apps.push_back(std::move(app));

    WriteLeaseInfo("Register", "App {0} registered {1}", result->Name, result);

    return result;
}

BOOL __cdecl Dummy_UnregisterLeasingApplication(/* [in] */ HANDLE LeasingApplication)
{
    std::vector<LeaseContextSPtr> notificationList;
    AppContextSPtr app;
    bool closed;

    {
        AcquireExclusiveLock lock(leaseLock);
        app = GetApp(LeasingApplication);
        if (!app)
        {
            return false;
        }

        auto end = std::remove_if(apps.begin(), apps.end(), [app](AppContextSPtr const & x) { return (x == app); });
        apps.erase(end, apps.end());

        closed = app->Close();

        for (auto vit = leases.begin(); vit != leases.end(); vit++)
        {
            LeaseContextSPtr const & lease = *vit;
            if (lease->Subject == app)
            {
                notificationList.push_back(lease);
            }
        }

        for (LeaseContextSPtr const & lease : notificationList)
        {
            leases.erase(std::find(leases.begin(), leases.end(), lease));

            AppContextSPtr monitor = lease->Monitor;

            WriteLeaseInfo("Report", "Report {0} down to {1}", app->Name, monitor->Name);

            if (monitor->StartCallback())
            {
                std::wstring name = app->Name;
                Threadpool::Post([name, monitor]()
                { 
                    monitor->RemoteAppFailureCallback(name.c_str(), monitor->Context);

                    AcquireExclusiveLock lock(leaseLock);
                    monitor->EndCallback();
                });
            }
        }
    }

    if (!closed)
    {
        app->WaitCallbacks();
    }

    WriteLeaseInfo("Unregister", "App {0} unregistered {1}", app->Name, (AppContext*) LeasingApplication);

    return true;
}

HANDLE __cdecl Dummy_EstablishLease(
    /* [in] */ HANDLE LeasingApplication,
    /* [in] */ LPCWSTR RemoteApplicationIdentifier,
    /* [in] */ LPCWSTR,
    /* [in] */ LONGLONG)
{
    AcquireExclusiveLock lock(leaseLock);

    AppContextSPtr const & subject = GetApp(LeasingApplication);
    ASSERT_IF(!subject, "subject {0} does not exist", (AppContext*) LeasingApplication);

    AppContextSPtr const & monitor = GetApp(std::wstring(RemoteApplicationIdentifier));
    if (!monitor)
    {
        opensf::os::set_last_error(opensf::win32::Retry);
        return NULL;
    }

    for (auto it = leases.begin(); it != leases.end(); it++)
    {
        LeaseContextSPtr lease = *it;
        ASSERT_IF(lease->Subject == subject && lease->Monitor == monitor,
            "Lease already established {0}-{1}",
            subject->Name, monitor->Name);
    }

    LeaseContextSPtr lease = std::make_shared<LeaseContext>();
    lease->Subject = subject;
    lease->Monitor = monitor;

    leases.push_back(lease);

    WriteLeaseInfo("Establish", "Lease established {0}-{1}", subject->Name, RemoteApplicationIdentifier);
    if (lease->Subject->StartCallback())
    {
        Threadpool::Post([lease, RemoteApplicationIdentifier]()
        {
            lease->Subject->AppEstablishCallback(lease.get(), RemoteApplicationIdentifier, lease->Subject->Context);

            AcquireExclusiveLock lock(leaseLock);
            lease->Subject->EndCallback();
        });
    }

    return lease.get();
}

BOOL __cdecl Dummy_TerminateLease(/* [in] */ HANDLE lease)
{
    AcquireExclusiveLock lock(leaseLock);

    LeaseContext* leaseContext = (LeaseContext*) lease;

    for (auto it = leases.begin(); it != leases.end(); it++)
    {
        LeaseContextSPtr const & existing = *it;
        if (existing->Subject == leaseContext->Subject && existing->Monitor == leaseContext->Monitor)
        {
            WriteLeaseInfo("Terminate", "Lease terminated {0}-{1}", leaseContext->Subject->Name, leaseContext->Monitor->Name);
            leases.erase(it);
            return true;
        }
    }

    return false;
}

BOOL __cdecl Dummy_GetLeasingApplicationExpirationTime(/* [in] */ HANDLE ,/* [out] */ PLONG RemainingTimeToLiveMilliseconds, /* [out] */ PLONGLONG KernelCurrentTime)
{
    *RemainingTimeToLiveMilliseconds = 60'000;
    *KernelCurrentTime = Stopwatch::GetTimestamp();
    return true;
}

BOOL __cdecl Dummy_SetGlobalLeaseExpirationTime(/* [in] */ HANDLE ,/* [in] */ LONGLONG)
{
    return true;
}

BOOL __cdecl Dummy_GetRemoteLeaseExpirationTime(
/* [in] */ HANDLE,
/* [in] */ LPCWSTR,
/* [out] */ PLONG MonitorExpireTTL,
/* [out] */ PLONG SubjectExpireTTL)
{
    *MonitorExpireTTL = 1000;
    *SubjectExpireTTL = 1000;
    return true;
}

BOOL __cdecl Dummy_CompleteArbitrationSuccessProcessing(/* [in] */ HANDLE, LONGLONG, /* [in] */ LPCWSTR, LONGLONG, LONG, LONG)
{
    //TODO: Delete the registed application. Might never be done.
    return true;
}

BOOL __cdecl Dummy_FaultLeaseAgent(/* [in] */ LPCWSTR SocketAddress)
{
    std::wstring socket(SocketAddress);
    std::map<LeaseContextSPtr, std::wstring> monitorNotificationList;
    std::map<LeaseContextSPtr, std::wstring> subjectNotificationList;
    std::vector<AppContextSPtr> appNotificationList;

    bool foundLeaseAgent = false;
    for (auto it1 = apps.begin(); it1 != apps.end(); it1++)
    {
        AppContextSPtr const & appContext = *it1;
        if(appContext->Socket == socket)
        {
            appContext->Name;
            for (auto it2 = leases.begin(); it2 != leases.end(); it2++)
            {
                if(*it2)
                {
                    LeaseContextSPtr const & leaseContext = *it2;
                    if(leaseContext->Monitor == appContext)
                    {
                        foundLeaseAgent = true;
                        monitorNotificationList[leaseContext] = appContext->Name;
                    }
                    else if(leaseContext->Subject == appContext)
                    {
                        foundLeaseAgent = true;
                        subjectNotificationList[leaseContext] = appContext->Name;
                    }
                }
            }

            appNotificationList.push_back(appContext);
        }
    }

    AcquireExclusiveLock lock(leaseLock);
    for (auto it2 = monitorNotificationList.begin(); it2 != monitorNotificationList.end(); it2++)
    {
        LeaseContextSPtr const & leaseContext = (*it2).first;
        std::wstring RemoteApplicationIdentifier = (*it2).second;
        if (leaseContext->Subject != nullptr && leaseContext->Subject->StartCallback())
        {
            Threadpool::Post([leaseContext, RemoteApplicationIdentifier]()
            {
                WriteLeaseInfo("Report", "App failure notification {0} to {1}.", RemoteApplicationIdentifier, leaseContext->Subject->Name);
                leaseContext->Subject->RemoteAppFailureCallback(RemoteApplicationIdentifier.c_str(), leaseContext->Subject->Context);

                AcquireExclusiveLock lock(leaseLock);
                leaseContext->Subject->EndCallback();
            });
        }
    }

    for (auto it2 = subjectNotificationList.begin(); it2 != subjectNotificationList.end(); it2++)
    {
        LeaseContextSPtr const & leaseContext = (*it2).first;
        std::wstring RemoteApplicationIdentifier = (*it2).second;
        if (leaseContext->Monitor != nullptr && leaseContext->Monitor->StartCallback())
        {
            Threadpool::Post([leaseContext, RemoteApplicationIdentifier]()
            {
                WriteLeaseInfo("Report", "App failure notification {0} to {1}.", RemoteApplicationIdentifier, leaseContext->Subject->Name);
                leaseContext->Monitor->RemoteAppFailureCallback(RemoteApplicationIdentifier.c_str(), leaseContext->Monitor->Context);

                AcquireExclusiveLock lock(leaseLock);
                leaseContext->Monitor->EndCallback();
            });
        }
    }

    for (auto it2 = appNotificationList.begin(); it2 != appNotificationList.end(); it2++)
    {
        AppContextSPtr const & appContext = *it2;
        if (appContext != nullptr && appContext->StartCallback())
        {
            Threadpool::Post([appContext]()
            {
                appContext->AppFailureCallback(appContext->Context);
                AcquireExclusiveLock lock(leaseLock);
                appContext->EndCallback();
            });
        }
    }

    return foundLeaseAgent;
}

std::wstring Dummy_DumpLeases()
{
    AcquireReadLock lock(leaseLock);

    std::wstring result;
    StringWriter writer(result);
    for (auto it = leases.begin(); it != leases.end(); it++)
    {
        LeaseContextSPtr lease = *it;
        writer.WriteLine("{0}-{1}", lease->Subject->Name, lease->Monitor->Name);
    }

    return result;
}
