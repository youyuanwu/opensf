// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Stopwatch.h"
#include "LeaseTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;

TimerQueue & GetLeaseTimerQueue()
{
    // Serialize lease callbacks independently of the shared Common workers.
    static auto singleton = make_global<TimerQueue>(false);
    return *singleton;
}

BOOLEAN
IsRemoteLeaseAgentFailed(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Checks to see if the remote lease agent has already failed.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent to check.

Return Value:

    TRUE if the remote lease agent has failed.

--*/

{
    return (FAILED == RemoteLeaseAgentContext->State);
}

BOOLEAN
IsRemoteLeaseAgentSuspended(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Checks to see if the remote lease agent cannot yet be used.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent to check.

Return Value:

    TRUE if the remote lease agent has failed.

--*/

{
    return (SUSPENDED == RemoteLeaseAgentContext->State);
}


BOOLEAN
IsRemoteLeaseAgentOrphaned(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Checks to see if the remote lease agent was orphaned at some point in time in the past.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent to check.

Return Value:

    TRUE if the remote lease agent has failed.

--*/

{
    LARGE_INTEGER Now;
    GetCurrentTime(&Now);

    BOOLEAN result = (
        OPEN == RemoteLeaseAgentContext->State &&
        LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState &&
        LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState &&
        false == RemoteLeaseAgentContext->InPing &&
        IS_LARGE_INTEGER_GREATER_THAN_OR_EQUAL_LARGE_INTEGER(Now, RemoteLeaseAgentContext->TimeToBeFailed)
        );
    
    EventWriteRemoteLeaseAgentOrphan(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseAgentState(RemoteLeaseAgentContext->State),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        RemoteLeaseAgentContext->IsActive,
        RemoteLeaseAgentContext->InPing,
        RemoteLeaseAgentContext->TimeToBeFailed.QuadPart,
        Now.QuadPart,
        result
        );
    
    return result;
}

BOOLEAN
IsRemoteLeaseAgentOpen(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )
/*++

Routine Description:
    Checks to see if the remote lease agent is in OPEN state and either subject or monitor is ACTIVE.

--*/
{
    return (
        OPEN == RemoteLeaseAgentContext->State && (
        LEASE_STATE_ACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState ||
        LEASE_STATE_ACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        );
}

BOOLEAN
IsRemoteLeaseAgentOpenTwoWay(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )
/*++

Routine Description:
    Checks to see if the remote lease agent is in OPEN state and subject and monitor are ACTIVE.

--*/
{
    return (
        OPEN == RemoteLeaseAgentContext->State &&
        LEASE_STATE_ACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState &&
        LEASE_STATE_ACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState
        );
}

BOOLEAN
IsRemoteLeaseAgentInPing(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Checks to see if the remote lease agent started the ping process.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent to check.

Return Value:

    TRUE if the remote lease agent has failed.

--*/

{
    return (
        OPEN == RemoteLeaseAgentContext->State &&
        LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState &&
        LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState &&
        true == RemoteLeaseAgentContext->InPing
        );
}

BOOLEAN
IsLeaseAgentFailed(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext
    )

/*++

Routine Description:

    Checks to see if the lease has already expired.

Parameters Description:

    LeaseAgentContext - remote lease agent to check.

Return Value:

    TRUE if the lease agent has failed.

--*/

{
    return (FAILED == LeaseAgentContext->State);
}

BOOLEAN
CanLeaseAgentBeFailed(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext
    )

/*++

Routine Description:

    Checks if the lease agent can be failed at this point.

Parameters Description:

    LeaseAgentContext - lease agent to be failed.

Return Value:

    n/a

--*/

{
    PLEASING_APPLICATION_CONTEXT LeasingApplicationContext = NULL;

    //
    // Check registered leasing applications on this lease agent.
    //
    if (!LeaseAgentContext->LeasingApplicationContextHashTable.empty()) {

        //
        // Get the first application that is still registered.
        //
        LeasingApplicationContext = *LeaseAgentContext->LeasingApplicationContextHashTable.begin();
        LAssert(NULL != LeasingApplicationContext);

        //
        // We still have leasing applications that have not yet unregistered.
        //

        EventWriteCannotFailLALeaseAppRegistered(
            NULL,
            TransportIdentifier(LeaseAgentContext->Transport),
            LeaseAgentContext->Instance.QuadPart,
            LeasingApplicationContext->LeasingApplicationIdentifier
            );

        return false;
    }

    //
    // Check subject failed pending list for each remote lease agent.
    //
    for(PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext: LeaseAgentContext->RemoteLeaseAgentContextHashTable){

        if (!IsRemoteLeaseAgentFailed(RemoteLeaseAgentContext)) {

            //
            // We found at least one remote lease agent that has not yet failed.
            //
            EventWriteCannotFailLARemoteLAInState(
                NULL,
                TransportIdentifier(LeaseAgentContext->Transport),
                LeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                GetLeaseAgentState(RemoteLeaseAgentContext->State)
                ); 
            return false;
        }
    }
         EventWriteCanFailLA(
             NULL,
             TransportIdentifier(LeaseAgentContext->Transport),
             LeaseAgentContext->Instance.QuadPart
             );
    return true;
}

BOOLEAN
IsLeaseAgentReadyForDeallocation(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext
    )

/*++

Routine Description:

    Checks if the lease agent can be deallocated.

Parameters Description:

    LeaseAgentContext - lease agent to be deallocated.

Return Value:

    n/a

--*/

{
    LAssert(IsLeaseAgentFailed(LeaseAgentContext));

    //
    // Check if listening socket was closed already.
    // This implies all dependent connections are closed as well.
    //
    if (!IsTransportClosed(LeaseAgentContext)) {

//        EventWriteCanNotDelLASocNotClosed(
//            NULL,
//            TransportIdentifier(LeaseAgentContext->Transport),
//            LeaseAgentContext->Instance.QuadPart
//            );
        return false;
    }

    //
    // Check subject failed pending list for each remote lease agent.
    //
    for(PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext: LeaseAgentContext->RemoteLeaseAgentContextHashTable){

        if (!IsRemoteLeaseAgentReadyForDeallocation(RemoteLeaseAgentContext, false)) {

            //
            // We found at least one remote lease agent that has not yet failed or cannot be deallocated yet.
            //
            
            EventWriteCanNotDelLARemoteLAState(
                NULL,
                TransportIdentifier(LeaseAgentContext->Transport),
                LeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                GetLeaseAgentState(RemoteLeaseAgentContext->State)
                ); 

            return false;
        }
    }
    //
    // Check if any application is being unregistered
    //
    for(PLEASING_APPLICATION_CONTEXT LeasingApplicationContext: LeaseAgentContext->LeasingApplicationContextHashTable)
    {
        //
        // Retrieve leasing application.
        //
        if (true == LeasingApplicationContext->IsBeingUnregistered)
        {
            EventWriteCanNotDelLALeasingAppIsBeingUnregistered(
                NULL,
                LeasingApplicationContext->LeasingApplicationIdentifier,
                LeasingApplicationContext->IsBeingUnregistered
                );

            return false;
        }
    }

//    EventWriteCanDelLA(
//        NULL,
//        TransportIdentifier(LeaseAgentContext->Transport),
//        LeaseAgentContext->Instance.QuadPart
//        );

    return true;
}

VOID
SetRemoteLeaseAgentFailed(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Marks this remote lease agent as failed.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent to be failed.

Return Value:

    n/a

--*/

{
    //
    // Uninitialize the remote lease agent context.
    //
    RemoteLeaseAgentUninitialize(RemoteLeaseAgentContext);
}

VOID
SetRemoteLeaseAgentState(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ LEASE_AGENT_STATE State
    )

/*++

Routine Description:

    Marks this remote lease agent as failed.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent.

    State - new state of the remote lease agent.

Return Value:

    n/a

--*/

{
    EventWriteRemoteLAStateTransition(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        GetLeaseAgentState(RemoteLeaseAgentContext->State),
        GetLeaseAgentState(State)
        );
    RemoteLeaseAgentContext->State = State;
}

VOID
SetLeaseAgentFailed(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext
    )

/*++

Routine Description:

    Marks this lease agent and all its remote lease agents as failed.

Parameters Description:

    LeaseAgentContext - lease agent to be failed.

Return Value:

    n/a

--*/

{
    //
    // Quiesce the lease agent.
    //
    LeaseAgentUninitialize(LeaseAgentContext);
}

VOID
OnLeaseFailure(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext
    )
    
/*++

Routine Description:

    Subject expiration routine.

Parameters Description:

    LeaseAgentContext - lease agent that expired.

Return Value:

    n/a

--*/

{
    PLEASING_APPLICATION_CONTEXT LeasingApplicationContext = NULL;
    PVOID IterLeasingApplication = NULL;
    std::int32_t LeasingApplicationTTL = 0;
    std::int32_t MaxTTL = 0;

    //
    // If the lease agent is already failed then do nothing.
    //
    if (!IsLeaseAgentFailed(LeaseAgentContext) && !LeaseAgentContext->IsInDelayTimer)
    {
        //
        // Fail all applications.
        //
        for(PLEASING_APPLICATION_CONTEXT LeasingApplicationContext : LeaseAgentContext->LeasingApplicationContextHashTable)
        {
            //
            // Retrieve leasing application.
            //
            GetLeasingApplicationTTL(
                LeasingApplicationContext,
                0,
                &LeasingApplicationTTL
                );

            if(MaxTTL < LeasingApplicationTTL)
            {
                MaxTTL = LeasingApplicationTTL;
            }
        }

        if (LeasingApplicationTTL > LeaseAgentContext->LeaseSuspendDuration)
        {
            // Use suspend duration as a TTL upper bound
            EventWriteLeaseDriverTextTraceError(
                NULL,
                L"Delay failed lease agent get invalid TTL ",
                LeasingApplicationTTL);

            LeasingApplicationTTL = LeaseAgentContext->LeaseSuspendDuration;
        }

        ArmDelayedLeaseFailureTimer(
            LeaseAgentContext,
            MaxTTL
            );
        
    }
    else
    {
        if (LeaseAgentContext->IsInDelayTimer)
        {
            EventWriteDelayTimer(
                NULL,
                L" was enqueued ",
                TransportIdentifier(LeaseAgentContext->Transport),
                LeaseAgentContext->Instance.QuadPart
                );
        }
        else
        {
            EventWriteLeaseAgentInState(
                NULL,
                TransportIdentifier(LeaseAgentContext->Transport),
                LeaseAgentContext->Instance.QuadPart,
                GetLeaseAgentState(FAILED)
                );
        }
    }
}

VOID
OnSubjectExpired(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )
    
/*++

Routine Description:

    Subject expiration routine.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent (subject) that expired.

Return Value:

    n/a

--*/

{
    EventWriteLeaseRelationInState1(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        );
    //
    // The lease relationship has failed.
    //

    RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_FAILED;
    RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_INACTIVE;

    //
    // Signal lease failure.
    //
    OnLeaseFailure(RemoteLeaseAgentContext->LeaseAgentContext);
}

VOID
InformLeasingAplicationsRemoteLeaseAgentFailed(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ BOOLEAN SubjectLeasingApplications
    )

/*++

Routine Description:

    Raise remote leasing application event to all local leasing applications that have
    established lease through this remote lease agent..

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent that failed.

    SubjectLeasingApplications - indicates subject/monitor leasing applications to be informed.

Return Value:

    n/a

--*/

{
    PLEASING_APPLICATION_CONTEXT LeasingApplicationContext = NULL;
    LEASE_RELATIONSHIP_IDENTIFIER_SET & HashTable = SubjectLeasingApplications ?
        RemoteLeaseAgentContext->SubjectHashTable :
        RemoteLeaseAgentContext->MonitorHashTable;
        
    //
    // Inform all local subjects/monitors that the remote monitors/subjects have failed.
    //
    for(PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier: HashTable) {

        if (!SubjectLeasingApplications) {

            SwitchLeaseRelationshipLeasingApplicationIdentifiers(LeaseRelationshipIdentifier);
        }
        
        //
        // Retrieve leasing application.
        //
        LEASING_APPLICATION_CONTEXT_SET::iterator it = RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable.find(LeaseRelationshipIdentifier->LeasingApplicationContext);

        if (!SubjectLeasingApplications) {

            SwitchLeaseRelationshipLeasingApplicationIdentifiers(LeaseRelationshipIdentifier);
        }


        if (it != RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable.end())
        {
            LeasingApplicationContext = *it;
        
            //
            // Fire remote leasing application expired notification. 
            //
            TryDelayedRequestCompletion(
                LeasingApplicationContext,
                REMOTE_LEASING_APPLICATION_EXPIRED,
                NULL,
                LeasingApplicationContext->Instance,
                SubjectLeasingApplications ? 
                    LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier:
                    LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
                -1,
                -1,
                NULL,
                0,
                0,
                STATUS_SUCCESS,
                true,
                0,
                NULL,
                NULL,
                0,
                0,
                0,
                0
                );
        }
    }
}

VOID
MarkLeaseRelationshipSent(
    /* [in] */ PVOID State,
    /* [in] */ BOOLEAN sending)
{
    PREMOTE_LEASE_AGENT_CONTEXT Context = (PREMOTE_LEASE_AGENT_CONTEXT)State;

    if (false == Context->LeaseRelationshipContext->LeaseMessageSent && true == sending)
    {
        Context->LeaseRelationshipContext->LeaseMessageSent = true;
    }

    Release(Context);
}

VOID
OnMonitorExpired(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )
    
/*++

Routine Description:

    Monitor expiration procedure.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent (subject) that expired.

Return Value:

    n/a

--*/

{
    if (!IsRemoteLeaseAgentFailed(RemoteLeaseAgentContext)) {

        EventWriteLeaseRelationInState2(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
            );
        //
        // The lease relationship has failed.
        //
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_INACTIVE;
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_FAILED;

        //
        // Signal lease failure.
        //
        SetRemoteLeaseAgentFailed(RemoteLeaseAgentContext);

        //
        // Inform applications that the remote lease agent has failed.
        //
        InformLeasingAplicationsRemoteLeaseAgentFailed(
            RemoteLeaseAgentContext,
            false
            );
        InformLeasingAplicationsRemoteLeaseAgentFailed(
            RemoteLeaseAgentContext,
            true
            );
    }
}

VOID
CreateArbitrationRequest(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Creates an arbitration request.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent.

Return Value:

    n/a

--*/

{
    LARGE_INTEGER ArbitrationTimeout;
    LARGE_INTEGER SuspendTimeout;
    std::int32_t RemainingMonTTLMilliseconds = 0;
    std::int32_t RemainingSubTTLMilliseconds = 0;
    LARGE_INTEGER Now;
    std::int32_t remoteArbitrationDurationUpperBound = 0;

    PVOID IterLeasingApplication = NULL;
    PLEASING_APPLICATION_CONTEXT LeasingApplicationContext = NULL;
    PLEASE_RELATIONSHIP_IDENTIFIER RemoteRelationshipIdentifier = NULL;
    LPWSTR RemoteLeasingApplicationIdentifier = NULL;

    //
    // Take the system time.
    //
    GetCurrentTime(&Now);

    ArbitrationTimeout = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectFailTime;

    //
    // Check to see if arbitration result was delayed. The arbitration result callback could be blocked. We double check the time here.
    // In case the arbitration result was delayed, we fail the lease.
    //
    if (IS_LARGE_INTEGER_GREATER_THAN_OR_EQUAL_LARGE_INTEGER(Now, ArbitrationTimeout))
    {
        EventWriteArbitrationSendTimeout(NULL,
           RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
           RemoteLeaseAgentContext->Instance.QuadPart,
           RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
           RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
           GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
           GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
           );
    
        goto Done;
    }

    // Enqueue the Arbitration timeout timer
    ArmTimer(
        RemoteLeaseAgentContext,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimer,
        ArbitrationTimeout,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimerDpc
        );

    SuspendTimeout.QuadPart =
        (RemoteLeaseAgentContext->LeaseRelationshipContext->LeaseSuspendDuration * Common::TimeSpan::TicksPerMillisecond);

    EventWriteLeaseRelationInState3(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        );
    //
    // The remote lease agent is now close to failing.
    // Lease establishment and termination cannot proceed anymore for a while.
    //
    if (OPEN == RemoteLeaseAgentContext->State) {

        //
        // The remote lease agent will temporarily become unavailable.
        //
        SetRemoteLeaseAgentState(RemoteLeaseAgentContext, SUSPENDED);
    }
    
    //
    // Retrieve the first arbitration enabled application.
    //
    for(PLEASING_APPLICATION_CONTEXT LeasingApplicationContextIter: RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable)
    {
        if (LeasingApplicationContextIter->IsArbitrationEnabled) {
            LeasingApplicationContext = LeasingApplicationContextIter;
            break; // found one
        }
    }
    
    if (NULL == LeasingApplicationContext) {

        //
        // There is no application left to arbitrate.
        //
        EventWriteArbAbandonedLeaseRelationInState4(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
            NULL
            );

        goto Done;
    }

    //
    // Set remaining TTL in milliseconds.
    //
    RemainingMonTTLMilliseconds = static_cast<std::int32_t>((RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorExpireTime.QuadPart
        - Now.QuadPart + SuspendTimeout.QuadPart) / Common::TimeSpan::TicksPerMillisecond);

    RemainingSubTTLMilliseconds = static_cast<std::int32_t>((RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime.QuadPart
        - Now.QuadPart + SuspendTimeout.QuadPart) / Common::TimeSpan::TicksPerMillisecond);

    EventWriteLeaseAppChosenLeaseRelationInState(
        NULL,
        LeasingApplicationContext->LeasingApplicationIdentifier,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        RemainingMonTTLMilliseconds,
        RemainingSubTTLMilliseconds
        );

    //
    // Save the application context for arbitration
    //
    RemoteLeaseAgentContext->LeasingApplicationForArbitration = LeasingApplicationContext;

    //
    // Get 1 remote lease application identifier from either subject or monitor table
    //
    for(auto iter = RemoteLeaseAgentContext->MonitorHashTable.begin();
        iter != RemoteLeaseAgentContext->MonitorHashTable.end() && RemoteRelationshipIdentifier == NULL;
        iter++)
    {
        RemoteRelationshipIdentifier = *iter;
    }

    for (auto iter = RemoteLeaseAgentContext->SubjectHashTable.begin();
        iter != RemoteLeaseAgentContext->SubjectHashTable.end() && RemoteRelationshipIdentifier == NULL;
        iter++)
    {
        RemoteRelationshipIdentifier = *iter;
    }

    if (NULL != RemoteRelationshipIdentifier)
    {
        RemoteLeasingApplicationIdentifier = RemoteRelationshipIdentifier->RemoteLeasingApplicationIdentifier;
    }

    if (RemoteLeaseAgentContext->RenewedBefore)
    {
        auto const expiration = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime.QuadPart;
        remoteArbitrationDurationUpperBound = static_cast<std::int32_t>(
            Now.QuadPart / Common::TimeSpan::TicksPerMillisecond -
            (expiration / Common::TimeSpan::TicksPerMillisecond - GetConfigLeaseDuration(RemoteLeaseAgentContext)));
    }
    else
    {
        remoteArbitrationDurationUpperBound = static_cast<std::int32_t>(
            (Now.QuadPart - RemoteLeaseAgentContext->PingSendTime.QuadPart) / Common::TimeSpan::TicksPerMillisecond);
    }

    EventWriteCreateRemoteLeaseAgentArbitration(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        RemoteLeaseAgentContext->RenewedBefore,
        Now.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime.QuadPart,
        RemoteLeaseAgentContext->PingSendTime.QuadPart,
        remoteArbitrationDurationUpperBound
        );

    //
    // Surface the arbitration event.
    //
    LAssert(!IS_LARGE_INTEGER_EQUAL_TO_INTEGER(RemoteLeaseAgentContext->RemoteLeaseAgentInstance, 0));
    TryDelayedRequestCompletion(
        LeasingApplicationContext,
        LEASING_APPLICATION_ARBITRATE,
        NULL,
        LeasingApplicationContext->Instance,
        RemoteLeasingApplicationIdentifier,
        RemainingMonTTLMilliseconds,
        RemainingSubTTLMilliseconds,
        //TODO check this
        (PTRANSPORT_LISTEN_ENDPOINT)&RemoteLeaseAgentContext->RemoteSocketAddress,
        RemoteLeaseAgentContext->LeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->RemoteLeaseAgentInstance.QuadPart,
        STATUS_SUCCESS,
        true,
        0,
        NULL,
        NULL,
        RemoteLeaseAgentContext->RemoteVersion,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        remoteArbitrationDurationUpperBound
        );

    return;

Done:

    //
    // It is possible that there is no leasing application registered on this lease agent anymore.
    // We will treat this case as if the remote lease agent has gone into arbitration but has lost it. 
    // Fail the lease agent and all its remote lease agents.
    //
    RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_FAILED;
    RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_INACTIVE;
    SetRemoteLeaseAgentFailed(RemoteLeaseAgentContext);

    //
    // Signal lease failure.
    //
    OnLeaseFailure(RemoteLeaseAgentContext->LeaseAgentContext);
}


//TODO shuxu
//KDEFERRED_ROUTINE SubjectExpiredTimer;

VOID
SubjectExpiredTimer (
    /* [in] */ PKDPC Dpc,
    /* [in][optional] */ PVOID DeferredContext,
    /* [in][optional] */ PVOID SystemArgument1,
    /* [in][optional] */ PVOID SystemArgument2
    )
    
/*++

Routine Description:

    Lease subject timer.

Parameters Description:

    Dpc - subject timer Dpc routine.

    DeferredContext - remote lease agent context.

    SystemArgument1 - n/a

    SystemArgument2 - n/a

Return Value:

    n/a

--*/

{
    PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext = (PREMOTE_LEASE_AGENT_CONTEXT)DeferredContext;
    ONE_WAY_LEASE_STATE OldSubjectState = LEASE_STATE_INACTIVE;
    ONE_WAY_LEASE_STATE OldMonitorState = LEASE_STATE_INACTIVE;
    LARGE_INTEGER SubjectExpiration;
    LARGE_INTEGER Now;

    static_cast<void>(Dpc);
    static_cast<void>(SystemArgument1);
    static_cast<void>(SystemArgument2);

    if (NULL == RemoteLeaseAgentContext)
    {
        return;
    }

    //
    // Take the system time.
    //
    GetCurrentTime(&Now);

    EventWriteSubjectExpiredOneway(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        Now.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime.QuadPart
        );

    KeAcquireSpinLockAtDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    OldSubjectState = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState;
    OldMonitorState = RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState;

    if (IsRemoteLeaseAgentFailed(RemoteLeaseAgentContext)) {
    
         //
         // Nothing to do.
         //
         goto Done;
    }

    //
    // In ping scenario
    //
    if ( LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState )
    {
        //
        // The ping process did not succeed, fail silently and all timer will be dequeued
        //
        if (RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState == LEASE_STATE_ACTIVE)
        {
            //
            // Monitor lease has been successful
            //

            EventWriteSubExpiredTimerInWrongState(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
                );

            RemoteLeaseAgentContext->InPing = false;

            //
            // Set the subject expire time back to default MaxLongLong.
            // The lease is not established, the GetTTL would report wrong value without this.
            //
            SubjectExpiration.QuadPart = INT64_MAX;

            SetSubjectExpireTime(
                RemoteLeaseAgentContext->LeaseRelationshipContext,
                SubjectExpiration,
                DURATION_MAX_VALUE,
                DURATION_MAX_VALUE
                );
        }
        else
        {
            SetRemoteLeaseAgentFailed(RemoteLeaseAgentContext);
        }

        goto Done;
    }

    //
    // If there's no monitor and we never sent any messages, fail silently
    //
    if ((RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState != LEASE_STATE_ACTIVE) &&
        (RemoteLeaseAgentContext->LeaseRelationshipContext->LeaseMessageSent != true))
    {
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_INACTIVE;

        SetRemoteLeaseAgentFailed(RemoteLeaseAgentContext);
    }
    else
    {
        std::uint16_t localLeaseAgentVersion = GetLeaseAgentVersion(LEASE_PROTOCOL_MAJOR_VERSION, LEASE_PROTOCOL_MINOR_VERSION);
        
        EventWriteRemoteLeaseAgentVersion(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            localLeaseAgentVersion,
            RemoteLeaseAgentContext->RemoteVersion
            );

        if (RemoteLeaseAgentContext->RemoteVersion == 257)
        {
            //
            // Old lease version cannot handle one way arbitration, fail it
            //
            OnSubjectExpired(RemoteLeaseAgentContext);
        }
        else
        {
            //
            // Monitor and subject have now expired.
            //
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_EXPIRED;
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_EXPIRED;

            //
            // Perform arbitration.
            //
            CreateArbitrationRequest(RemoteLeaseAgentContext);
        }
    }

Done:

    EventWriteLeaseRelationTransition1(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(OldSubjectState),
        GetLeaseState(OldMonitorState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        );

    KeReleaseSpinLockFromDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    //
    // Dereference remote lease agent.
    //
    Release(RemoteLeaseAgentContext);
}

//TODO shuxu
//KDEFERRED_ROUTINE MonitorExpiredTimer;

VOID
MonitorExpiredTimer(
    /* [in] */ PKDPC Dpc,
    /* [in][optional] */ PVOID DeferredContext,
    /* [in][optional] */ PVOID SystemArgument1,
    /* [in][optional] */ PVOID SystemArgument2
    )
/*++

Routine Description:

    Lease monitor timer.

Parameters Description:

    Dpc - monitor timer Dpc routine.

    DeferredContext - remote lease agent context.

    SystemArgument1 - n/a

    SystemArgument2 - n/a

Return Value:

    n/a

--*/
{
    PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext = (PREMOTE_LEASE_AGENT_CONTEXT)DeferredContext;
    ONE_WAY_LEASE_STATE OldSubjectState = LEASE_STATE_INACTIVE;
    ONE_WAY_LEASE_STATE OldMonitorState = LEASE_STATE_INACTIVE;

    static_cast<void>(Dpc);
    static_cast<void>(SystemArgument1);
    static_cast<void>(SystemArgument2);

    if (NULL == RemoteLeaseAgentContext)
    {
        return;
    }

    KeAcquireSpinLockAtDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    OldSubjectState = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState;
    OldMonitorState = RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState;

    if (LEASE_STATE_FAILED == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState ||
        LEASE_STATE_ACTIVE != RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState ||
        LEASE_STATE_EXPIRED <= RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState ||
        IsLeaseAgentFailed(RemoteLeaseAgentContext->LeaseAgentContext)) {

        //
        // Nothing to do.
        //
        goto Done;
    }

    if (LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState) {
        
        //
        // One way lease scenario. Monitor has now failed. We'll ignore this and
        // siliently remove it without notify others.
        //
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_INACTIVE;
        RemoteLeaseAgentUninitialize(RemoteLeaseAgentContext);

        goto Done;
    }

    //
    // Monitor and subject have now expired.
    //
    RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_EXPIRED;
    RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_EXPIRED;

    EventWriteMonitorExpired(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        std::int64_t{0},
        std::int64_t{0} // TODO seperate template for this trace
        );

    //
    // Cancel renew timer.
    //
    DequeueTimer(
        RemoteLeaseAgentContext,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimer
        );

    //
    // Cancel prearbitration subject timer.
    //
    DequeueTimer(
        RemoteLeaseAgentContext,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->PreArbitrationSubjectTimer
        );

    //
    // Dequeue the retry timer.
    //
    DequeueTimer(RemoteLeaseAgentContext, &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimer);

    //
    // Go to arbitration.
    //
    CreateArbitrationRequest(RemoteLeaseAgentContext);

Done:

    EventWriteLeaseRelationTransition2(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(OldSubjectState),
        GetLeaseState(OldMonitorState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        );

    KeReleaseSpinLockFromDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    //
    // Dereference remote lease agent.
    //
    Release(RemoteLeaseAgentContext);
}

//TODO shuxu
//KDEFERRED_ROUTINE RenewOrArbitrateTimer;
    
VOID
RenewOrArbitrateTimer(
    /* [in] */ PKDPC Dpc,
    /* [in][optional] */ PVOID DeferredContext,
    /* [in][optional] */ PVOID SystemArgument1,
    /* [in][optional] */ PVOID SystemArgument2
    )
    
/*++

Routine Description:

    Lease relationship renew timer.

Parameters Description:

    Dpc - renew timer Dpc routine.

    DeferredContext - remote lease agent context.

    SystemArgument1 - n/a

    SystemArgument2 - n/a

Return Value:

    n/a

--*/

{
    PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext = (PREMOTE_LEASE_AGENT_CONTEXT)DeferredContext;
    ONE_WAY_LEASE_STATE OldSubjectState = LEASE_STATE_INACTIVE;
    ONE_WAY_LEASE_STATE OldMonitorState = LEASE_STATE_INACTIVE;
    LARGE_INTEGER Now;
    PVOID LeaseMessage = NULL;
    std::uint32_t LeaseMessageSize = 0;

    LARGE_INTEGER NewExpiration;
    LARGE_INTEGER TerminateExpiration;
    LARGE_INTEGER RenewTime;
    LARGE_INTEGER OutgoingMsgId;
    LARGE_INTEGER PreArbitrationSubjectTime;

    std::int32_t RequestLeaseDuration;
    std::int32_t RequestLeaseSuspendDuration;
    std::int32_t RequestArbitrationDuration;

    bool OldDurationUpdateState = false;

    NTSTATUS status;

    TerminateExpiration.QuadPart = INT64_MAX;
    OutgoingMsgId.QuadPart = 0;

    static_cast<void>(Dpc);
    static_cast<void>(SystemArgument1);
    static_cast<void>(SystemArgument2);

    KeAcquireSpinLockAtDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    OldSubjectState = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState;
    OldMonitorState = RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState;

    //
    // Take the system time.
    //
    GetCurrentTime(&Now);

    if (IsLeaseAgentFailed(RemoteLeaseAgentContext->LeaseAgentContext))
    {
        if (IS_LARGE_INTEGER_GREATER_THAN_OR_EQUAL_LARGE_INTEGER(
                Now, 
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectFailTime
                )
            ) {
            
            //
            // Perform subject expiration.
            //
            OnSubjectExpired(RemoteLeaseAgentContext);
        }

        goto Done;
    }

    if (LEASE_STATE_ACTIVE != RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState ||
        LEASE_STATE_EXPIRED <= RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState) {
        
        //
        // If the arbitration result timeout, this callback will be called. We detect if we are in arbitration state.
        // We check if the time now is greater or equals to the subject fail time. This is to avoid the race that monitor expired timer
        // and renew arbitrate timer called at the same time, that caused the arbitration result timeout detection to fail.
        //
        if (RemoteLeaseAgentContext->State == SUSPENDED &&
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState == LEASE_STATE_EXPIRED &&
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState == LEASE_STATE_EXPIRED &&
            IS_LARGE_INTEGER_GREATER_THAN_OR_EQUAL_LARGE_INTEGER(Now, RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectFailTime))
        {
            EventWriteArbitrationResultTimeout(NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
                );

            //
            // Fail lease since the arbitration result timeout
            //
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_FAILED;
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_INACTIVE;

            OnLeaseFailure(RemoteLeaseAgentContext->LeaseAgentContext);
        }

        //
        // This timer fired too late.
        //
        goto Done;
    }

    //
    // Has lease expired?
    //
    if (IS_LARGE_INTEGER_GREATER_THAN_OR_EQUAL_LARGE_INTEGER(Now, RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime))
    {
        // The subject timer will take care of lease failure.
        //
        if (LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        {
            goto Done;
        }

        EventWriteSubjectExpired(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
            Now.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime.QuadPart
            );

        // Monitor and subject have now expired.
        //
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_EXPIRED;
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_EXPIRED;

        // Cancel the monitor timer.
        //
        DequeueTimer(
            RemoteLeaseAgentContext,
            &RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorTimer
            );

        // If there's no monitor and we never sent any messages, fail silently
        //
        if ((RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState != LEASE_STATE_ACTIVE) &&
            (RemoteLeaseAgentContext->LeaseRelationshipContext->LeaseMessageSent != true))
        {
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_INACTIVE;

            SetRemoteLeaseAgentFailed(RemoteLeaseAgentContext);
        }
        else
        {
            // Go to arbitration.
            //
            CreateArbitrationRequest(RemoteLeaseAgentContext);
        }
    }
    else   // Regular renew logic
    {
        if (IsRemoteLeaseAgentFailed(RemoteLeaseAgentContext))
        {
            // The remote lease agent should not send any more renew messages.
            goto Done;
        }

        if (RemoteLeaseAgentContext->LeaseRelationshipContext->IsRenewRetry == true)
        {
            RemoteLeaseAgentContext->LeaseRelationshipContext->IndirectLeaseCount++;

            RenewTime = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime;

            // Fire the timer when the lease expires.
            //
            ArmTimer(
                RemoteLeaseAgentContext,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimer,
                RenewTime,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimerDpc
                );
            //
            // Enqueue the prearbitration subject timer.
            //
            LARGE_INTEGER_SUBTRACT_INTEGER_AND_ASSIGN(PreArbitrationSubjectTime, RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime, PreArbitrationTicks);
            ArmTimer(
                RemoteLeaseAgentContext,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->PreArbitrationSubjectTimer,
                PreArbitrationSubjectTime,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->PreArbitrationSubjectTimerDpc
                );
            
            if (RemoteLeaseAgentContext->LeaseAgentContext->ConsecutiveIndirectLeaseLimit != 0 &&
                RemoteLeaseAgentContext->LeaseRelationshipContext->IndirectLeaseCount < RemoteLeaseAgentContext->LeaseAgentContext->ConsecutiveIndirectLeaseLimit)
            {
                //
                // RenewRetry is true, initial the indirect lease logic
                // The renew need to be retried, forward the request (regular/termination) to all neighbors
                //
                SendIndirectLeaseForwardMessages(RemoteLeaseAgentContext);
            }
            else
            {
                // Reach the limit, don't initiate the indirect lease process
                EventWriteIndirectLeaseReachLimit(
                    NULL,
                    RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                    RemoteLeaseAgentContext->Instance.QuadPart,
                    RemoteLeaseAgentContext->LeaseRelationshipContext->IndirectLeaseCount,
                    RemoteLeaseAgentContext->LeaseAgentContext->ConsecutiveIndirectLeaseLimit,
                    RemoteLeaseAgentContext->LeaseAgentContext->LeaseConfigDurations.MaxIndirectLeaseTimeout,
                    RemoteLeaseAgentContext->LeaseAgentContext->LeaseConfigDurations.LeaseDuration
                    );

            }

            goto Done;
        }

        // Remember the old flag before it is changed in GetDurationsForRequest
        OldDurationUpdateState = RemoteLeaseAgentContext->LeaseRelationshipContext->IsDurationUpdated;

        GetDurationsForRequest(
            RemoteLeaseAgentContext,
            &RequestLeaseDuration,
            &RequestLeaseSuspendDuration,
            &RequestArbitrationDuration,
            false);

        NewExpiration.QuadPart = Now.QuadPart + RequestLeaseDuration * Common::TimeSpan::TicksPerMillisecond;
        if (IS_LARGE_INTEGER_GREATER_THAN_LARGE_INTEGER(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime, NewExpiration))
        {
            // Duration may be dynamically changed
            // If this happens, we should reset the renew timer without sending out the renew request
            // Since it does make sense to request a new expiration that is less than the current one

            EventWriteSubjectRequestedLeaseExpiration(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RequestLeaseDuration,
                Now.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime.QuadPart,
                NewExpiration.QuadPart,
                OldDurationUpdateState
                );

            SetRenewTimer(RemoteLeaseAgentContext, false, RequestLeaseDuration);

            // Restore this flag since the request wasn't really sent out
            RemoteLeaseAgentContext->LeaseRelationshipContext->IsDurationUpdated = OldDurationUpdateState;
            goto Done;

        }

        //
        // Set the next timer for renew/expire.
        //
        SetRenewTimer(RemoteLeaseAgentContext, true, RequestLeaseDuration);
        LEASE_RELATIONSHIP_IDENTIFIER_SET emptySet;

        //
        // Create lease renew request message. Check to see if we need to send
        // a regular renew request or a lease termination request.
        //
        if (RemoteLeaseAgentContext->SubjectHashTable.empty())
        {
            // Set the remote lease agent state to suspended.
            // When the termination ack comes back, then we can enable it again.
            //
            LAssert(OPEN == RemoteLeaseAgentContext->State || SUSPENDED == RemoteLeaseAgentContext->State);
            if (OPEN == RemoteLeaseAgentContext->State)
            {
                SetRemoteLeaseAgentState(RemoteLeaseAgentContext, SUSPENDED);
            }
            // Create lease renew terminate request message.
            //
            SerializeLeaseMessage(
                RemoteLeaseAgentContext,
                LEASE_REQUEST,
                RemoteLeaseAgentContext->SubjectEstablishPendingHashTable,
                RemoteLeaseAgentContext->SubjectFailedPendingHashTable,
                RemoteLeaseAgentContext->MonitorFailedPendingHashTable,
emptySet ,
emptySet,
emptySet,
emptySet,
                RemoteLeaseAgentContext->SubjectTerminatePendingHashTable,
emptySet,
                DURATION_MAX_VALUE,
                TerminateExpiration,
                DURATION_MAX_VALUE,
                DURATION_MAX_VALUE,
                false,
                &LeaseMessage,
                &LeaseMessageSize
                );

            if (NULL != LeaseMessage) 
            {
                OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) LeaseMessage)->MessageIdentifier.QuadPart;
            }

            EventWriteLeaseRelationSendingTermination(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
                GetMessageType(LEASE_REQUEST),
                OutgoingMsgId.QuadPart
                );

        }
        else    // Create regular lease renew request message.
        {
 
            // Send out the request with the requested duration and expiration
            SerializeLeaseMessage(
                RemoteLeaseAgentContext,
                LEASE_REQUEST,
                RemoteLeaseAgentContext->SubjectEstablishPendingHashTable,
                RemoteLeaseAgentContext->SubjectFailedPendingHashTable,
                RemoteLeaseAgentContext->MonitorFailedPendingHashTable,
emptySet,
emptySet,
emptySet,
emptySet,
                RemoteLeaseAgentContext->SubjectTerminatePendingHashTable,
emptySet,
                RequestLeaseDuration,
                NewExpiration,
                RequestLeaseSuspendDuration,
                RequestArbitrationDuration,
                false,
                &LeaseMessage,
                &LeaseMessageSize
                );

            if (NULL != LeaseMessage) 
            {
                OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) LeaseMessage)->MessageIdentifier.QuadPart;
            }

            EventWriteLeaseRelationSendingLeaseRenewal(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
                GetMessageType(LEASE_REQUEST),
                OutgoingMsgId.QuadPart
                ); 
        }

        //
        // Send request if it was successfully created.
        //
        if (NULL != LeaseMessage) {

            AddRef(RemoteLeaseAgentContext);

            status = TransportSendBufferNotification(
                RemoteLeaseAgentContext->PartnerTarget,
                LeaseMessage,
                LeaseMessageSize,
                MarkLeaseRelationshipSent,
                RemoteLeaseAgentContext
                );

            if (!ktl::status::succeeded(status))
            {
                Release(RemoteLeaseAgentContext);
            }
        }
    }

Done:

    if (OldSubjectState != RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState ||
        OldMonitorState != RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
    {
        // Trace only if the state is changed
        //
        EventWriteLeaseRelationTransition3(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            GetLeaseState(OldSubjectState),
            GetLeaseState(OldMonitorState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
            ); 
    }

    KeReleaseSpinLockFromDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    //
    // Dereference remote lease agent.
    //
    Release(RemoteLeaseAgentContext);
}

VOID
PreArbitrationTimer(
/* [in] */ PKDPC Dpc,
/* [in][optional] */ PVOID DeferredContext,
/* [in][optional] */ PVOID SystemArgument1,
/* [in][optional] */ PVOID SystemArgument2
)

/*++

Routine Description:

    Lease relationship pre arbitration timer which fires before real arbitration

    request indicating that current lease agent is alive.

Parameters Description:

    Dpc - n/a

    DeferredContext - n/a

    SystemArgument1 - n/a

    SystemArgument2 - n/a

Return Value:

    n/a

--*/

{
    PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext = (PREMOTE_LEASE_AGENT_CONTEXT)DeferredContext;
    PLEASING_APPLICATION_CONTEXT LeasingApplicationContext = NULL;
    PVOID IterLeasingApplication = NULL;
    static_cast<void>(Dpc);
    static_cast<void>(SystemArgument1);
    static_cast<void>(SystemArgument2);

    if (NULL == RemoteLeaseAgentContext)
    {
        return;
    }

    KeAcquireSpinLockAtDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    for(auto iter = RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable.begin(); iter != RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable.end(); iter++)
    {
        //
        // Retrieve leasing application identifier.
        //
        LeasingApplicationContext = *iter;

        if (LeasingApplicationContext->IsArbitrationEnabled) {
            break; // found one
        }
    }

    if (NULL != LeasingApplicationContext)
    {
        EventWriteFirePreArbitration(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
            );

        TryDelayedRequestCompletion(
            LeasingApplicationContext,
            LEASING_APPLICATION_ARBITRATE,
            NULL,
            LeasingApplicationContext->Instance,
            NULL,
            0,
            0,
            &RemoteLeaseAgentContext->RemoteSocketAddress,//jc NULL
            RemoteLeaseAgentContext->LeaseAgentContext->Instance.QuadPart,
            0,
            STATUS_SUCCESS,
            true,
            0,
            NULL,
            NULL,
            RemoteLeaseAgentContext->RemoteVersion,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            0
            );
    }
   
    KeReleaseSpinLockFromDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    //
    // Dereference remote lease agent.
    //
    Release(RemoteLeaseAgentContext);

}

//TODO shuxu
//KDEFERRED_ROUTINE PostArbitrationTimer;
    
VOID
PostArbitrationTimer(
    /* [in] */ PKDPC Dpc,
    /* [in][optional] */ PVOID DeferredContext,
    /* [in][optional] */ PVOID SystemArgument1,
    /* [in][optional] */ PVOID SystemArgument2
    )
    
/*++

Routine Description:

    Lease relationship renew timer.

Parameters Description:

    Dpc - renew timer Dpc routine.

    DeferredContext - remote lease agent context.

    SystemArgument1 - n/a

    SystemArgument2 - n/a

Return Value:

    n/a

--*/

{
    PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext = (PREMOTE_LEASE_AGENT_CONTEXT)DeferredContext;
    ONE_WAY_LEASE_STATE OldSubjectState = LEASE_STATE_INACTIVE;
    ONE_WAY_LEASE_STATE OldMonitorState = LEASE_STATE_INACTIVE;

    static_cast<void>(Dpc);
    static_cast<void>(SystemArgument1);
    static_cast<void>(SystemArgument2);

    if (NULL == RemoteLeaseAgentContext)
    {
        return;
    }

    KeAcquireSpinLockAtDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    OldSubjectState = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState;
    OldMonitorState = RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState;

    //
    // Perform monitor expiration.
    //
    OnMonitorExpired(RemoteLeaseAgentContext);

    EventWriteLeaseRelationTransition4(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(OldSubjectState),
        GetLeaseState(OldMonitorState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        );

        KeReleaseSpinLockFromDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);

    //
    // Dereference remote lease agent.
    //
    Release(RemoteLeaseAgentContext);
}

VOID
PingRetryTimer(
/* [in] */ PKDPC Dpc,
/* [in][optional] */ PVOID DeferredContext,
/* [in][optional] */ PVOID SystemArgument1,
/* [in][optional] */ PVOID SystemArgument2
)
{
    PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext = (PREMOTE_LEASE_AGENT_CONTEXT)DeferredContext;
    LARGE_INTEGER Now;
    LARGE_INTEGER NextPingRetryTime;
    static_cast<void>(Dpc);
    static_cast<void>(SystemArgument1);
    static_cast<void>(SystemArgument2);

    if (NULL == RemoteLeaseAgentContext)
    {
        return;
    }

    KeAcquireSpinLockAtDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);
    
    // If not in Ping process, abort this.
    if (false == IsRemoteLeaseAgentInPing(RemoteLeaseAgentContext))
    {
        //
        // Attempt to dequeue the timer.
        //
        DequeueTimer(RemoteLeaseAgentContext, &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimer);
    }
    else
    {
        //
        // Send Ping request and set the retry
        //
        SendPingRequestMessage(RemoteLeaseAgentContext);

        GetCurrentTime(&Now);
        LARGE_INTEGER_ADD_INTEGER_AND_ASSIGN(NextPingRetryTime, Now, PingRetryTicks);

        ArmTimer(
            RemoteLeaseAgentContext,
            &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimer,
            NextPingRetryTime,
            &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimerDpc
            );
    }

    KeReleaseSpinLockFromDpcLevel(&RemoteLeaseAgentContext->LeaseAgentContext->Lock);
    //
    // Dereference remote lease agent.
    //
    Release(RemoteLeaseAgentContext);
}

NTSTATUS
LeaseRelationshipConstructor(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [out] */ PLEASE_RELATIONSHIP_CONTEXT * result
    )

/*++

Routine Description:

    Constructs a new lease context structure.

Arguments:

    RemoteLeaseAgentContext - remote lease agent containing this lease relationship

Return Value:

    NULL if remote lease context structure could not be allocated and/or initialized.

--*/

{
    auto LeaseRelationshipContext = new LEASE_RELATIONSHIP_CONTEXT();
    NTSTATUS status = STATUS_UNSUCCESSFUL;

    *result = LeaseRelationshipContext;
    if (NULL == LeaseRelationshipContext) {

        EventWriteAllocateFail14(
            NULL
            );
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto Error;
    }

    //
    // Initialize subject information.
    //
    LeaseRelationshipContext->SubjectState = LEASE_STATE_INACTIVE;
    //
    // Initialize subject timer.
    //
    CreateTimer(LeaseRelationshipContext->SubjectTimer, SubjectExpiredTimer, RemoteLeaseAgentContext);

    //
    // Set subject times.
    //
    LeaseRelationshipContext->SubjectExpireTime.QuadPart = INT64_MAX;
    LeaseRelationshipContext->SubjectSuspendTime.QuadPart = INT64_MAX;
    LeaseRelationshipContext->SubjectFailTime.QuadPart = INT64_MAX;
    
    //
    // Initialize monitor information.
    //
    LeaseRelationshipContext->MonitorState = LEASE_STATE_INACTIVE;
    //
    // Initialize monitor timer.
    //
    CreateTimer(LeaseRelationshipContext->MonitorTimer, MonitorExpiredTimer, RemoteLeaseAgentContext);

    //
    // Set monitor times.
    //
    LeaseRelationshipContext->MonitorExpireTime.QuadPart = INT64_MAX;

    //
    // Initialize common to both subject and monitor.
    //

    //
    // Initialize renew lease timer.
    //
    CreateTimer(LeaseRelationshipContext->RenewOrArbitrateTimer, RenewOrArbitrateTimer, RemoteLeaseAgentContext);

    //
    // Initialize the pre-arbitration subject timer.
    //
    CreateTimer(LeaseRelationshipContext->PreArbitrationSubjectTimer, PreArbitrationTimer, RemoteLeaseAgentContext);

    //
    // Initialize the pre-arbitration monitor timer.
    //
    CreateTimer(LeaseRelationshipContext->PreArbitrationMonitorTimer, PreArbitrationTimer, RemoteLeaseAgentContext);

    //
    // Initialize arbitration timer.
    //
    CreateTimer(LeaseRelationshipContext->PostArbitrationTimer, PostArbitrationTimer, RemoteLeaseAgentContext);

    //
    // Initialize ping retry timer.
    //
    CreateTimer(LeaseRelationshipContext->PingRetryTimer, PingRetryTimer, RemoteLeaseAgentContext);

    //
    // Set invalid duration.
    //
    LeaseRelationshipContext->Duration = DURATION_MAX_VALUE;
    LeaseRelationshipContext->LeaseSuspendDuration = DURATION_MAX_VALUE;
    LeaseRelationshipContext->ArbitrationDuration = DURATION_MAX_VALUE;
    // By default, use regular duration index
    LeaseRelationshipContext->EstablishDurationType = LEASE_DURATION;

    // Durations requested by the lease partner; initialized to MAX
    LeaseRelationshipContext->RemoteLeaseDuration = DURATION_MAX_VALUE;
    LeaseRelationshipContext->RemoteSuspendDuration = DURATION_MAX_VALUE;
    LeaseRelationshipContext->RemoteArbitrationDuration = DURATION_MAX_VALUE;

    LeaseRelationshipContext->IsRenewRetry = false;
    LeaseRelationshipContext->RenewRetryCount = 0;

    return STATUS_SUCCESS;
    
Error:

    return status;
}

VOID 
LeaseRelationshipDestructor(
    PLEASE_RELATIONSHIP_CONTEXT LeaseRelationshipContext
    )

/*++

Routine Description:

    Destroys an existent lease context structure. At this point 
    in time all the timers and dpcs associated with this lease
    context should have been terminated.

Arguments:

    LeaseContext - lease context to be deallocated

Return Value:

    n/a

--*/

{
    //
    // This cannot be called until the timers are absolutely terminated.
    //
    ExFreePool(LeaseRelationshipContext);
}

PLEASE_RELATIONSHIP_IDENTIFIER 
LeaseRelationshipIdentifierConstructor(
    /* [in] */ LPCWSTR LeasingApplicationIdentifier,
    /* [in] */ LPCWSTR RemoteLeasingApplicationIdentifier
    )

/*++

Routine Description:

    Constructs a new lease relationship identifier.

Arguments:

    LeasingApplicationIdentifier - leasing application identifier.
    
    RemoteLeasingApplicationIdentifier - remote leasing application identifier.

Return Value:

    NULL if lease relationship identifier could not be allocated and/or initialized.

--*/

{
    NTSTATUS Status = STATUS_UNSUCCESSFUL;
    std::size_t WcharLength = 0;
    std::size_t AppIdLength = 0;
    std::size_t AppIdSize = 0;
    auto LeaseRelationshipIdentifier = new LEASE_RELATIONSHIP_IDENTIFIER();

    if (NULL == LeaseRelationshipIdentifier) {

        EventWriteAllocateFail15(
            NULL
            );
        goto Error;
    }

    //
    // Populate remote leasing application identifier.
    //
    Status = RtlStringCchLengthW(
        RemoteLeasingApplicationIdentifier,
        opensf::win32::MaxPath + 1,
        &WcharLength
        );

    if (!ktl::status::succeeded(Status))
    {
        EventWriteLeaseDriverTextTraceError(NULL, L"Str length check failed with ", Status);
        goto Error;
    }

    Status = RtlULongLongAdd(
        WcharLength,
        1,
        &AppIdLength);

    if (!ktl::status::succeeded(Status))
    {
        EventWriteLeaseDriverTextTraceError(
            NULL,
            L"AppIdSize RtlULongLongAdd failed in LeaseRelationshipIdentifierConstructor",
            Status);

        goto Error;
    }

    Status = RtlULongLongMult(
        AppIdLength,
        sizeof(WCHAR),
        &AppIdSize);

    if (!ktl::status::succeeded(Status))
    {
        EventWriteLeaseDriverTextTraceError(
            NULL,
            L"AppIdSize RtlULongLongMult failed in LeaseRelationshipIdentifierConstructor",
            Status);

        goto Error;
    }

    LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier = (LPWSTR)ExAllocatePoolWithTag(
        NonPagedPool,
        AppIdSize,
        LEASE_RELATHIONSHIP_ID_TAG
        );
    
    if (NULL == LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier) {

        EventWriteAllocateFail16(
            NULL
            );
        goto Error;
    }

    Status = RtlStringCchCopyW(
        LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
        WcharLength + 1,
        RemoteLeasingApplicationIdentifier
        );

    if (!ktl::status::succeeded(Status))
    {
        EventWriteLeaseDriverTextTraceError(NULL, L"Str copy failed with ", Status);
        goto Error;
    }

    //
    // Used for serialization.
    //
    LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifierByteCount =
        static_cast<std::uint32_t>(AppIdSize);

    //
    // Populate lease relationship leasing application.
    //
    LeaseRelationshipIdentifier->LeasingApplicationContext = LeasingApplicationConstructor(
        LeasingApplicationIdentifier,
        NULL
        );
    
    if (NULL == LeaseRelationshipIdentifier->LeasingApplicationContext) {

        goto Error;
    }

    EventWriteLeaseRelationshipCreateTrace(
        NULL,
        LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
        LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
        reinterpret_cast<std::intptr_t>(LeaseRelationshipIdentifier)
        );

    return LeaseRelationshipIdentifier;

Error:

    //
    // Perform cleanup if any.
    //
    if (NULL != LeaseRelationshipIdentifier)
    {
        if (NULL != LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier)
        {
            ExFreePool( LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier );
        }

        if (NULL != LeaseRelationshipIdentifier->LeasingApplicationContext)
        {
            LeasingApplicationDestructor(LeaseRelationshipIdentifier->LeasingApplicationContext);
        }

        ExFreePool(LeaseRelationshipIdentifier);
    }

    return NULL;
}

VOID 
LeaseRelationshipIdentifierDestructor(
    /* [in] */ PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier
    )

/*++

Routine Description:

    Destroys an existent lease relationship identifier.

Arguments:

    LeaseRelationshipIdentifier - lease relationship identifier to be deallocated

Return Value:

    n/a

--*/

{
    EventWriteLeaseRelationshipIdentifierDelete(
        NULL,
        LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
        LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
        reinterpret_cast<std::intptr_t>(LeaseRelationshipIdentifier)
        );
    
    LeasingApplicationDestructor(LeaseRelationshipIdentifier->LeasingApplicationContext);
    
    ExFreePool( LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier );
    
    ExFreePool(LeaseRelationshipIdentifier);
}

VOID
SwitchLeaseRelationshipLeasingApplicationIdentifiers(
    /* [in] */ PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier
    )
    
/*++

Routine Description:

    Temporarily switches identifiers in the lease relationship.
    Use this method with caution and in pairs.

Arguments:

    LeaseRelationshipIdentifier - the lease relationship to modify.

Return Value:

    n/a

--*/

{
    LPWSTR LeasingApplicationIdentifier = NULL;
    
    LeasingApplicationIdentifier = LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier;
    LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier = LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier;
    LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier = LeasingApplicationIdentifier;
}

PLEASE_RELATIONSHIP_IDENTIFIER 
AddToLeaseRelationshipIdentifierList(
    /* [in] */ PLEASING_APPLICATION_CONTEXT LeasingApplicationContext,
    /* [in] */ LPCWSTR RemoteLeasingApplicationIdentifier,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & HashTable
    )

/*++

Routine Description:

    Adds a lease relationship identifier to one of the remote lease agent lists.

Arguments:

    LeasingApplicationContext - initiating leasing application.

    RemoteLeasingApplicationIdentifier - target remote leasing aplication.

    HashTable - hash table representing the list to add into.

Return Value:

    NULL if lease identifier structure could not be allocated and/or initialized.

--*/

{
    NTSTATUS Status = STATUS_UNSUCCESSFUL;
    PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier = NULL;
    PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifierExistent = NULL;

    //
    // Create lease relationship identifier.
    //
    LeaseRelationshipIdentifier = LeaseRelationshipIdentifierConstructor(
        LeasingApplicationContext->LeasingApplicationIdentifier,
        RemoteLeasingApplicationIdentifier
        );

    if (NULL == LeaseRelationshipIdentifier) {

        goto Error;
    }
        
    //
    // Populate list in the remote lease agent.
    //
    HashTable.insert(LeaseRelationshipIdentifier);
    LeaseRelationshipIdentifierExistent = LeaseRelationshipIdentifier;
    if (NULL == LeaseRelationshipIdentifierExistent) {
    
        //
        // Hash table memory allocation failed.
        //
        Status = STATUS_INSUFFICIENT_RESOURCES;
        
    } else if (LeaseRelationshipIdentifierExistent != LeaseRelationshipIdentifier) {
    
        //
        // Cannot have a duplicate lease relationship.
        //
        Status = STATUS_INVALID_PARAMETER;
        
    } else {
    
        //
        // Lease relationship identifier inserted successfully.
        //
        Status = STATUS_SUCCESS;
    }
    
    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }
    
    return LeaseRelationshipIdentifier;

Error:

    if (NULL != LeaseRelationshipIdentifier) {
        
        LeaseRelationshipIdentifierDestructor(LeaseRelationshipIdentifier);
    }

    return NULL;
}

std::uint32_t
GetLeaseRelationshipIdentifierListSize(
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & HashTable
    )

/*++

Routine Description:

    Computes the size of the list of identifiers from the list.

Arguments:

    HashTable - list with identifiers.

Return Value:

    Size of list in bytes.
    
--*/

{
    std::uint32_t Size = 0;

    Size += sizeof(std::uint32_t); /* size required for the size of the list */
    Size += sizeof(std::uint32_t); /* size required for the count of elements */

    for (PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier: HashTable) {

        //
        // Byte count of the identifier.
        //
        Size += sizeof(std::uint32_t);
        //
        // Size of the identifier.
        //
        Size += LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifierByteCount;

        //
        // Byte count of the identifier.
        //
        Size += sizeof(std::uint32_t);
        //
        // Size of the identifier.
        //
        Size += LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifierByteCount;
    }

    return Size;
}

NTSTATUS
SerializeLeaseRelationshipIdentifierList(
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & HashTable,
    /* [in][byte_count(BufferSize)] */ std::byte * Buffer,
    /* [in] */ std::uint32_t ElementCount,
    /* [in] */ std::uint32_t BufferSize
    )

/*++

Routine Description:

    Serializes the list of identifiers from the list into a buffer.

Arguments:

    HashTable - list with identifiers.

    ElementCount -  count of elements to serialize.

    Buffer - holds the serialized list.

    BufferSize - complete buffer size for this list.

Return Value:

    n/a
    
--*/

{
    if (!Buffer) return STATUS_INVALID_PARAMETER;
    if (BufferSize < 2 * sizeof(std::uint32_t)) return STATUS_INSUFFICIENT_RESOURCES;

    // An explicit zero count omits this list even when the table is populated.
    if (ElementCount != 0) ElementCount = static_cast<std::uint32_t>(HashTable.size());
    std::span remaining(Buffer, BufferSize);
    std::memcpy(remaining.data(), &BufferSize, sizeof(std::uint32_t));
    std::memcpy(remaining.data() + sizeof(std::uint32_t), &ElementCount, sizeof(std::uint32_t));
    remaining = remaining.subspan(2 * sizeof(std::uint32_t));

    auto writeIdentifier = [&](LPCWSTR identifier, std::uint32_t bytes) -> NTSTATUS
    {
        if (!identifier) return LeaseDataError;
        if (remaining.size() < sizeof(bytes) || bytes > remaining.size() - sizeof(bytes))
            return STATUS_INSUFFICIENT_RESOURCES;
        std::memcpy(remaining.data(), &bytes, sizeof(bytes));
        std::memcpy(remaining.data() + sizeof(bytes), identifier, bytes);
        remaining = remaining.subspan(sizeof(bytes) + bytes);
        return STATUS_SUCCESS;
    };

    if (ElementCount != 0)
    {
        for (auto relationship : HashTable)
        {
            auto local = relationship->LeasingApplicationContext;
            auto status = writeIdentifier(local->LeasingApplicationIdentifier, local->LeasingApplicationIdentifierByteCount);
            if (!ktl::status::succeeded(status)) return status;
            status = writeIdentifier(relationship->RemoteLeasingApplicationIdentifier, relationship->RemoteLeasingApplicationIdentifierByteCount);
            if (!ktl::status::succeeded(status)) return status;
        }
    }
    return remaining.empty() ? STATUS_SUCCESS : LeaseDataError;
}

namespace
{
    // Immediately follows the variable-length UTF-16 address, potentially unaligned.
    struct ListenEndpointSuffix
    {
        std::uint16_t resolveType;
        std::uint16_t port;
    };
    static_assert(sizeof(ListenEndpointSuffix) == 4);
}

NTSTATUS
SerializeMessageListenEndPoint(
    /* [in] */ PTRANSPORT_LISTEN_ENDPOINT RemoteSocketAddress,
    /* [in][byte_count(BufferSize)] */ std::byte * StartBuffer,
    /* [in] */ std::uint32_t BufferSize
    )

/*++
Routine description
    
    - Serialize the Socket Address in the message
    - BufferSize is the total length including the resove type and port. 
--*/
{
    if (!RemoteSocketAddress || !StartBuffer || BufferSize <= sizeof(ListenEndpointSuffix)) return LeaseDataError;
    auto addressSize = BufferSize - sizeof(ListenEndpointSuffix);
    if (addressSize > sizeof(RemoteSocketAddress->Address) || addressSize % sizeof(WCHAR))
        return LeaseDataError;

    std::memcpy(StartBuffer, RemoteSocketAddress->Address, addressSize);
    ListenEndpointSuffix suffix{RemoteSocketAddress->ResolveType, RemoteSocketAddress->Port};
    std::memcpy(StartBuffer + addressSize, &suffix, sizeof(suffix));
    return STATUS_SUCCESS;
}

NTSTATUS
SerializeMessageExtension(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in][byte_count(BufferSize)] */ std::byte * StartBuffer,
    /* [in] */ std::uint32_t BufferSize
    )
/*++
    - Serialize the message extension
--*/
{

    std::uint32_t MsgExtSize = sizeof(LEASE_MESSAGE_EXT);
    std::uint32_t InstanceSize = sizeof(LARGE_INTEGER);

    if (NULL == StartBuffer)
    {
        return STATUS_INVALID_PARAMETER;
    }

    if (BufferSize < MsgExtSize)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!RemoteLeaseAgentContext) return STATUS_INVALID_PARAMETER;
    std::memcpy(StartBuffer, &RemoteLeaseAgentContext->RemoteLeaseAgentInstance, InstanceSize);

    return STATUS_SUCCESS;

}

NTSTATUS
SerializeLeaseMessage(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ LEASE_MESSAGE_TYPE LeaseMessageType,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectEstablishPendingList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectFailedPendingList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & MonitorFailedPendingList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectPendingAcceptedList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectPendingRejectedList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectFailedAcceptedList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & MonitorFailedAcceptedList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectTerminatePendingList,
    /* [in][optional] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectTerminateAcceptedList,
    /* [in] */ std::int32_t Duration,
    /* [in] */ LARGE_INTEGER Expiration,
    /* [in] */ std::int32_t LeaseSuspendDuration,
    /* [in] */ std::int32_t ArbitrationDuration,
    /* [in] */ BOOLEAN IsTwoWayTermination,
    /* [in] */ PVOID* Buffer,
    /* [in] */ std::uint32_t* BufferSize
    )

/*++

Routine Description:

    Creates lease response message (header + body).

Arguments:

    RemoteLeaseAgentContext - remote lease agent context.

    LeaseMessageType - lease message type.

    SubjectEstablishPendingList - subject establish pending list.
    
    SubjectFailedPendingList - subject failed pending list.
    
    MonitorFailedPendingList - monitor failed dpending list.

    SubjectPendingAcceptedList - subject pending accepted list.

    SubjectPendingRejectedList - subject pending rejected list.

    SubjectFailedAcceptedList - subject accepted list.
    
    MonitorFailedAcceptedList - monitor accepted list.

    SubjectTerminatePendingList - subject terminate pending list.
    
    SubjectTerminateAcceptedList - subject terminate accepted list.

    Duration - requested lease TTL.
    
    Buffer - output buffer address.

    BufferSize - output buffer size address.

Return Value:

    STATUS_SUCCESS if lease message could be allocated and initialized.

--*/

{
    NTSTATUS Status = STATUS_SUCCESS;
    PLEASE_MESSAGE_HEADER LeaseMessageHeader = NULL;
    PVOID LeaseMessage = NULL;
    std::byte * StartBuffer = NULL;
    std::uint32_t LeaseMessageSize = 0;
    std::uint32_t LeaseMessageSubjectPendingListSize = 0;
    std::uint32_t LeaseMessageSubjectPendingListCount = 0;
    std::uint32_t LeaseMessageSubjectFailedPendingListSize = 0;
    std::uint32_t LeaseMessageSubjectFailedPendingListCount = 0;
    std::uint32_t LeaseMessageMonitorFailedPendingListSize = 0;
    std::uint32_t LeaseMessageMonitorFailedPendingListCount = 0;
    std::uint32_t LeaseMessageSubjectPendingAcceptedListSize = 0;
    std::uint32_t LeaseMessageSubjectPendingAcceptedListCount = 0;
    std::uint32_t LeaseMessageSubjectFailedAcceptedListSize = 0;
    std::uint32_t LeaseMessageSubjectFailedAcceptedListCount = 0;
    std::uint32_t LeaseMessageMonitorFailedAcceptedListSize = 0;
    std::uint32_t LeaseMessageMonitorFailedAcceptedListCount = 0;
    std::uint32_t LeaseMessageSubjectPendingRejectedListSize = 0;
    std::uint32_t LeaseMessageSubjectPendingRejectedListCount = 0;
    std::uint32_t LeaseMessageSubjectTerminatePendingListSize = 0;
    std::uint32_t LeaseMessageSubjectTerminatePendingListCount = 0;
    std::uint32_t LeaseMessageSubjectTerminateAcceptedListSize = 0;
    std::uint32_t LeaseMessageSubjectTerminateAcceptedListCount = 0;

    // Listen end point size in message body
    std::size_t LeaseMessageListenEndpointAddressSize = 0;
    std::uint32_t LeaseMessageListenEndpointSize = 0;

    // Remote Listen end point size in message body
    // This is for FORWARD_REQUEST/RESPONSE
    std::size_t RemoteListenEndpointAddressSize = 0;
    std::uint32_t RemoteListenEndpointSize = 0;

    std::uint32_t MsgHeaderSize = 0;
    std::uint32_t MsgExtSize = 0;

    // Relay messages use a different serialization function
    LAssert(LeaseMessageType != RELAY_REQUEST && LeaseMessageType != RELAY_RESPONSE);

    if (IsIndirectLeaseMsg(LeaseMessageType))
    {
        //For indirect lease forward messages, lease source address is added to header and body
        //
        MsgHeaderSize = sizeof(LEASE_MESSAGE_HEADER);
    }
    else
    {
        // Set the header size for regular lease message to be the same as V1 for backward compatibility
        // The header in V2 add RemoteListenEndPoint for indirect lease logic
        //
        MsgHeaderSize = sizeof(LEASE_MESSAGE_HEADER_V1);
    }

    //
    // Populate output arguments.
    //
    *Buffer = NULL;
    *BufferSize = 0;

    //
    // Compute number of elements in each list of interest.
    //
    LeaseMessageSubjectPendingListCount = SubjectEstablishPendingList.size();
    LeaseMessageSubjectFailedPendingListCount = SubjectFailedPendingList.size();
    LeaseMessageMonitorFailedPendingListCount = MonitorFailedPendingList.size();
    LeaseMessageSubjectPendingAcceptedListCount = SubjectPendingAcceptedList.size();
    LeaseMessageSubjectFailedAcceptedListCount = SubjectFailedAcceptedList.size();
    LeaseMessageMonitorFailedAcceptedListCount = MonitorFailedAcceptedList.size();
    LeaseMessageSubjectPendingRejectedListCount = SubjectPendingRejectedList.size();
    LeaseMessageSubjectTerminatePendingListCount = SubjectTerminatePendingList.size();
    LeaseMessageSubjectTerminateAcceptedListCount = SubjectTerminateAcceptedList.size();

    //
    // Compute message size from all the lists that need to be sent.
    //
    LeaseMessageSize = MsgHeaderSize;

    LeaseMessageSubjectPendingListSize = 
        GetLeaseRelationshipIdentifierListSize(SubjectEstablishPendingList);
    LeaseMessageSize += LeaseMessageSubjectPendingListSize;

    LeaseMessageSubjectFailedPendingListSize = 
        GetLeaseRelationshipIdentifierListSize(SubjectFailedPendingList);
    LeaseMessageSize += LeaseMessageSubjectFailedPendingListSize;

    LeaseMessageMonitorFailedPendingListSize = 
        GetLeaseRelationshipIdentifierListSize(MonitorFailedPendingList);
    LeaseMessageSize += LeaseMessageMonitorFailedPendingListSize;

    LeaseMessageSubjectPendingAcceptedListSize = 
        GetLeaseRelationshipIdentifierListSize(SubjectPendingAcceptedList);
    LeaseMessageSize += LeaseMessageSubjectPendingAcceptedListSize;

    LeaseMessageSubjectFailedAcceptedListSize = 
        GetLeaseRelationshipIdentifierListSize(SubjectFailedAcceptedList);
    LeaseMessageSize += LeaseMessageSubjectFailedAcceptedListSize;

    LeaseMessageMonitorFailedAcceptedListSize = 
        GetLeaseRelationshipIdentifierListSize(MonitorFailedAcceptedList);
    LeaseMessageSize += LeaseMessageMonitorFailedAcceptedListSize;

    LeaseMessageSubjectPendingRejectedListSize = 
        GetLeaseRelationshipIdentifierListSize(SubjectPendingRejectedList);
    LeaseMessageSize += LeaseMessageSubjectPendingRejectedListSize;

    LeaseMessageSubjectTerminatePendingListSize = 
        GetLeaseRelationshipIdentifierListSize(SubjectTerminatePendingList);
    LeaseMessageSize += LeaseMessageSubjectTerminatePendingListSize;

    LeaseMessageSubjectTerminateAcceptedListSize = 
        GetLeaseRelationshipIdentifierListSize(SubjectTerminateAcceptedList);
    LeaseMessageSize += LeaseMessageSubjectTerminateAcceptedListSize;

    GetListenEndPointSize(
            //TODO shuxu check

    (PTRANSPORT_LISTEN_ENDPOINT)&RemoteLeaseAgentContext->LeaseAgentContext->ListenAddress,
        &LeaseMessageListenEndpointAddressSize,
        &LeaseMessageListenEndpointSize);

    LeaseMessageSize += LeaseMessageListenEndpointSize;

    if (FORWARD_REQUEST == LeaseMessageType || FORWARD_RESPONSE == LeaseMessageType)
    {
//TODO shuxu check
        GetListenEndPointSize(
        (PTRANSPORT_LISTEN_ENDPOINT)&RemoteLeaseAgentContext->RemoteSocketAddress,
            &RemoteListenEndpointAddressSize,
            &RemoteListenEndpointSize);

        LeaseMessageSize += RemoteListenEndpointSize;
    }

    MsgExtSize = sizeof(LEASE_MESSAGE_EXT);

    Status = RtlULongAdd(
        LeaseMessageSize,
        MsgExtSize,
        &LeaseMessageSize);

    if (!ktl::status::succeeded(Status))
    {
        EventWriteLeaseDriverTextTraceError(
            NULL,
            L"SerializeLeaseMessage failed in RtlULongAdd ",
            Status);

        return Status;
    }

    //
    // Allocate message buffer.
    //
    LeaseMessage = ExAllocatePoolWithTag(
        NonPagedPool,
        LeaseMessageSize,
        LEASE_MESSAGE_TAG
        );

    if (NULL == LeaseMessage)
    {
        EventWriteAllocateFail17( NULL );
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    std::memset(LeaseMessage, 0, LeaseMessageSize);

    //
    // Start with the header.
    //
    LeaseMessageHeader = (PLEASE_MESSAGE_HEADER)LeaseMessage;

    //
    // Populate header information.
    //
    LeaseMessageHeader->MajorVersion = LEASE_PROTOCOL_MAJOR_VERSION;
    LeaseMessageHeader->MinorVersion = LEASE_PROTOCOL_MINOR_VERSION;
    LeaseMessageHeader->MessageHeaderSize = MsgHeaderSize;
    LeaseMessageHeader->MessageSize = LeaseMessageSize;

    if (IsSendingRequest(LeaseMessageType))
    {
        LeaseMessageHeader->LeaseInstance = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier;
    }
    else if (IsSendingResponse(LeaseMessageType))
    {
        LeaseMessageHeader->LeaseInstance = RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier;
    }
    else
    {
        LeaseMessageHeader->LeaseInstance.QuadPart = 0;
    }

    LeaseMessageHeader->RemoteLeaseAgentInstance = RemoteLeaseAgentContext->LeaseAgentContext->Instance;
    LeaseMessageHeader->Duration = Duration;
    LeaseMessageHeader->Expiration = Expiration;
    LeaseMessageHeader->LeaseSuspendDuration = LeaseSuspendDuration;
    LeaseMessageHeader->ArbitrationDuration = ArbitrationDuration;
    LeaseMessageHeader->IsTwoWayTermination = IsTwoWayTermination;
    LeaseMessageHeader->MessageType = LeaseMessageType;
    LeaseMessageHeader->MessageIdentifier = GetInstance();

    //
    // Set sizes/counts for the variable data segment in the message body.
    //
    LeaseMessageHeader->SubjectPendingListDescriptor.Size = LeaseMessageSubjectPendingListSize;
    LeaseMessageHeader->SubjectFailedPendingListDescriptor.Size = LeaseMessageSubjectFailedPendingListSize;
    LeaseMessageHeader->MonitorFailedPendingListDescriptor.Size = LeaseMessageMonitorFailedPendingListSize;
    LeaseMessageHeader->SubjectPendingAcceptedListDescriptor.Size = LeaseMessageSubjectPendingAcceptedListSize;
    LeaseMessageHeader->SubjectFailedAcceptedListDescriptor.Size = LeaseMessageSubjectFailedAcceptedListSize;
    LeaseMessageHeader->MonitorFailedAcceptedListDescriptor.Size = LeaseMessageMonitorFailedAcceptedListSize;
    LeaseMessageHeader->SubjectPendingRejectedListDescriptor.Size = LeaseMessageSubjectPendingRejectedListSize;
    LeaseMessageHeader->SubjectTerminatePendingListDescriptor.Size = LeaseMessageSubjectTerminatePendingListSize;
    LeaseMessageHeader->SubjectTerminateAcceptedListDescriptor.Size = LeaseMessageSubjectTerminateAcceptedListSize;

    LeaseMessageHeader->SubjectPendingListDescriptor.Count = LeaseMessageSubjectPendingListCount;
    LeaseMessageHeader->SubjectFailedPendingListDescriptor.Count = LeaseMessageSubjectFailedPendingListCount;
    LeaseMessageHeader->MonitorFailedPendingListDescriptor.Count = LeaseMessageMonitorFailedPendingListCount;
    LeaseMessageHeader->SubjectPendingAcceptedListDescriptor.Count = LeaseMessageSubjectPendingAcceptedListCount;
    LeaseMessageHeader->SubjectFailedAcceptedListDescriptor.Count = LeaseMessageSubjectFailedAcceptedListCount;
    LeaseMessageHeader->MonitorFailedAcceptedListDescriptor.Count = LeaseMessageMonitorFailedAcceptedListCount;
    LeaseMessageHeader->SubjectPendingRejectedListDescriptor.Count = LeaseMessageSubjectPendingRejectedListCount;
    LeaseMessageHeader->SubjectTerminatePendingListDescriptor.Count = LeaseMessageSubjectTerminatePendingListCount;
    LeaseMessageHeader->SubjectTerminateAcceptedListDescriptor.Count = LeaseMessageSubjectTerminateAcceptedListCount;

    LeaseMessageHeader->MessageListenEndPointDescriptor.Size = LeaseMessageListenEndpointSize;

    if (FORWARD_REQUEST == LeaseMessageType || FORWARD_RESPONSE == LeaseMessageType)
    {
        LeaseMessageHeader->LeaseListenEndPointDescriptor.Size = RemoteListenEndpointSize;
    }

    //
    // Set offsets for the lists.
    //

    // Set the message body begin offset by the MsgHeaderSize variable
    // , which varies if the message is for indirect lease
    //
    LeaseMessageHeader->SubjectPendingListDescriptor.StartOffset = MsgHeaderSize;

    LeaseMessageHeader->SubjectFailedPendingListDescriptor.StartOffset = 
        LeaseMessageHeader->SubjectPendingListDescriptor.StartOffset +
        LeaseMessageSubjectPendingListSize;
    LeaseMessageHeader->MonitorFailedPendingListDescriptor.StartOffset = 
        LeaseMessageHeader->SubjectFailedPendingListDescriptor.StartOffset +
        LeaseMessageSubjectFailedPendingListSize;
    LeaseMessageHeader->SubjectPendingAcceptedListDescriptor.StartOffset = 
        LeaseMessageHeader->MonitorFailedPendingListDescriptor.StartOffset +
        LeaseMessageMonitorFailedPendingListSize;
    LeaseMessageHeader->SubjectFailedAcceptedListDescriptor.StartOffset = 
        LeaseMessageHeader->SubjectPendingAcceptedListDescriptor.StartOffset +
        LeaseMessageSubjectPendingAcceptedListSize;
    LeaseMessageHeader->MonitorFailedAcceptedListDescriptor.StartOffset = 
        LeaseMessageHeader->SubjectFailedAcceptedListDescriptor.StartOffset +
        LeaseMessageSubjectFailedAcceptedListSize;
    LeaseMessageHeader->SubjectPendingRejectedListDescriptor.StartOffset = 
        LeaseMessageHeader->MonitorFailedAcceptedListDescriptor.StartOffset +
        LeaseMessageMonitorFailedAcceptedListSize;
    LeaseMessageHeader->SubjectTerminatePendingListDescriptor.StartOffset = 
        LeaseMessageHeader->SubjectPendingRejectedListDescriptor.StartOffset +
        LeaseMessageSubjectPendingRejectedListSize;
    LeaseMessageHeader->SubjectTerminateAcceptedListDescriptor.StartOffset = 
        LeaseMessageHeader->SubjectTerminatePendingListDescriptor.StartOffset +
        LeaseMessageSubjectTerminatePendingListSize;

    LeaseMessageHeader->MessageListenEndPointDescriptor.StartOffset =
        LeaseMessageHeader->SubjectTerminateAcceptedListDescriptor.StartOffset +
        LeaseMessageSubjectTerminateAcceptedListSize;

    if (FORWARD_REQUEST == LeaseMessageType || FORWARD_RESPONSE == LeaseMessageType)
    {
        LeaseMessageHeader->LeaseListenEndPointDescriptor.StartOffset = 
            LeaseMessageHeader->MessageListenEndPointDescriptor.StartOffset +
            LeaseMessageHeader->MessageListenEndPointDescriptor.Size;
    }

    //
    // Serialize lists.
    //
    StartBuffer = reinterpret_cast<std::byte *>(LeaseMessage) + MsgHeaderSize;

    //
    // Subject pending list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        SubjectEstablishPendingList,
        StartBuffer,
        LeaseMessageSubjectPendingListCount,
        LeaseMessageSubjectPendingListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageSubjectPendingListSize;

    //
    // Subject failed pending list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        SubjectFailedPendingList,
        StartBuffer,
        LeaseMessageSubjectFailedPendingListCount,
        LeaseMessageSubjectFailedPendingListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageSubjectFailedPendingListSize;

    //
    // Monitor failed pending list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        MonitorFailedPendingList,
        StartBuffer,
        LeaseMessageMonitorFailedPendingListCount,
        LeaseMessageMonitorFailedPendingListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageMonitorFailedPendingListSize;

    //
    // Subject pending accepted list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        SubjectPendingAcceptedList,
        StartBuffer,
        LeaseMessageSubjectPendingAcceptedListCount,
        LeaseMessageSubjectPendingAcceptedListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageSubjectPendingAcceptedListSize;

    //
    // Subject failed accepted list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        SubjectFailedAcceptedList,
        StartBuffer,
        LeaseMessageSubjectFailedAcceptedListCount,
        LeaseMessageSubjectFailedAcceptedListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageSubjectFailedAcceptedListSize;

    //
    // Monitor failed accepted list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        MonitorFailedAcceptedList,
        StartBuffer,
        LeaseMessageMonitorFailedAcceptedListCount,
        LeaseMessageMonitorFailedAcceptedListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageMonitorFailedAcceptedListSize;

    //
    // Subject pending rejected list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        SubjectPendingRejectedList,
        StartBuffer,
        LeaseMessageSubjectPendingRejectedListCount,
        LeaseMessageSubjectPendingRejectedListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageSubjectPendingRejectedListSize;
    
    //
    // Subject terminate pending list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        SubjectTerminatePendingList,
        StartBuffer,
        LeaseMessageSubjectTerminatePendingListCount,
        LeaseMessageSubjectTerminatePendingListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageSubjectTerminatePendingListSize;

    //
    // Subject terminate accepted list.
    //
    Status = SerializeLeaseRelationshipIdentifierList(
        SubjectTerminateAcceptedList,
        StartBuffer,
        LeaseMessageSubjectTerminateAcceptedListCount,
        LeaseMessageSubjectTerminateAcceptedListSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageSubjectTerminateAcceptedListSize;

    Status = SerializeMessageListenEndPoint(
            //TODO shuxu check

            (PTRANSPORT_LISTEN_ENDPOINT) &RemoteLeaseAgentContext->LeaseAgentContext->ListenAddress,
        StartBuffer,
        LeaseMessageListenEndpointSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;
    StartBuffer += LeaseMessageListenEndpointSize;

    if (FORWARD_REQUEST == LeaseMessageType || FORWARD_RESPONSE == LeaseMessageType)
    {
        Status = SerializeMessageListenEndPoint(
                //TODO shuxu check

                (PTRANSPORT_LISTEN_ENDPOINT) &RemoteLeaseAgentContext->RemoteSocketAddress,
            StartBuffer,
            RemoteListenEndpointSize
            );
        if (!ktl::status::succeeded(Status)) goto Error;
        StartBuffer += RemoteListenEndpointSize;
    }

    Status = SerializeMessageExtension(
        RemoteLeaseAgentContext,
        StartBuffer,
        MsgExtSize
        );
    if (!ktl::status::succeeded(Status)) goto Error;

    //
    // Populate output arguments.
    //
    *Buffer = LeaseMessage;
    *BufferSize = LeaseMessageSize;
    
    return STATUS_SUCCESS;

Error:

    //
    // Deallocate lease message. There was an error serializing the message.
    //
    ExFreePool(LeaseMessage);
    
    return Status;
}

NTSTATUS IsValidBodyDescriptor(
    /* [in] */ PLEASE_MESSAGE_BODY_LIST_DESCRIPTOR Descriptor,
    /* [in] */ PLEASE_MESSAGE_HEADER LeaseMessageHeader)
{
    // Descriptor does not overlap header
    if (Descriptor->StartOffset < LeaseMessageHeader->MessageHeaderSize) 
    {
        return STATUS_INVALID_PARAMETER;
    }

    // Descriptor starts inside message body, and leaves room for its length
    if (Descriptor->StartOffset >= LeaseMessageHeader->MessageSize) 
    {
        return STATUS_INVALID_PARAMETER;
    }

    // Descriptor ends inside message body
    if (Descriptor->StartOffset + Descriptor->Size > LeaseMessageHeader->MessageSize) 
    {
        return STATUS_INVALID_PARAMETER;
    }

    // Descriptor fits inside message body (redundant?)
    if (Descriptor->Size >= LeaseMessageHeader->MessageSize - LeaseMessageHeader->MessageHeaderSize) 
    {
        return STATUS_INVALID_PARAMETER;
    }

    return STATUS_SUCCESS;
}

NTSTATUS
IsValidMessageHeader(
    /* [in] */ PVOID Buffer,
    /* [in] */ std::uint32_t BufferSize
    )

/*

Routine Description:

    Validates the message header.

Arguments:

    Buffer - the buffer received.

    BufferSize - buffer size received.

Return Value:

   STATUS_SUCCESS if the message header is valid.
   
*/

{
    PLEASE_MESSAGE_HEADER LeaseMessageHeader = (PLEASE_MESSAGE_HEADER)Buffer;
    NTSTATUS Status;

    //
    // Check size.
    //
    if ((sizeof(LEASE_MESSAGE_HEADER) > BufferSize) ||
        (LeaseMessageHeader->MessageSize > BufferSize) ||
        (0 >= LeaseMessageHeader->MessageHeaderSize) ||
        (0 >= LeaseMessageHeader->MessageSize) ||
        (LeaseMessageHeader->MessageHeaderSize >= LeaseMessageHeader->MessageSize))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"buffer size"
            );

        return STATUS_INVALID_PARAMETER;
    }

    if (LeaseMessageHeader->MessageType != LEASE_REQUEST &&
        LeaseMessageHeader->MessageType != LEASE_RESPONSE &&
        LeaseMessageHeader->MessageType != PING_REQUEST &&
        LeaseMessageHeader->MessageType != PING_RESPONSE &&
        LeaseMessageHeader->MessageType != FORWARD_REQUEST &&
        LeaseMessageHeader->MessageType != FORWARD_RESPONSE &&
        LeaseMessageHeader->MessageType != RELAY_REQUEST &&
        LeaseMessageHeader->MessageType != RELAY_RESPONSE
        ) 
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"message type"
            );

        return STATUS_INVALID_PARAMETER;
    }

    if (!IsValidDuration(LeaseMessageHeader->Duration) && 
        LeaseMessageHeader->MessageType != PING_REQUEST &&
        LeaseMessageHeader->MessageType != PING_RESPONSE ) 
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"duration"
            );

        return STATUS_INVALID_PARAMETER;
    }

    if (IS_LARGE_INTEGER_LESS_THAN_OR_EQUAL_INTEGER(LeaseMessageHeader->LeaseInstance, 0) &&
        LeaseMessageHeader->MessageType != PING_REQUEST &&
        LeaseMessageHeader->MessageType != PING_RESPONSE ) 
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"lease instance"
            );

        return STATUS_INVALID_PARAMETER;
    }

    //
    // Check body descriptors.
    //
    Status = IsValidBodyDescriptor(&LeaseMessageHeader->SubjectPendingListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"SubjectPendingList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->SubjectFailedPendingListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"SubjectFailedPendingList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->MonitorFailedPendingListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"MonitorFailedPendingList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->SubjectPendingAcceptedListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"SubjectPendingAcceptedList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->SubjectFailedAcceptedListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"SubjectFailedAcceptedList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->MonitorFailedAcceptedListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"MonitorFailedAcceptedList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->SubjectPendingRejectedListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"SubjectPendingRejectedList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->SubjectTerminateAcceptedListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"SubjectTerminatedAcceptedList"
            );

        return Status;
    }

    Status = IsValidBodyDescriptor(&LeaseMessageHeader->SubjectTerminatePendingListDescriptor, LeaseMessageHeader);
    if (!ktl::status::succeeded(Status))
    {
        EventWriteInvalidMessageHeader(
            NULL,
            L"SubjectTerminatePendingList"
            );

        return Status;
    }

    return STATUS_SUCCESS;
}

VOID
ClearRelationshipIdentifierList(
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & HashTable
    )

/*++

Routine Description:

    Empties a hash table containing lease identifiers.

Arguments:

    HashTable - list with identifiers to clear out.

Return Value:

    n/a
    
--*/

{
    bool Deleted = false;

    //
    // Iterate over the lease relationships and deallocate them.
    //
    for(PLEASE_RELATIONSHIP_IDENTIFIER item: HashTable){
        //
        // Deallocate lease relationship identifier.
        //
        LeaseRelationshipIdentifierDestructor(item);
    }

    HashTable.clear();
}

VOID
ClearLeasingApplicationList(
    /* [in] */ LEASING_APPLICATION_CONTEXT_SET & HashTable
    )

/*++

Routine Description:

    Empties a hash table containing leasing application identifiers.

Arguments:

    HashTable - list with identifiers to clear out.

Return Value:

    n/a
    
--*/

{
    for(PLEASING_APPLICATION_CONTEXT LeasingApplicationContext : HashTable)
    {
        //
        // Deallocate leasing application identifier.
        //
        LeasingApplicationDestructor(LeasingApplicationContext);
    }

    HashTable.clear();
}

NTSTATUS
DeserializeLeaseRelationshipIdentifierList(
/* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & HashTable,
/* [in] */ PVOID Buffer,
/* [in] */ std::uint32_t Size
)

/*++

Routine Description:

Deserializes the list of identifiers from buffer into the list.

Arguments:

HashTable - list to populate with with identifiers

Buffer - holds the serialized list

Return Value:

n/a

--*/

{
    constexpr auto headerSize = 2 * sizeof(std::uint32_t);
    if (!Buffer || Size < headerSize) return STATUS_INVALID_PARAMETER;
    std::span remaining(static_cast<std::byte const *>(Buffer), Size);
    std::uint32_t bufferSize, elementCount;
    std::memcpy(&bufferSize, remaining.data(), sizeof(std::uint32_t));
    if (bufferSize < headerSize || bufferSize > Size) return STATUS_INVALID_PARAMETER;
    std::memcpy(&elementCount, remaining.data() + sizeof(std::uint32_t), sizeof(std::uint32_t));
    remaining = remaining.first(bufferSize).subspan(headerSize);
    if (elementCount == 0) return STATUS_SUCCESS;

    // The identifier records may not be aligned for either the length or the UTF-16 text.
    auto readIdentifier = [&](WCHAR (&identifier)[opensf::win32::MaxPath + 1])
    {
        std::uint32_t bytes;
        if (remaining.size() < sizeof(bytes)) return false;
        std::memcpy(&bytes, remaining.data(), sizeof(bytes));
        remaining = remaining.subspan(sizeof(bytes));
        if (bytes == 0 || bytes % sizeof(WCHAR) || bytes > sizeof(identifier) || bytes > remaining.size())
            return false;
        std::memcpy(identifier, remaining.data(), bytes);
        remaining = remaining.subspan(bytes);
        return IsValidString(identifier, bytes / sizeof(WCHAR)) != false;
    };

    for (std::uint32_t i = 0; i < elementCount; ++i)
    {
        WCHAR local[opensf::win32::MaxPath + 1], remote[opensf::win32::MaxPath + 1];
        if (!readIdentifier(local) || !readIdentifier(remote)) return STATUS_INVALID_PARAMETER;
        auto relationship = LeaseRelationshipIdentifierConstructor(local, remote);
        if (!relationship) return STATUS_INSUFFICIENT_RESOURCES;
        if (!HashTable.insert(relationship).second)
        {
            LeaseRelationshipIdentifierDestructor(relationship);
            return STATUS_INVALID_PARAMETER;
        }
    }
    return remaining.empty() ? STATUS_SUCCESS : STATUS_INVALID_PARAMETER;
}

NTSTATUS
DeserializeMessageListenEndPoint(
    /* [in] */ PTRANSPORT_LISTEN_ENDPOINT RemoteSocketAddress,
    /* [in] */ PVOID Buffer,
    /* [in] */ std::uint32_t Size
    )
{
    std::byte * Source = NULL;
    std::uint32_t ListenEndPointAddressSize = 0;
    NTSTATUS Status = STATUS_SUCCESS;

    Source = reinterpret_cast<std::byte *>(Buffer);

    //
    // Check incoming string.
    //
    if (!Source || !RemoteSocketAddress || Size <= sizeof(ListenEndpointSuffix)) return STATUS_INVALID_PARAMETER;
    ListenEndPointAddressSize = Size - sizeof(ListenEndpointSuffix);
    if (ListenEndPointAddressSize > sizeof(RemoteSocketAddress->Address) || ListenEndPointAddressSize % sizeof(WCHAR))
    {
        EventWriteLeaseDriverTextTraceError(NULL, L"Deserialize end point fail with invalid address size", Size);
        return STATUS_INVALID_PARAMETER;
    }

    WCHAR address[opensf::lease::MaxAddressLength];
    std::memcpy(address, Source, ListenEndPointAddressSize);
    if (!IsValidString(address, ListenEndPointAddressSize / sizeof(WCHAR)))
    {
        EventWriteLeaseDriverTextTraceError(NULL, L"Deserialize end point fail with invalid address string", ListenEndPointAddressSize);
        return STATUS_INVALID_PARAMETER;
    }

    Status = RtlStringCchCopyW(
        RemoteSocketAddress->Address,
        ListenEndPointAddressSize / sizeof(WCHAR),
        address);

    if (!ktl::status::succeeded(Status))
    {
        EventWriteLeaseDriverTextTraceError(NULL, L"Str copy failed with ", Status);
        return Status;
    }
    ListenEndpointSuffix suffix;
    std::memcpy(&suffix, Source + ListenEndPointAddressSize, sizeof(suffix));
    RemoteSocketAddress->ResolveType = suffix.resolveType;
    RemoteSocketAddress->Port = suffix.port;

    return Status;
}

NTSTATUS
DeserializeMessageExtension(
    /* [in] */ PLEASE_MESSAGE_EXT MessageExtension,
    /* [in] */ PVOID Buffer,
    /* [in] */ std::uint32_t Size
    )
{
    std::uint32_t MsgExtInstanceSize = sizeof(LARGE_INTEGER);
    if (Size < MsgExtInstanceSize)
    {
        EventWriteLeaseDriverTextTraceError(NULL, L"Deserialize message extension failed with invalid buffer size ", Size);
        return STATUS_INVALID_PARAMETER;
    }

    if (!MessageExtension || !Buffer) return LeaseDataError;
    std::memcpy(&MessageExtension->MsgLeaseAgentInstance, Buffer, MsgExtInstanceSize);

    return STATUS_SUCCESS;
}

NTSTATUS
DeserializeLeaseMessage(
    /* [in] */ PLEASE_MESSAGE_HEADER LeaseMessageHeader,
    /* [in] */ PVOID Buffer,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectPendingList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectFailedPendingList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & MonitorFailedPendingList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectPendingAcceptedList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectPendingRejectedList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectFailedAcceptedList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & MonitorFailedAcceptedList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectTerminatePendingList,
    /* [in] */ LEASE_RELATIONSHIP_IDENTIFIER_SET & SubjectTerminateAcceptedList,
    /* [in] */ PTRANSPORT_LISTEN_ENDPOINT RemoteMessageSocketAddress,
    /* [in] */ PTRANSPORT_LISTEN_ENDPOINT RemoteLeaseSocketAddress,
    /* [in] */ PLEASE_MESSAGE_EXT MessageExtension
    )

/*

Routine Description:

    Reads in the message body. Assumes that the message hader has 
    been already validated.

Arguments:

    LeaseMessageHeader - message header describing the message body.

    Buffer - the buffer received.

    BufferSize - buffer size received.

    MessageIdentifier - message identifier to be processed.
    
    MessageType - received message type.
    
    Identifier - remote lease agent identifier.
    
    Duration - lease TTL.

    SubjectPendingList - subject pending list.
    
    SubjectFailedPendingList - subject failed pending list.
    
    MonitorFailedPendingList - monitor failed pending list.

    SubjectPendingAcceptedList - subject pending accepted list.

    SubjectPendingRejectedList - subject pending rejected.
    
    SubjectFailedAcceptedList - subject failed accepted list.
    
    MonitorFailedAcceptedList - monitor failed accepted.

    SubjectTerminatePendingList - subject terminate pending list.
    
    SubjectTerminateAcceptedList - subject teminate accepted list.

Return Value:

   STATUS_SUCCESS if the message body is valid and was processed successfully.
   
*/

{
    NTSTATUS Status = STATUS_SUCCESS;
    PVOID SubjectPendingListStartBuffer = NULL;
    PVOID SubjectFailedPendingListStartBuffer = NULL;
    PVOID MonitorFailedListStartBuffer = NULL;
    PVOID SubjectPendingAcceptedListStartBuffer = NULL;
    PVOID SubjectFailedAcceptedListStartBuffer = NULL;
    PVOID MonitorFailedAcceptedListStartBuffer = NULL;
    PVOID SubjectPendingRejectedListStartBuffer = NULL;
    PVOID SubjectTerminatePendingListStartBuffer = NULL;
    PVOID SubjectTerminateAcceptedListStartBuffer = NULL;

    PVOID MessageListenEndPointStartBuffer = NULL;
    PVOID LeaseListenEndPointStartBuffer = NULL;

    PVOID MessageExtensionStartBuffer = NULL;
    std::uint32_t MessageBodySize = 0;
    std::uint32_t IncomingMessageExtensionSize = 0;

    //
    // Start deserialization.
    //
    SubjectPendingListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->SubjectPendingListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    SubjectFailedPendingListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->SubjectFailedPendingListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    MonitorFailedListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->MonitorFailedPendingListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    SubjectPendingAcceptedListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->SubjectPendingAcceptedListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    SubjectFailedAcceptedListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->SubjectFailedAcceptedListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    MonitorFailedAcceptedListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->MonitorFailedAcceptedListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    SubjectPendingRejectedListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->SubjectPendingRejectedListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    SubjectTerminatePendingListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->SubjectTerminatePendingListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;
    SubjectTerminateAcceptedListStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->SubjectTerminateAcceptedListDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;

    MessageListenEndPointStartBuffer = 
        reinterpret_cast<std::byte *>(Buffer) +
        LeaseMessageHeader->MessageListenEndPointDescriptor.StartOffset - 
        LeaseMessageHeader->MessageHeaderSize;

    MessageBodySize = LeaseMessageHeader->MessageListenEndPointDescriptor.StartOffset
        + LeaseMessageHeader->MessageListenEndPointDescriptor.Size;

    if (IsIndirectLeaseMsg (LeaseMessageHeader->MessageType) &&
        LeaseMessageHeader->LeaseListenEndPointDescriptor.Size != 0 &&
        LeaseMessageHeader->LeaseListenEndPointDescriptor.StartOffset != 0)
    {
        LeaseListenEndPointStartBuffer = 
            reinterpret_cast<std::byte *>(Buffer) +
            LeaseMessageHeader->LeaseListenEndPointDescriptor.StartOffset - 
            LeaseMessageHeader->MessageHeaderSize;

        MessageBodySize = LeaseMessageHeader->LeaseListenEndPointDescriptor.StartOffset
            + LeaseMessageHeader->LeaseListenEndPointDescriptor.Size;
    }

    if (MessageBodySize < LeaseMessageHeader->MessageSize)
    {
        // There is message extension
        MessageExtensionStartBuffer = reinterpret_cast<std::byte *>(Buffer) + MessageBodySize - LeaseMessageHeader->MessageHeaderSize;
        IncomingMessageExtensionSize = LeaseMessageHeader->MessageSize - MessageBodySize;
    }

    //
    // Deserialize subject pending list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        SubjectPendingList,
        SubjectPendingListStartBuffer,
        LeaseMessageHeader->SubjectPendingListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }
    
    //
    // Deserialize subject failed pending list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        SubjectFailedPendingList,
        SubjectFailedPendingListStartBuffer,
        LeaseMessageHeader->SubjectFailedPendingListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }

    //
    // Deserialize monitor failed list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        MonitorFailedPendingList,
        MonitorFailedListStartBuffer,
        LeaseMessageHeader->MonitorFailedPendingListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }
    
    //
    // Deserialize subject pending accepted list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        SubjectPendingAcceptedList,
        SubjectPendingAcceptedListStartBuffer,
        LeaseMessageHeader->SubjectPendingAcceptedListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }

    //
    // Deserialize subject failed accepted list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        SubjectFailedAcceptedList,
        SubjectFailedAcceptedListStartBuffer,
        LeaseMessageHeader->SubjectFailedAcceptedListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }

    //
    // Deserialize monitor failed accepted list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        MonitorFailedAcceptedList,
        MonitorFailedAcceptedListStartBuffer,
        LeaseMessageHeader->MonitorFailedAcceptedListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }

    //
    // Deserialize subject pending rejected list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        SubjectPendingRejectedList,
        SubjectPendingRejectedListStartBuffer,
        LeaseMessageHeader->SubjectPendingRejectedListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }

    //
    // Deserialize subject terminate pending list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        SubjectTerminatePendingList,
        SubjectTerminatePendingListStartBuffer,
        LeaseMessageHeader->SubjectTerminatePendingListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }

    //
    // Deserialize subject terminate accepted list.
    //
    Status = DeserializeLeaseRelationshipIdentifierList(
        SubjectTerminateAcceptedList,
        SubjectTerminateAcceptedListStartBuffer,
        LeaseMessageHeader->SubjectTerminateAcceptedListDescriptor.Size
        );

    if (!ktl::status::succeeded(Status)) {

        goto Error;
    }

    Status = DeserializeMessageListenEndPoint(
        RemoteMessageSocketAddress,
        MessageListenEndPointStartBuffer,
        LeaseMessageHeader->MessageListenEndPointDescriptor.Size);

    if (!ktl::status::succeeded(Status))
    {
        goto Error;
    }

    if (LeaseListenEndPointStartBuffer != NULL)
    {
        Status = DeserializeMessageListenEndPoint(
            RemoteLeaseSocketAddress,
            LeaseListenEndPointStartBuffer,
            LeaseMessageHeader->LeaseListenEndPointDescriptor.Size);

        if (!ktl::status::succeeded(Status))
        {
            EventWriteLeaseDriverTextTraceError(NULL, L"Deserialize Lease EndPoint failed with ", Status);
            goto Error;
        }
    }

    if (MessageExtensionStartBuffer != NULL)
    {
        Status = DeserializeMessageExtension(
            MessageExtension,
            MessageExtensionStartBuffer,
            IncomingMessageExtensionSize);

        if (!ktl::status::succeeded(Status))
        {
            goto Error;
        }
    }

    return Status;

Error:

    //
    // Clear lists.
    //
    ClearRelationshipIdentifierList(SubjectPendingList);
    ClearRelationshipIdentifierList(SubjectFailedPendingList);
    ClearRelationshipIdentifierList(MonitorFailedPendingList);
    ClearRelationshipIdentifierList(SubjectPendingAcceptedList);
    ClearRelationshipIdentifierList(SubjectPendingRejectedList);
    ClearRelationshipIdentifierList(SubjectFailedAcceptedList);
    ClearRelationshipIdentifierList(MonitorFailedAcceptedList);
    ClearRelationshipIdentifierList(SubjectTerminatePendingList);
    ClearRelationshipIdentifierList(SubjectTerminateAcceptedList);

    LeaseListenEndpointDestructor(RemoteMessageSocketAddress);
    LeaseListenEndpointDestructor(RemoteLeaseSocketAddress);

    MessageExtensionDestructor(MessageExtension);

    return Status;
}

const LPWSTR GetTimer(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PKTIMER Timer
    )
    
/*++

Routine Description:

    Returns readable lease timer name.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent.

    Timer - timer in the lease context of the remote lease agent.

Return Value:

    Stringyfied timer.

--*/

{
    LPWSTR TimerString = L"";

    if (Timer == &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimer) {

        TimerString = L"Renew/Arbitrate";
        
    } else if (Timer == &RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectTimer) {

        TimerString = L"Subject Expired";

    } else if (Timer == &RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorTimer) {

        TimerString = L"Monitor Expired";

    } else if (Timer == &RemoteLeaseAgentContext->LeaseRelationshipContext->PreArbitrationSubjectTimer) {

        TimerString = L"Pre Arbitration Subject Timer";

    } else if (Timer == &RemoteLeaseAgentContext->LeaseRelationshipContext->PreArbitrationMonitorTimer) {

        TimerString = L"Pre Arbitration Monitor Timer";

    }
    else if (Timer == &RemoteLeaseAgentContext->LeaseRelationshipContext->PostArbitrationTimer) {

        TimerString = L"Post Arbitration";
        
    }
    else if (Timer == &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimer) {

        TimerString = L"Ping Retry";

    }
    else {

        LAssert(false);
    }

    return TimerString;
}

VOID
EnqueueTimer(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PKTIMER Timer,
    /* [in] */ LARGE_INTEGER ExpireTime,
    /* [in] */ PKDPC TimerDpc
    )
    
/*++

Routine Description:

    Enqueues a timer for execution.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent context.
    
    Timer - timer to enqueue.

    ExpireTime - expiration for this timer.

    TimerDpc - timer routine.

Return Value:

    n/a

--*/

{
    bool SetTimer = false;
    LARGE_INTEGER Now;
    LARGE_INTEGER TTL;
    //
    // Increment the reference count of the remote lease agent.
    //
    AddRef(RemoteLeaseAgentContext);

    //
    // Enqueue the timer.
    //
    GetCurrentTime(&Now);
    if (IS_LARGE_INTEGER_GREATER_THAN_OR_EQUAL_LARGE_INTEGER(ExpireTime, Now))
    {
        LARGE_INTEGER_SUBTRACT_LARGE_INTEGER_AND_ASSIGN(TTL, Now, ExpireTime);
    }
    else
    {
        TTL.QuadPart = 0;
    }

    GetLeaseTimerQueue().Enqueue(*Timer, TimeSpan::FromTicks(-TTL.QuadPart));

    EventWriteLeaseRelationEnqueue1(
        NULL,
        GetTimer(RemoteLeaseAgentContext, Timer),
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        TTL.QuadPart,
        ExpireTime.QuadPart
        );
}

VOID
DequeueTimer(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PKTIMER Timer
    )
    
/*++

Routine Description:

    Dequeues a timer from execution.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent context.
    
    Timer - timer to dequeue.

Return Value:

    n/a

--*/

{
    if (GetLeaseTimerQueue().Dequeue(*Timer))
    {
        //
        // Since the timer is not executing, then the ref count has to be adjusted.
        //
        Release(RemoteLeaseAgentContext);
        EventWriteLeaseRelationEnqueue2(
            NULL,
            GetTimer(RemoteLeaseAgentContext, Timer),
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart
            );
    }
}

VOID
ArmTimer(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PKTIMER Timer,
    /* [in] */ LARGE_INTEGER ExpireTime,
    /* [in] */ PKDPC TimerDpc
    )
    
/*++

Routine Description:

    Dequeues/Cancels a timer and then re-enqueues it.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent context.
    
    Timer - timer to dequeue/enqueue.

    ExpireTime - expiration for this timer.

    TimerDpc - timer routine.

Return Value:

    n/a

--*/

{
    //
    // Attempt to dequeue the timer.
    //
    DequeueTimer(RemoteLeaseAgentContext, Timer);

    //
    // Enqueue timer.
    //
    EnqueueTimer(RemoteLeaseAgentContext, Timer, ExpireTime, TimerDpc);
}

VOID StartUnregisterApplication(
    /* [in] */ PLEASING_APPLICATION_CONTEXT LeasingApplicationContext,
    /* [in] */ std::int32_t TTLInMilliseconds
)
/*++

Routine Description:

    Complete delayed IO request when enqueue the unregister timer.

Parameters Description:

    LeasingApplicationContext - leasing application to be unregistered

Return Value:

    n/a

--*/
{
    //
    // Complete delayed IO request
    // To the user mode, this leasing application does not exist any more
    //

    if (NULL != LeasingApplicationContext->DelayedRequest) {

        //
        // Need to complete the delayed request.
        //
        DelayedRequestCompletion(
            LeasingApplicationContext,
            LEASING_APPLICATION_NONE,
            NULL,
            LeasingApplicationContext->Instance,
            NULL,
            -1,
            -1,
            NULL,
            0,
            0,
            STATUS_SUCCESS,
            true,
            0,
            NULL,
            NULL,
            0,
            0,
            0,
            0
            );
    }

    ArmUnregisterTimer(
        LeasingApplicationContext,
        TTLInMilliseconds
        );
}

VOID EnqueueUnregisterTimer(
    /* [in] */ PLEASING_APPLICATION_CONTEXT LeasingApplicationContext,
    /* [in] */ std::int32_t TTLInMilliseconds
    )
    
/*++

Routine Description:

    Enqueues a timer for unregister a leasing application.

Parameters Description:

    LeasingApplicationContext - leasing application to be unregistered

    TTL - Time to live in milliseconds.

Return Value:

    n/a

--*/

{
    bool SetTimerRet = false;
    LARGE_INTEGER TimerTTL;

    if (opensf::lease::MaxLong == TTLInMilliseconds || TTLInMilliseconds <= 0)
        TimerTTL.QuadPart = 0;
    else
        TimerTTL.QuadPart = -(TTLInMilliseconds * Common::TimeSpan::TicksPerMillisecond);

    EventWriteUnregisterTimerEnqueue(
        NULL,
        LeasingApplicationContext->LeasingApplicationIdentifier,
        TTLInMilliseconds,
        SetTimerRet,
        TimerTTL.QuadPart
        );

    GetLeaseTimerQueue().Enqueue(LeasingApplicationContext->UnregisterTimer, TimeSpan::FromTicks(-TimerTTL.QuadPart));
}

VOID
DequeueUnregisterTimer(
    /* [in] */ PLEASING_APPLICATION_CONTEXT LeasingApplicationContext
    )
    
/*++

Routine Description:

    Dequeues a timer for unregister a leasing application.

Parameters Description:

    LeasingApplicationContext - leasing application to be unregistered.

Return Value:

    n/a

--*/

{
    //
    // Enqueue the timer.
    //
    GetLeaseTimerQueue().Dequeue(LeasingApplicationContext->UnregisterTimer);
    EventWriteCancelUnregisterTimer(
        NULL,
        LeasingApplicationContext->LeasingApplicationIdentifier);
}

VOID ArmUnregisterTimer(
    /* [in] */ PLEASING_APPLICATION_CONTEXT LeasingApplicationContext,
    /* [in] */ std::int32_t TTLInMilliseconds
    )
    
/*++

Routine Description:

    Dequeues/Cancels a unregister timer and then re-enqueues it.

Parameters Description:

    LeasingApplicationContext - leasing application to be unregistered

    TTL - Time to live in milliseconds.

Return Value:

    n/a

--*/

{
    //
    // Application timer should only enqueue once .
    //
    LAssert(false == LeasingApplicationContext->IsBeingUnregistered);

    LeasingApplicationContext->IsBeingUnregistered = true;
    //
    // Enqueue timer.
    //
    EnqueueUnregisterTimer(LeasingApplicationContext, TTLInMilliseconds);
}

VOID
EnqueueDelayedLeaseFailureTimer(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext,
    /* [in] */ std::int32_t TTLInMilliseconds
    )
/*++
Routine Description:
    Enqueues a timer for lease failure and sending failed termination to neighbors.
--*/
{
    bool SetTimerRet = false;
    LARGE_INTEGER TimerTTL;
    if (opensf::lease::MaxLong == TTLInMilliseconds || TTLInMilliseconds <= 0)
        TimerTTL.QuadPart = 0;
    else
        TimerTTL.QuadPart = -(TTLInMilliseconds * Common::TimeSpan::TicksPerMillisecond);

    GetLeaseTimerQueue().Enqueue(LeaseAgentContext->DelayedLeaseFailureTimer, TimeSpan::FromTicks(-TimerTTL.QuadPart));

    EventWriteDelayTimerEnqueue(
        NULL,
        TransportIdentifier(LeaseAgentContext->Transport),
        LeaseAgentContext->Instance.QuadPart,
        TTLInMilliseconds,
        SetTimerRet,
        TimerTTL.QuadPart
        );

    LAssert(!SetTimerRet);
}

VOID
ArmDelayedLeaseFailureTimer(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext,
    /* [in] */ std::int32_t TTLInMilliseconds
    )
{
    // Lease agent delay timer should only enqueue once .
    //
    LAssert(false == LeaseAgentContext->IsInDelayTimer);

    LeaseAgentContext->IsInDelayTimer = true;

    // Enqueue timer.
    //
    EnqueueDelayedLeaseFailureTimer(LeaseAgentContext, TTLInMilliseconds);
}

VOID
DequeueDelayedLeaseFailureTimer(
/* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext
)
/*++
Routine Description:
Dequeues delay lease failure timer.
--*/
{
    bool CancelTimer = false;
    //
    // dequeue the timer.
    //
    GetLeaseTimerQueue().Dequeue(LeaseAgentContext->DelayedLeaseFailureTimer);

    EventWriteDelayTimer(
        NULL,
        L" cancelled ",
        TransportIdentifier(LeaseAgentContext->Transport),
        LeaseAgentContext->Instance.QuadPart
        );

}

VOID
SetSubjectExpireTime(
    /* [in] */ PLEASE_RELATIONSHIP_CONTEXT LeaseRelationshipContext,
    /* [in] */ LARGE_INTEGER Expiration,
    /* [in] */ std::int32_t LeaseSuspendDuration,
    /* [in] */ std::int32_t ArbitrationDuration
   )
    
/*++

Routine Description:

    Sets the subject expiration timer of a lease relationship.

Parameters Description:

    LeaseRelationshipContext - lease relationship containing the subject.

    Duration - duration until expiration in milliseconds.

Return Value:

    n/a

--*/

{
    //
    // Set subject fail time.
    //
    LARGE_INTEGER Now;
    if (INT64_MAX != Expiration.QuadPart) {

        //
        // Set the subject expire time.
        //
        LeaseRelationshipContext->SubjectExpireTime = Expiration;

        //
        // Set subject fail time and subject suspend time.
        //
        LeaseRelationshipContext->SubjectFailTime = LeaseRelationshipContext->SubjectExpireTime;
        LeaseRelationshipContext->SubjectSuspendTime = LeaseRelationshipContext->SubjectExpireTime;

        GetCurrentTime(&Now);
        EventWriteSetSubjectExpiration(
            NULL, 
            LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            GetLeaseState(LeaseRelationshipContext->SubjectState),
            static_cast<std::int32_t>((LeaseRelationshipContext->SubjectExpireTime.QuadPart - Now.QuadPart) /
                Common::TimeSpan::TicksPerMillisecond),
            LeaseRelationshipContext->SubjectFailTime.QuadPart);

        //
        // Adjust subject fail time and subject suspend time. This applies to both one-way lease and two-way lease.
        //
        LARGE_INTEGER_ADD_INTEGER(
            LeaseRelationshipContext->SubjectFailTime,
            (ArbitrationDuration * Common::TimeSpan::TicksPerMillisecond)
            );
        LARGE_INTEGER_ADD_INTEGER(
            LeaseRelationshipContext->SubjectSuspendTime,
                (LeaseSuspendDuration * Common::TimeSpan::TicksPerMillisecond)
            );
    } else {

        EventWriteClearSubjectExpiration(
            NULL,
            LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            GetLeaseState(LeaseRelationshipContext->SubjectState));

        LeaseRelationshipContext->SubjectExpireTime.QuadPart = INT64_MAX;
        LeaseRelationshipContext->SubjectFailTime.QuadPart = INT64_MAX;
        LeaseRelationshipContext->SubjectSuspendTime.QuadPart = INT64_MAX;
    }
}

VOID
SetRenewTimer(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ BOOLEAN ByRenewTimerDPC,
    /* [in] */ std::int32_t RenewDuration
    )
    
/*++

Routine Description:

    Sets the renew expiration timer of a lease relationship.

Parameters Description:

    RemoteLeaseAgentContext - remote lease agent with lease relationship to renew.

Return Value:

    n/a

--*/

{
    LARGE_INTEGER RenewTime;
    LARGE_INTEGER RemainingTime;

    LARGE_INTEGER Now;
    LARGE_INTEGER RenewRetryInterval;
    LARGE_INTEGER RenewTimeTemp;
    LARGE_INTEGER RenewRetryTotal;

    std::int32_t RetryCount;
    std::int32_t RetryBegin;
    std::int32_t Duration;
    std::int32_t RemainDuration;

    LAssert(
        LEASE_STATE_ACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState &&
        LEASE_STATE_ACTIVE >= RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState
        );

    //
    // Take the system time.
    //
    GetCurrentTime(&Now);

    //
    // Compute remaining time.
    //
    LARGE_INTEGER_SUBTRACT_LARGE_INTEGER_AND_ASSIGN(
        RemainingTime, 
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime, 
        Now
        );

    // Compute renew interval based on the numberOfRetry config passed from user mode.
    //

    RetryCount = RemoteLeaseAgentContext->LeaseAgentContext->LeaseRetryCount;
    RetryBegin = RemoteLeaseAgentContext->LeaseAgentContext->LeaseRenewBeginRatio;

    Duration = (RenewDuration != 0) ? RenewDuration : RemoteLeaseAgentContext->LeaseRelationshipContext->Duration;
    RemainDuration = Duration - Duration / RetryBegin;
    RenewRetryInterval.QuadPart = RemainDuration * Common::TimeSpan::TicksPerMillisecond / RetryCount;

    // if it is renew retry, the RenewTimer DPC would start the indirect lease process
    RemoteLeaseAgentContext->LeaseRelationshipContext->IsRenewRetry = ByRenewTimerDPC;

    // If this is the first renew, reset the counter
    if (RemoteLeaseAgentContext->LeaseRelationshipContext->IsRenewRetry == false)
    {
        RemoteLeaseAgentContext->LeaseRelationshipContext->RenewRetryCount = 0;
    }

    //
    // Do we have enough time to send another renew request?
    //
    if (IS_LARGE_INTEGER_GREATER_THAN_OR_EQUAL_LARGE_INTEGER(RemainingTime, RenewRetryInterval))
    {
        RenewTimeTemp.QuadPart = 
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime.QuadPart -
            RemainDuration * Common::TimeSpan::TicksPerMillisecond;

        if (RemoteLeaseAgentContext->LeaseRelationshipContext->IsRenewRetry == true)
        {
            RemoteLeaseAgentContext->LeaseRelationshipContext->RenewRetryCount++;
            // RenewRetryTotal = RenewRetryInterval * RenewRetryCount
            RenewRetryTotal.QuadPart = RenewRetryInterval.QuadPart * RemoteLeaseAgentContext->LeaseRelationshipContext->RenewRetryCount;
            LARGE_INTEGER_ADD_LARGE_INTEGER_AND_ASSIGN(
                RenewTimeTemp, 
                RenewTimeTemp, 
                RenewRetryTotal);
        }

        RenewTime = RenewTimeTemp;
    }
    else
    {
        //
        // No need to fire this timer.  The subject timer will fire when lease expires.
        //
        if (LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        {
            return;
        }

        //
        // Fire the timer when the lease expires. The subject timer won't fire.
        //
        RenewTime = RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime;
    }

    //
    // Enqueue the renew timer.
    //
    ArmTimer(
        RemoteLeaseAgentContext,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimer,
        RenewTime,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimerDpc
        );
}

VOID 
EstablishLease(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )
/*++
    Establishes a new lease relationship with a remote application.
--*/
{
    PVOID LeaseMessage = NULL;
    std::uint32_t LeaseMessageSize = 0;
    LARGE_INTEGER Expiration;
    std::int32_t Duration;
    std::int32_t LeaseSuspendDuration;
    std::int32_t ArbitrationDuration;

    NTSTATUS status;

    LARGE_INTEGER OutgoingMsgId;
    OutgoingMsgId.QuadPart = 0;

    LAssert(
        LEASE_STATE_EXPIRED >= RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState &&
        LEASE_STATE_EXPIRED >= RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState);

    GetDurationsForRequest(
        RemoteLeaseAgentContext,
        &Duration,
        &LeaseSuspendDuration,
        &ArbitrationDuration,
        false);

    LAssert(Duration > 0 && Duration != DURATION_MAX_VALUE);

    GetCurrentTime(&Expiration);
    Expiration.QuadPart += Duration * Common::TimeSpan::TicksPerMillisecond;
    //
    // Check if this is the first lease relationship. If not, just send the lease request message.
    //
    if (LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState)
    {
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_ACTIVE;

        //
        // Set the subject identifier.
        //
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier = GetInstance();

        //
        // Set the lease relationship duration.
        //

        SetLeaseRelationshipDuration(
            RemoteLeaseAgentContext,
            Duration,
            LeaseSuspendDuration,
            ArbitrationDuration
            );

        //
        // Set the subject timer expiration time.
        //
        SetSubjectExpireTime(
            RemoteLeaseAgentContext->LeaseRelationshipContext,
            Expiration,
            LeaseSuspendDuration,
            ArbitrationDuration
            );

        //
        // Set subject timer, if necessary.
        //
        if (LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        {
            ArmTimer(
                RemoteLeaseAgentContext,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectTimer,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectTimerDpc
                );
        }
        
        //
        // Set the renew timer.
        //
        SetRenewTimer(RemoteLeaseAgentContext, false, 0);
    }
    LEASE_RELATIONSHIP_IDENTIFIER_SET emptySet;
    //
    // Create lease establish request message.
    //
    SerializeLeaseMessage(
        RemoteLeaseAgentContext,
        LEASE_REQUEST,
        RemoteLeaseAgentContext->SubjectEstablishPendingHashTable,
        RemoteLeaseAgentContext->SubjectFailedPendingHashTable,
        RemoteLeaseAgentContext->MonitorFailedPendingHashTable,
emptySet,
emptySet,
emptySet,
emptySet,
        RemoteLeaseAgentContext->SubjectTerminatePendingHashTable,
emptySet,
        Duration,
        Expiration,
        LeaseSuspendDuration,
        ArbitrationDuration,
        false,
        &LeaseMessage,
        &LeaseMessageSize
        );

    if (NULL != LeaseMessage) 
    {
        OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) LeaseMessage)->MessageIdentifier.QuadPart;
    }

    EventWriteLeaseRelationSendingLease(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        GetMessageType(LEASE_REQUEST),
        OutgoingMsgId.QuadPart
        );

    //
    // If we could not allocate the message, the subject relationship is still
    // considered to be active from this point on.
    //
    if (NULL != LeaseMessage) {

        if (RemoteLeaseAgentContext->PartnerTarget == NULL) 
        {
            TransportResolveTarget(
                RemoteLeaseAgentContext->LeaseAgentContext->Transport, 
                &RemoteLeaseAgentContext->RemoteSocketAddress, 
                RemoteLeaseAgentContext->PartnerTarget);
        }

        //
        // Send the lease establish request.
        //
        AddRef(RemoteLeaseAgentContext);

        status = TransportSendBufferNotification(
            RemoteLeaseAgentContext->PartnerTarget,
            LeaseMessage,
            LeaseMessageSize,
            MarkLeaseRelationshipSent,
            RemoteLeaseAgentContext
            );

        if (!ktl::status::succeeded(status))
        {
            Release(RemoteLeaseAgentContext);
        }
    }
}

VOID 
EstablishLeaseSendPingRequestMessage(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Send ping message before establishing a new lease relationship with a remote application.

Arguments:

    RemoteLeaseAgentContext - remote lease agent used to establish the lease with.

Return Value:

    n/a

--*/

{
    LARGE_INTEGER Now;

    if (true == IsRemoteLeaseAgentInPing(RemoteLeaseAgentContext))
    {
        //
        // ping was already started
        //
        EventWritePingProcessAlreadyStarted(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart
            );

        return;
    }

    RemoteLeaseAgentContext->InPing = true;

    GetCurrentTime(&Now);

    //
    // Create and send ping request message.
    //
    ArmTimer(
        RemoteLeaseAgentContext,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimer,
        Now,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimerDpc
        );
}

VOID 
SendPingRequestMessage(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Create and send ping message.

Arguments:

    RemoteLeaseAgentContext - remote lease agent used to establish the lease with.

Return Value:

    n/a

--*/

{
    PVOID PingMessage = NULL;
    std::uint32_t PingMessageSize = 0;

    LARGE_INTEGER OutgoingMsgId;
    OutgoingMsgId.QuadPart = 0;
    LEASE_RELATIONSHIP_IDENTIFIER_SET emptySet;
    //
    // Create ping request message.
    //
    SerializeLeaseMessage(
        RemoteLeaseAgentContext,
        PING_REQUEST,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
        0,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime,
        0,
        0,
        false,
        &PingMessage,
        &PingMessageSize
        );

    if (NULL != PingMessage) 
    {
        OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) PingMessage)->MessageIdentifier.QuadPart;
    }

    EventWriteLeaseRelationSendingLease(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        GetMessageType(PING_REQUEST),
        OutgoingMsgId.QuadPart
        );

    //
    // if could not allocate ping message due to low resource
    // retry when renew timer fires
    //
    if (NULL != PingMessage)
    {
        if (RemoteLeaseAgentContext->PartnerTarget == NULL) 
        {
            TransportResolveTarget(
                RemoteLeaseAgentContext->LeaseAgentContext->Transport, 
                &RemoteLeaseAgentContext->RemoteSocketAddress, 
                RemoteLeaseAgentContext->PartnerTarget);
        }

        //
        // Send the ping request.
        //
        TransportSendBuffer(
            RemoteLeaseAgentContext->PartnerTarget,
            PingMessage,
            PingMessageSize
            );

        //
        // Set the Ping request time
        //
        if (IS_LARGE_INTEGER_EQUAL_TO_INTEGER(RemoteLeaseAgentContext->PingSendTime, 0))
        {
            GetCurrentTime(&RemoteLeaseAgentContext->PingSendTime);
        }
    }
}


VOID
SendPingResponseMessage(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )

/*++

Routine Description:

    Send ping response back once receive a ping request.

--*/

{

    PVOID PingResponse = NULL;
    std::uint32_t PingResponseSize = 0;

    LARGE_INTEGER Expiration;
    LARGE_INTEGER OutgoingMsgId;
    Expiration.QuadPart = 0;
    OutgoingMsgId.QuadPart = 0;

    //
    // send back the PING response
    //
    LEASE_RELATIONSHIP_IDENTIFIER_SET emptySet;

    SerializeLeaseMessage(
        RemoteLeaseAgentContext,
        PING_RESPONSE,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
            emptySet,
        0,
        Expiration,
        0,
        0,
        false,
        &PingResponse,
        &PingResponseSize
        );

    if (NULL != PingResponse) 
    {
        OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) PingResponse)->MessageIdentifier.QuadPart;
    }

    EventWriteLeaseRelationSendingLease(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        GetMessageType(PING_RESPONSE),
        OutgoingMsgId.QuadPart
        );

    //
    // if could not allocate ping response due to low resource
    // the ping request will retry after ping interval on sending side
    //
    if (NULL != PingResponse)
    {
        if (RemoteLeaseAgentContext->PartnerTarget == NULL) 
        {
            TransportResolveTarget(
                RemoteLeaseAgentContext->LeaseAgentContext->Transport, 
                &RemoteLeaseAgentContext->RemoteSocketAddress, 
                RemoteLeaseAgentContext->PartnerTarget);
        }

        //
        // Send the ping response.
        //
        TransportSendBuffer(
            RemoteLeaseAgentContext->PartnerTarget,
            PingResponse,
            PingResponseSize
            );
        
        //
        // Set the Ping response time
        //
        if (IS_LARGE_INTEGER_EQUAL_TO_INTEGER(RemoteLeaseAgentContext->PingSendTime, 0))
        {
            GetCurrentTime(&RemoteLeaseAgentContext->PingSendTime);
        }
    }

}

VOID
AbortPingProcess(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )
{
    LARGE_INTEGER SubjectExpiration;

    RemoteLeaseAgentContext->InPing = false;

    DequeueTimer(
        RemoteLeaseAgentContext,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectTimer
        );

    //
    // Set the subject expire time back to default MaxLongLong.
    // The lease is not established, the GetTTL would report wrong value without this.
    //
    SubjectExpiration.QuadPart = INT64_MAX;

    SetSubjectExpireTime(
        RemoteLeaseAgentContext->LeaseRelationshipContext,
        SubjectExpiration,
        DURATION_MAX_VALUE,
        DURATION_MAX_VALUE
        );

    //
    // Attempt to dequeue the retry timer.
    //
    DequeueTimer(RemoteLeaseAgentContext, &RemoteLeaseAgentContext->LeaseRelationshipContext->PingRetryTimer);
}

VOID 
EstablishReverseLease(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier
    )

/*++

Routine Description:

    Establishes the reverse lease relationship upon receiving a lease request

    1. This routine is an optimization and no error status is returned;
    2. If anything goes wrong in the process, it will jump to the end for clean-up.
    3. The lease will be established later through user mode request.

Arguments:

    RemoteLeaseAgentContext - remote lease agent used to establish the lease with.

Return Value:

    n/a

--*/

{

    PLEASE_RELATIONSHIP_IDENTIFIER ExistentInSubjectList = NULL;
    PLEASE_RELATIONSHIP_IDENTIFIER ExistentInSubjectPendingList = NULL;

    // LeaseRelationship for subject list is passed in as argument
    PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifierPending = NULL;

    PVOID IterLeasingApplication = NULL;
    PLEASING_APPLICATION_CONTEXT LeasingApplicationContext = NULL;
    LEASING_APPLICATION_CONTEXT_SET::iterator it;
    //
    // The reverse lease effort is done when receive a lease request
    // Monitor would just be set to Active and there should be no subject timer in queue
    //

    if (IsRemoteLeaseAgentSuspended(RemoteLeaseAgentContext))
    {
        EventWriteReverseLeaseEstablishRLASuspended(
            NULL,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart
            ); 

        goto End;
    }

    AbortPingProcess(RemoteLeaseAgentContext);

    //
    // Check that the lease relationship identifier is not in the subject list,
    // or the subject establish pending list, or the subject pending failed list.
    // The reverse lease establish is an optimization and we don't want to interfere
    // with current establishing/established/terminating operations
    //

    if(RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.end() != RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.find(LeaseRelationshipIdentifier))
    {
        // identifier is in the establish pending list
        // but the subject state is Inactive, still in Ping phase
        // Establish the lease immediately without adding the ID to the list

        EstablishLease( RemoteLeaseAgentContext );

        //
        // Jump to end to destruct the LeaseRelationshipIdentifier to avoid a leak
        //
        goto End;
    }
    else if (RemoteLeaseAgentContext->SubjectHashTable.end() != RemoteLeaseAgentContext->SubjectHashTable.find(LeaseRelationshipIdentifier)
            ||
        RemoteLeaseAgentContext->SubjectFailedPendingHashTable.end() != RemoteLeaseAgentContext->SubjectFailedPendingHashTable.find(LeaseRelationshipIdentifier)
            ||
        RemoteLeaseAgentContext->SubjectTerminatePendingHashTable.end() != RemoteLeaseAgentContext->SubjectTerminatePendingHashTable.find(LeaseRelationshipIdentifier)
        )
    {

        EventWriteLeaseRelationExistInReverseLeaseEstablish(
            NULL,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart
            );

        goto End;
    }

    //
    // Add the lease relationship identifier to the subject list and 
    // subject pending list of remote lease agent.
    //
Invariant(LeaseRelationshipIdentifier);
    RemoteLeaseAgentContext->SubjectHashTable.insert(LeaseRelationshipIdentifier);
    ExistentInSubjectList=LeaseRelationshipIdentifier;
    //
    // Check insert result.
    //
    if (NULL == ExistentInSubjectList)
    {
        EventWriteRegisterLRIDSubListFail(
            NULL,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart
            );

        goto End;

    }
    else
    {
        //
        // Add the lease identifier to the subject pending list of the remote lease agent.
        //
        LeaseRelationshipIdentifierPending = LeaseRelationshipIdentifierConstructor(
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier
            );

        if (NULL == LeaseRelationshipIdentifierPending)
        {

            goto End;

        }
        RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.insert(LeaseRelationshipIdentifierPending);
        ExistentInSubjectPendingList = LeaseRelationshipIdentifierPending;

        if (NULL == ExistentInSubjectPendingList)
        {

            EventWriteRegisterLRIDSubPendingListFail(
                NULL,
                LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
                LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart
                );

            goto End;

        }
        else
        {

            EventWriteLeaseRelationRegisteredRemoteLA(
                NULL,
                LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
                LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart
                );
        }
    }


    //
    // Retrieve the leasing application.
    //
    it = RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable
            .find(LeaseRelationshipIdentifier->LeasingApplicationContext);

    if (it != RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable.end())
    {
        //
        // Retrieve lease relationship identifier from the subject pending list.
        //
        LeasingApplicationContext = *it;

    }

    if (NULL == LeasingApplicationContext)
    {
        EventWriteLeasingAppNotRegisteredInReverseLease(
            NULL,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            TransportIdentifier(RemoteLeaseAgentContext->LeaseAgentContext->Transport),
            RemoteLeaseAgentContext->LeaseAgentContext->Instance.QuadPart
            );

        goto End;

    }

    EventWriteEstReverseLeaseRelationOnRemote(
        NULL,
        LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
        LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
        GetConfigLeaseDuration(RemoteLeaseAgentContext),
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->RemoteLeaseAgentInstance.QuadPart
        );

    //
    // Establish new lease relationship.
    //
    EstablishLease( RemoteLeaseAgentContext );

    return;

End:

    if (ExistentInSubjectList != NULL)
    {
        //
        // Remove lease identifier from subject list.
        //
        RemoteLeaseAgentContext->SubjectHashTable.erase(RemoteLeaseAgentContext->SubjectHashTable.find(LeaseRelationshipIdentifier));
    }

    if (LeaseRelationshipIdentifierPending != NULL)
    {
        if (ExistentInSubjectPendingList != NULL)
        {
            //
            // Remove lease identifier from subject list.
            //
            RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.erase(LeaseRelationshipIdentifier);
        }

        LeaseRelationshipIdentifierDestructor(LeaseRelationshipIdentifierPending);
    }

    LeaseRelationshipIdentifierDestructor(LeaseRelationshipIdentifier);

}


NTSTATUS 
TerminateMonitorLease(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier
    )

/*++

Routine Description:

    Terminates an existent lease relationship with a remote application.

Arguments:

    RemoteLeaseAgentContext - remote lease agent.

    LeaseRelationshipIdentifier - lease relationship identifier.

Return Value:

    n/a

--*/

{
    NTSTATUS Status = STATUS_SUCCESS;
    PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifierExistent = NULL;

    //
    // Move the lease relationship identifier from the monitor list
    // to the monitor failed pending list.
    //
    RemoteLeaseAgentContext->MonitorFailedPendingHashTable.insert(LeaseRelationshipIdentifier);
    LeaseRelationshipIdentifierExistent = LeaseRelationshipIdentifier;
    //
    // Check insert result.
    //
    if (NULL == LeaseRelationshipIdentifierExistent) {

        EventWriteLeaseRelationTerminateFail1(
            NULL,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart
            );

        //
        // Terminating lease agent due to insufficient resources.
        // This should be very rare occurence (could not allocate 4 bytes).
        //
        SetLeaseAgentFailed(RemoteLeaseAgentContext->LeaseAgentContext);

        Status = STATUS_INSUFFICIENT_RESOURCES;
                
    } else {
    
        //
        // There should be only one copy of this element in this hash table.
        //
        EventWriteTerminateSubLeaseMonitorFailed(
            NULL,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart
            );
        //
        // Remove the lease relationship identifier from the subject list.
        //
        RemoteLeaseAgentContext->MonitorHashTable.erase(RemoteLeaseAgentContext->MonitorHashTable.find(LeaseRelationshipIdentifier));
    }

    return Status;
}

VOID
TerminateSubjectLeaseSendMessage(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ BOOLEAN IsTwoWayTermination
    )

/*++

Routine Description:

    Send a termination or renew message after the subject related list are updated.

Arguments:

    RemoteLeaseAgentContext - remote lease agent.

Return Value:

    n/a

--*/

{
    bool LastRequest = false;
    LARGE_INTEGER Expiration;
    PVOID LeaseMessage = NULL;
    std::uint32_t LeaseMessageSize = 0;

    NTSTATUS status;

    LARGE_INTEGER OutgoingMsgId;
    OutgoingMsgId.QuadPart = 0;

    if (LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState)
    {
        if (true == IsRemoteLeaseAgentInPing(RemoteLeaseAgentContext))
        {
            //
            // if the RLA is still in the ping phase, don't send out the term message
            //
            EventWriteSendingTerminationSkippedInPing(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
                ); 

            //
            // The lease is terminated before the ping is finished, abort the ping immediately
            //
            SetRemoteLeaseAgentFailed(RemoteLeaseAgentContext);
        }
        else
        {
            EventWriteSendingTerminationSkippedSubjectInactive(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
                RemoteLeaseAgentContext->InPing
                );

            AbortPingProcess(RemoteLeaseAgentContext);
        }

        return;
    }

    //
    // Check to see if we still have subjects left.
    //
    LastRequest = RemoteLeaseAgentContext->SubjectHashTable.empty();
    if (LastRequest) {

        //
        // Set the remote lease agent state to terminated.
        // When the termination ack comes back, then we can enable it again.
        //
        LAssert(OPEN == RemoteLeaseAgentContext->State || SUSPENDED == RemoteLeaseAgentContext->State);
        if (OPEN == RemoteLeaseAgentContext->State)
        {
            SetRemoteLeaseAgentState(RemoteLeaseAgentContext, SUSPENDED);
        }

        if (true == IsTwoWayTermination)
        {
            RemoteLeaseAgentContext->IsInTwoWayTermination = true;
        }
    }

    if (LastRequest)
    {
        Expiration.QuadPart = INT64_MAX;
    }
    else
    {
        GetCurrentTime(&Expiration);
        Expiration.QuadPart += RemoteLeaseAgentContext->LeaseRelationshipContext->Duration * Common::TimeSpan::TicksPerMillisecond;
    }
    LEASE_RELATIONSHIP_IDENTIFIER_SET emptySet;
    //
    // Create lease request message.
    //
    SerializeLeaseMessage(
        RemoteLeaseAgentContext,
        LEASE_REQUEST,
        RemoteLeaseAgentContext->SubjectEstablishPendingHashTable,
        RemoteLeaseAgentContext->SubjectFailedPendingHashTable,
        RemoteLeaseAgentContext->MonitorFailedPendingHashTable,
emptySet,
emptySet,
emptySet,
emptySet,
        RemoteLeaseAgentContext->SubjectTerminatePendingHashTable,
emptySet,
        LastRequest ? DURATION_MAX_VALUE : RemoteLeaseAgentContext->LeaseRelationshipContext->Duration,
        Expiration,
        LastRequest ? DURATION_MAX_VALUE : RemoteLeaseAgentContext->LeaseRelationshipContext->LeaseSuspendDuration,
        LastRequest ? DURATION_MAX_VALUE : RemoteLeaseAgentContext->LeaseRelationshipContext->ArbitrationDuration,
        IsTwoWayTermination,
        &LeaseMessage,
        &LeaseMessageSize
        );

    if (NULL != LeaseMessage) 
    {
        OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) LeaseMessage)->MessageIdentifier.QuadPart;
    }

    if (LastRequest)
    {
        EventWriteLeaseRelationSendingTermination(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
            GetMessageType(LEASE_REQUEST),
            OutgoingMsgId.QuadPart
            ); 
    }
    else
    {
        EventWriteLeaseRelationSendingLease(
            NULL,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
            RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
            GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
            GetMessageType(LEASE_REQUEST),
            OutgoingMsgId.QuadPart
            ); 
    }

    if (NULL != LeaseMessage) {
        
        //
        // Initiate lease termination request.
        //
        AddRef(RemoteLeaseAgentContext);

        status = TransportSendBufferNotification(
            RemoteLeaseAgentContext->PartnerTarget,
            LeaseMessage,
            LeaseMessageSize,
            MarkLeaseRelationshipSent,
            RemoteLeaseAgentContext
            );

        if (!ktl::status::succeeded(status))
        {
            Release(RemoteLeaseAgentContext);
        }
    }
}

NTSTATUS 
TerminateSubjectLease(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier,
    /* [in] */ BOOLEAN IsSubjectFailed
    )

/*++

Routine Description:

    Terminates an existent lease relationship with a remote application.

Arguments:

    RemoteLeaseAgentContext - remote lease agent.

    LeaseRelationshipIdentifier - lease relationship identifier.

    IsSubjectFailed - specifies whether the subject has failed or is just calling terminate.

Return Value:

    n/a

--*/

{
    NTSTATUS Status = STATUS_SUCCESS;
    LEASE_RELATIONSHIP_IDENTIFIER_SET::iterator IterLeaseRelationshipIdentifierEstablish;
    PVOID IterLeasingApplication = NULL;
    PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifierEstablish = NULL;
    PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifierExistent = NULL;

    //
    // Move the lease relationship identifier from the subject list
    // to the appropriate subject failed/terminate pending list.
    //
    LEASE_RELATIONSHIP_IDENTIFIER_SET & HashTable = (IsSubjectFailed) ?
         RemoteLeaseAgentContext->SubjectFailedPendingHashTable :
         RemoteLeaseAgentContext->SubjectTerminatePendingHashTable;

    HashTable.insert(LeaseRelationshipIdentifier);
    LeaseRelationshipIdentifierExistent = LeaseRelationshipIdentifier;
    //
    // Check insert result.
    //
    if (NULL == LeaseRelationshipIdentifierExistent) {

        EventWriteLeaseRelationTerminateFail2(
            NULL,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
            RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
            RemoteLeaseAgentContext->Instance.QuadPart
            );
        //
        // Terminating lease agent due to insufficient resources.
        // This should be very rare occurence (could not allocate 4 bytes).
        //
        OnLeaseFailure(RemoteLeaseAgentContext->LeaseAgentContext);

        Status = STATUS_INSUFFICIENT_RESOURCES;
                
    } else {
    
        //
        // There should be only one copy of this element in this hash table.
        //

        if (IsSubjectFailed)
        {
            EventWriteTerminateSubLeaseSubFailed(
                NULL,
                LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
                LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart
                );
        }
        else
        {
            EventWriteTerminateSubLeaseSubTerminated(
                NULL,
                LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier,
                LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart
                );
        }

        //
        // Remove the lease relationship identifier from the subject list.
        //
        RemoteLeaseAgentContext->SubjectHashTable.erase(RemoteLeaseAgentContext->SubjectHashTable.find(LeaseRelationshipIdentifier));

        //
        // Find its match in the subject pending list.
        //
        IterLeaseRelationshipIdentifierEstablish = RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.find(LeaseRelationshipIdentifier);

        if (RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.end() != IterLeaseRelationshipIdentifierEstablish) {

            //
            // The lease relationship is being terminated before it has been acknowledged.
            //
            LAssert(RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable.find(LeaseRelationshipIdentifier->LeasingApplicationContext)
                    != RemoteLeaseAgentContext->LeaseAgentContext->LeasingApplicationContextHashTable.end());

            //
            // Retrieve lease relationship identifier.
            //
            LeaseRelationshipIdentifierEstablish = *IterLeaseRelationshipIdentifierEstablish;

            //
            // Remove the lease relationship identifier.
            //
            RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.erase(RemoteLeaseAgentContext->SubjectEstablishPendingHashTable.find(LeaseRelationshipIdentifierEstablish));

            //
            // Deallocate lease relationship identifier.
            //
            LeaseRelationshipIdentifierDestructor(LeaseRelationshipIdentifierEstablish);

        }

        if (LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState)
        {
            //
            // Subject is Inactive, meaning, the lease is not established yet.
            // Remove the lease relationship identifier from termination list,
            // since the termination message will not be sent out anyway
            //
            HashTable.erase(HashTable.find(LeaseRelationshipIdentifier));

            LeaseRelationshipIdentifierDestructor(LeaseRelationshipIdentifier);

        }

    }

    return Status;
}

BOOLEAN
SendingFailedTerminationRequest(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext
    )
{
    return RemoteLeaseAgentContext->SubjectHashTable.empty() && RemoteLeaseAgentContext->MonitorHashTable.empty();
}

NTSTATUS 
TerminateAllLeaseRelationships(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ PLEASING_APPLICATION_CONTEXT LeasingApplicationContext,
    /* [in] */ BOOLEAN isSubjectFailed
    )

/*++

Routine Description:

    Terminates all lease relationships for this leasing application.

Arguments:

    LeasingApplicationIdentifier - leasing application identifier.

    LeasingApplicationContext - leasing application identifier.

Return Value:

    n/a

--*/

{
    NTSTATUS Status = STATUS_SUCCESS;
    bool Restart = true;

    //
    // If the SubjectHashTable is empty, we don't need to send out a request message
    // Only monitor hash table and monitor failed pending list would be updated in this case
    // 
    bool SendMsg = false;
    //
    // If both subject and monitor hash table is emtpy, the two way leases are terminated at once
    // Monitor timer will be updated beforehand since the remote side will update the subject timer once recived the request
    //
    bool IsTwoWayTermination = false;

    //
    // If Remote lease agent is in ping process, stop the ping process and ping retry timer will also stop.     
    //
    if (true == IsRemoteLeaseAgentInPing(RemoteLeaseAgentContext))
    {
        AbortPingProcess(RemoteLeaseAgentContext);
    }

    //
    // Only do the TerminateMonitorLease if isSubjectFailed is true
    // When remote side process MonitorFailedList, it would raise REMOTE_EXPIRED event
    // For immediate regular termination (rather than delayed failed termination), we can't use MonitorFailedList for correctness
    //
    if (true == isSubjectFailed)
    {
        //
        // Iterate over the monitor list and see which lease relationship
        // identifier contains this leasing application.
        //
        for(auto iter = RemoteLeaseAgentContext->MonitorHashTable.begin(); iter != RemoteLeaseAgentContext->MonitorHashTable.end();){
            PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier = *iter;
            //
            // Match the lease identifier with the provided remote leasing application.
            //
            if (0 == wcscmp(
                LeasingApplicationContext->LeasingApplicationIdentifier,
                LeaseRelationshipIdentifier->RemoteLeasingApplicationIdentifier)
                ) {
        
                //
                // Terminate monitor lease relationship.
                //
                Status = TerminateMonitorLease(
                    RemoteLeaseAgentContext,
                    LeaseRelationshipIdentifier
                    );

                if (!ktl::status::succeeded(Status))
                {
                    break;
                }

                //
                // Start from the beginning of the hash table.
                //
                Restart = true;
                iter = RemoteLeaseAgentContext->MonitorHashTable.begin();

            } else {

                //
                // Continue from current position in the hash table.
                //
                Restart = false;
                iter++;
            }
        }

        if (!ktl::status::succeeded(Status)) {
        
            //
            // Done.
            //
            return Status;
        }
    }

    //
    // Iterate over the subject list and see which lease relationship
    // identifier contains this leasing application.
    //
    for(auto leaseRelationshipIter= RemoteLeaseAgentContext->SubjectHashTable.begin(); leaseRelationshipIter!=RemoteLeaseAgentContext->SubjectHashTable.end();){
        PLEASE_RELATIONSHIP_IDENTIFIER LeaseRelationshipIdentifier = *leaseRelationshipIter;
        //
        // Match the lease identifier with the provided leasing application.
        //
        if (0 == wcscmp(
            LeasingApplicationContext->LeasingApplicationIdentifier,
            LeaseRelationshipIdentifier->LeasingApplicationContext->LeasingApplicationIdentifier)
            ) {
        
            //
            // Initiate terminate subject lease relationship.
            //
            Status = TerminateSubjectLease(
                RemoteLeaseAgentContext,
                LeaseRelationshipIdentifier,
                isSubjectFailed
                );

            if (!ktl::status::succeeded(Status)) {
                
                //
                // Done.
                //
                break;
            }

            //
            // There is at lease one subject lease relationship existing for this leasing appliaction
            // A renew/termination request message need to be sent out
            //
            if (LEASE_STATE_ACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState)
            {
                //
                // Only send out the termination message when the subject is ACTIVE
                // This scenario may happen in the Ping process, 
                // The subjectPendlist is not empty, but the subject is Inactive
                // The Monitor may be Active when the remote side finish the ping first
                //
                SendMsg = true;
            }

            //
            // Start from the beginning of the hash table.
            //
            Restart = true;
            
        } else {

            //
            // Continue from current position in the hash table.
            //
            Restart = false;
        }
        if(Restart) leaseRelationshipIter = RemoteLeaseAgentContext->SubjectHashTable.begin();
        else leaseRelationshipIter++;
    }
    
    if (ktl::status::succeeded(Status) && true == SendMsg)
    {
        //
        // If there is no subject and monitor left or we need to terminate all without unregister delay
        // A two way termination message will be sent out
        // monitor timer is updated in advance
        //
        IsTwoWayTermination = SendingFailedTerminationRequest(RemoteLeaseAgentContext) || !isSubjectFailed;
        TerminateSubjectLeaseSendMessage(RemoteLeaseAgentContext, IsTwoWayTermination);

        if (true == IsTwoWayTermination && LEASE_STATE_ACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState)
        {
            EventWriteInitiateTwoWayTermination(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart);

            UpdateMonitorTimerForTermination(RemoteLeaseAgentContext);

            //
            // Monitor is set to Inactive and timer is dequeued
            // Lease is essentially one-way now
            // subject  timer and subject expire/fail time need to be updated
            //
            SetSubjectExpireTime(
                RemoteLeaseAgentContext->LeaseRelationshipContext,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime,
                RemoteLeaseAgentContext->LeaseRelationshipContext->LeaseSuspendDuration,
                RemoteLeaseAgentContext->LeaseRelationshipContext->ArbitrationDuration
                );
        
            //
            // Enqueue the subject timer.
            //
            ArmTimer(
                RemoteLeaseAgentContext,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectTimer,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectExpireTime,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectTimerDpc
                );
        }
    }

    return Status;
}

VOID 
ArbitrateLease(
    /* [in] */ PLEASE_AGENT_CONTEXT LeaseAgentContext,
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext,
    /* [in] */ std::int32_t LocalTimeToLive,
    /* [in] */ std::int32_t RemoteTimeToLive,
    /* [in] */ BOOLEAN IsDelayed
    )

/*++

Routine Description:

    Terminates all lease relationships for this leasing application.

Arguments:

    RemoteLeaseAgentContext - remote lease agent.

    TimeToLive - time to live of the remote lease agent.

Return Value:

    n/a

--*/

{
    LARGE_INTEGER ExpireTime;
    LARGE_INTEGER Now;
    GetCurrentTime(&Now);
    static_cast<void>(LeaseAgentContext);

    EventWriteLeaseRelationRcvArbitrationTTL(
        NULL,
        RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
        LocalTimeToLive,
        RemoteTimeToLive,
        IsDelayed
        );
    
    //
    // Since the arbitration result came back, we clear the arbitration timer.
    //
    DequeueTimer(
        RemoteLeaseAgentContext,
        &RemoteLeaseAgentContext->LeaseRelationshipContext->RenewOrArbitrateTimer
        );

    //
    // The lease agent spin lock is already taken.
    //

    if (opensf::lease::MaxLong != LocalTimeToLive)
    {

        //
        // Arbitration failed.
        //
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_FAILED;
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_INACTIVE;

        //
        // Set the IsInArbitrationNeutral back, we could have neutral arbitration result earlier
        //
        RemoteLeaseAgentContext->IsInArbitrationNeutral = false;

        //
        // Signal lease failure.
        //
        OnLeaseFailure(RemoteLeaseAgentContext->LeaseAgentContext);
        
    }
    else if (opensf::lease::MaxLong != RemoteTimeToLive)
    {
        //
        // Allow ping immediately
        //
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectSuspendTime.QuadPart = INT64_MAX;
        
        //
        // Set the IsInArbitrationNeutral back, we could have neutral arbitration result earlier
        //
        RemoteLeaseAgentContext->IsInArbitrationNeutral = false;

        if (IsDelayed){
            //
            // Inform applications that the remote lease agent has failed.
            //
            InformLeasingAplicationsRemoteLeaseAgentFailed(
                RemoteLeaseAgentContext,
                false
                );
            InformLeasingAplicationsRemoteLeaseAgentFailed(
                RemoteLeaseAgentContext,
                true
                );
        }
        else if (0 == RemoteTimeToLive) {

            //
            // No remaining lifetime, set the other party as shutdown immediately.    
            //
            OnMonitorExpired(RemoteLeaseAgentContext);

        }
        else {
            GetCurrentTime(&ExpireTime);
            LARGE_INTEGER_ADD_INTEGER(
                ExpireTime,
                RemoteTimeToLive * Common::TimeSpan::TicksPerMillisecond
                );
            //
            // Set the node to shutdown when its remaining life time is expired.
            //
            EnqueueTimer(
                RemoteLeaseAgentContext,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->PostArbitrationTimer,
                ExpireTime,
                &RemoteLeaseAgentContext->LeaseRelationshipContext->PostArbitrationTimerDpc
                );
        }
    }
    else
    {
        //
        // The lease relationship has failed.
        //
        RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState = LEASE_STATE_INACTIVE;
        RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState = LEASE_STATE_FAILED;

        //
        // Set the IsInArbitrationNeutral flag, so the maintenance thread would not destruct, GetRemoteLeaseExpirationTime would be able to query
        //
        RemoteLeaseAgentContext->IsInArbitrationNeutral = true;

        //
        // Signal lease failure.
        //
        SetRemoteLeaseAgentFailed(RemoteLeaseAgentContext);
    }
}

VOID 
GetCurrentTime(
    /* [out] */ PLARGE_INTEGER  CurrentTime
    )

/*++

Routine Description:

    Get time by query system counter and frequency

Arguments:

    CurrentTime - output argument.

Return Value:

    n/a

--*/

{
    //
    // The following equation is used to avoid the floating point math; Precision is reduced to milliseconds 
    //
    //LINUXTODO check if offset is needed
    CurrentTime->QuadPart = Stopwatch::Now().Ticks;

}


NTSTATUS
SendIndirectLeaseForwardMessages(
    /* [in] */ PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContextDirect
    )

/*++
Description:
    - LeaseAgentContext lock is already taken when this function is called
    - Search through the RLA table and send out a request/termination for each active RLA
--*/

{
    NTSTATUS Status = STATUS_SUCCESS;
    PLEASE_AGENT_CONTEXT LeaseAgentContext = RemoteLeaseAgentContextDirect->LeaseAgentContext;
    bool IsTermination = RemoteLeaseAgentContextDirect->SubjectHashTable.empty();
    PVOID LeaseMessage = NULL;
    std::uint32_t LeaseMessageSize = 0;

    LARGE_INTEGER Now;
    LARGE_INTEGER NewExpiration;
    LARGE_INTEGER TerminateExpiration;
    LARGE_INTEGER OutgoingMsgId;

    TerminateExpiration.QuadPart = INT64_MAX;
    OutgoingMsgId.QuadPart = 0;

    EventWriteLeaseRenewRetry(
        NULL,
        TransportIdentifier(LeaseAgentContext->Transport),
        LeaseAgentContext->Instance.QuadPart,
        RemoteLeaseAgentContextDirect->RemoteLeaseAgentIdentifier,
        RemoteLeaseAgentContextDirect->Instance.QuadPart,
        RemoteLeaseAgentContextDirect->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
        RemoteLeaseAgentContextDirect->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
        GetLeaseState(RemoteLeaseAgentContextDirect->LeaseRelationshipContext->SubjectState),
        GetLeaseState(RemoteLeaseAgentContextDirect->LeaseRelationshipContext->MonitorState),
        IsTermination
        );

    //
    // Send indirect lease forward messages to all neighbors
    // Lease agent lock is already set in the caller function
    //
    for(PREMOTE_LEASE_AGENT_CONTEXT RemoteLeaseAgentContext: LeaseAgentContext->RemoteLeaseAgentContextHashTable){

        // Forward request is best effort, we will only use active RLA
        // Subject and monitor active check is for RLA in ping stage
        if (IsRemoteLeaseAgentFailed(RemoteLeaseAgentContext) || 
            IsRemoteLeaseAgentSuspended(RemoteLeaseAgentContext) ||
            false == RemoteLeaseAgentContext->IsActive ||
            LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState ||
            LEASE_STATE_INACTIVE == RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState
            )
        {
            continue;
        }

        if (RemoteLeaseAgentContext == RemoteLeaseAgentContextDirect)
        {
            EventWriteSendForwardMsgForSameRLASkipped(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                GetLeaseAgentState(RemoteLeaseAgentContext->State)
                ); 

            continue;
        }

        if (false == IsTermination)
        {
            //
            // Create regular lease renew request message.
            //
            GetCurrentTime(&Now);

            NewExpiration.QuadPart = Now.QuadPart + RemoteLeaseAgentContextDirect->LeaseRelationshipContext->Duration * Common::TimeSpan::TicksPerMillisecond;
            LEASE_RELATIONSHIP_IDENTIFIER_SET emptySet;
            SerializeLeaseMessage(
                RemoteLeaseAgentContextDirect,
                FORWARD_REQUEST,
                RemoteLeaseAgentContextDirect->SubjectEstablishPendingHashTable,
                RemoteLeaseAgentContextDirect->SubjectFailedPendingHashTable,
                RemoteLeaseAgentContextDirect->MonitorFailedPendingHashTable,
emptySet,
emptySet,
emptySet,
emptySet,
                RemoteLeaseAgentContextDirect->SubjectTerminatePendingHashTable,
emptySet,
                RemoteLeaseAgentContextDirect->LeaseRelationshipContext->Duration,
                NewExpiration,
                RemoteLeaseAgentContextDirect->LeaseRelationshipContext->LeaseSuspendDuration,
                RemoteLeaseAgentContextDirect->LeaseRelationshipContext->ArbitrationDuration,
                false,
                &LeaseMessage,
                &LeaseMessageSize
                );

            if (NULL != LeaseMessage) 
            {
                OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) LeaseMessage)->MessageIdentifier.QuadPart;
            }

            EventWriteLeaseRelationSendingLease(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
                GetMessageType(FORWARD_REQUEST),
                OutgoingMsgId.QuadPart
                );

        }
        else
        {
            LEASE_RELATIONSHIP_IDENTIFIER_SET emptySet;
            //
            // Create lease renew terminate request message.
            //
            SerializeLeaseMessage(
                RemoteLeaseAgentContextDirect,
                FORWARD_REQUEST,
                RemoteLeaseAgentContextDirect->SubjectEstablishPendingHashTable,
                RemoteLeaseAgentContextDirect->SubjectFailedPendingHashTable,
                RemoteLeaseAgentContextDirect->MonitorFailedPendingHashTable,
emptySet,
emptySet,
emptySet,
emptySet,
                RemoteLeaseAgentContextDirect->SubjectTerminatePendingHashTable,
emptySet,
                DURATION_MAX_VALUE,
                TerminateExpiration,
                DURATION_MAX_VALUE,
                DURATION_MAX_VALUE,
                false,
                &LeaseMessage,
                &LeaseMessageSize
                );

            if (NULL != LeaseMessage) 
            {
                OutgoingMsgId.QuadPart = ((PLEASE_MESSAGE_HEADER) LeaseMessage)->MessageIdentifier.QuadPart;
            }

            EventWriteLeaseRelationSendingTermination(
                NULL,
                RemoteLeaseAgentContext->RemoteLeaseAgentIdentifier,
                RemoteLeaseAgentContext->Instance.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectIdentifier.QuadPart,
                RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorIdentifier.QuadPart,
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->SubjectState),
                GetLeaseState(RemoteLeaseAgentContext->LeaseRelationshipContext->MonitorState),
                GetMessageType(FORWARD_REQUEST),
                OutgoingMsgId.QuadPart
                );
        }
        //
        // Send request if it was successfully created.
        //
        if (NULL != LeaseMessage)
        {
            AddRef(RemoteLeaseAgentContext);

            Status = TransportSendBufferNotification(
                RemoteLeaseAgentContext->PartnerTarget,
                LeaseMessage,
                LeaseMessageSize,
                MarkLeaseRelationshipSent,
                RemoteLeaseAgentContext
                );

            if (!ktl::status::succeeded(Status))
            {
                Release(RemoteLeaseAgentContext);
            }
        }
    }
    
    return Status;

}


NTSTATUS
GetListenEndPointSize(
    /* [in] */ PTRANSPORT_LISTEN_ENDPOINT ListenEndPoint,
    /* [out] */ std::size_t* ListenEndpointAddressSize,
    /* [out] */ std::uint32_t* ListenEndpointSize)
{
    NTSTATUS Status = STATUS_SUCCESS;

    if (NULL == ListenEndPoint)
    {
        Status = STATUS_INVALID_PARAMETER;
        EventWriteLeaseDriverTextTraceError(NULL, L"Input Endpoint is NULL", Status);
        return Status;
    }
    //
    // Get the end point address length
    //

    Status = RtlStringCchLengthW(
        ListenEndPoint->Address,
        opensf::lease::MaxAddressLength,
        ListenEndpointAddressSize
        );

    if (!ktl::status::succeeded(Status))
    {
        // Lease message has not been allocated yet, just return the error status
        EventWriteLeaseDriverTextTraceError(NULL, L"Address lengh checked failed", Status);
        return Status;
    }

    *ListenEndpointAddressSize += 1;
    *ListenEndpointAddressSize *= sizeof(WCHAR);

    *ListenEndpointSize = static_cast<std::uint32_t>(*ListenEndpointAddressSize + sizeof(ListenEndpointSuffix));

    return Status;
}

