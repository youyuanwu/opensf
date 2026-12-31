// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include "Common/AsyncOperationFwd.h"
#include "Common/ErrorCode.h"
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
        static const std::uint64_t Aborted = 1;
    
    public:
        virtual ~StateMachine();
        void Abort();
        std::uint64_t GetState() const;
        void GetStateAndRefCount(/* [out] */ std::uint64_t & state, /* [out] */ std::uint64_t & refCount) const;
        virtual std::wstring StateToString(std::uint64_t const state) const;

        Common::AsyncOperationSPtr BeginWaitForTransition(
            std::uint64_t const targetStateMask,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) const;
        Common::AsyncOperationSPtr BeginWaitForTransition(
            std::uint64_t const targetStateMask,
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
        StateMachine(std::uint64_t initialState);

        Common::ErrorCode TransitionTo(std::uint64_t target, std::uint64_t entryMask);
        Common::ErrorCode TransitionTo(std::uint64_t target, std::uint64_t entryMask, /* [out] */ std::uint64_t & before);
        std::uint64_t GetState_CallerHoldsLock() const;
        std::uint64_t GetRefCount_CallerHoldsLock() const;
        virtual void OnAbort() = 0;
        virtual std::uint64_t GetAbortEntryMask() const = 0;
        virtual std::uint64_t GetTerminalStatesMask() const = 0;

        virtual std::uint64_t GetRefCountedStatesMask();

         __declspec(property(get=get_Lock)) Common::RwLock & Lock;
        Common::RwLock & get_Lock() const { return this->lock_; }

    private:
        void TransitionToAborted();
        void CancelTransitionWaiters();
        
        bool IsRefCountedState(std::uint64_t state);

        class TransitionWaitAsyncOperation;
        
    private:
        mutable Common::RwLock lock_;
        mutable std::map<std::wstring, Common::AsyncOperationSPtr> transitionWaiters_;
        std::uint64_t current_;
        std::uint64_t currentRefCount_;
        bool abortCalled_;
        std::wstring traceId_;
    };
}

#include "Common/StateMachineMacros.h"
