// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include "Common/AsyncOperationFwd.h"
#include "Common/ErrorCode.h"
#include "Common/IntegerTypes.h"
#include "Common/macro.h"
#include "Common/RwLock.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"
#include "Common/AsyncOperation.h"

namespace Common
{
    class TimeSpan;

    class StateMachine :
        protected Common::TextTraceComponent<Common::TraceTaskCodes::Common>
    {
        DENY_COPY(StateMachine)
    
    public:
        static const uint64 Aborted = 1;
    
    public:
        virtual ~StateMachine();
        void Abort();
        uint64 GetState() const;
        void GetStateAndRefCount(/* [out] */ uint64 & state, /* [out] */ uint64 & refCount) const;
        virtual std::wstring StateToString(uint64 const state) const;

        Common::AsyncOperationSPtr BeginWaitForTransition(
            uint64 const targetStateMask,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) const;
        Common::AsyncOperationSPtr BeginWaitForTransition(
            uint64 const targetStateMask,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) const;
        Common::ErrorCode EndWaitForTransition(
            Common::AsyncOperationSPtr const & operation) const;

        void AbortAndWaitForTermination();

        void AbortAndWaitForTerminationAsync(
            Common::CompletionCallback const & completionCallback,
            Common::AsyncOperationSPtr const & parent);
       
        Common::AsyncOperationSPtr BeginAbortAndWaitForTermination(
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
            void EndAbortAndWaitForTermination(
        Common::AsyncOperationSPtr const & operation);

    protected:
        StateMachine(uint64 initialState);

        Common::ErrorCode TransitionTo(uint64 target, uint64 entryMask);
        Common::ErrorCode TransitionTo(uint64 target, uint64 entryMask, /* [out] */ uint64 & before);
        uint64 GetState_CallerHoldsLock() const;
        uint64 GetRefCount_CallerHoldsLock() const;
        virtual void OnAbort() = 0;
        virtual uint64 GetAbortEntryMask() const = 0;
        virtual uint64 GetTerminalStatesMask() const = 0;

        virtual uint64 GetRefCountedStatesMask();

         __declspec(property(get=get_Lock)) Common::RwLock & Lock;
        Common::RwLock & get_Lock() const { return this->lock_; }

    private:
        void TransitionToAborted();
        void CancelTransitionWaiters();
        
        bool IsRefCountedState(uint64 state);

        class TransitionWaitAsyncOperation;
        
    private:
        mutable Common::RwLock lock_;
        mutable std::map<std::wstring, Common::AsyncOperationSPtr> transitionWaiters_;
        uint64 current_;
        uint64 currentRefCount_;
        bool abortCalled_;
        std::wstring traceId_;
    };
}

#include "Common/StateMachineMacros.h"
