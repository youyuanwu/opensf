// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "DnsRemoteQueryOp.h"

namespace DNS
{
    using ::_delete;

    class DnsResolveFqdnOp :
        public StateMachineBase
    {
        K_FORCE_SHARED(DnsResolveFqdnOp);

        BEGIN_STATEMACHINE_DEFINITION
            DECLARE_STATES_9(IsFqdnRelative, AppendSuffix, IsFqdnRelativeAndHasMoreSuffixes, \
                SendQuery, WaitForResponse, ReceivedValidResponse, ReceivedEmptyResponse, \
                ResolveSucceeded, ResolveFailed)
            BEGIN_TRANSITIONS
                TRANSITION(Start, IsFqdnRelative)
                TRANSITION_BOOL(IsFqdnRelative, AppendSuffix, SendQuery)
                TRANSITION(AppendSuffix, SendQuery)
                TRANSITION(SendQuery, WaitForResponse)
                TRANSITION_BOOL(WaitForResponse, ReceivedValidResponse, ReceivedEmptyResponse)
                TRANSITION(ReceivedValidResponse, ResolveSucceeded)
                TRANSITION(ReceivedEmptyResponse, IsFqdnRelativeAndHasMoreSuffixes)
                TRANSITION_BOOL(IsFqdnRelativeAndHasMoreSuffixes, AppendSuffix, ResolveFailed)
                TRANSITION(ResolveSucceeded, End)
                TRANSITION(ResolveFailed, End)
            END_TRANSITIONS
        END_STATEMACHINE_DEFINITION

        virtual void OnBeforeStateChange(
            /* [in] */ LPCWSTR fromState,
            /* [in] */ LPCWSTR toState
        ) override;

    public:
        typedef KDelegate<void(/* [in][optional] */ IDnsMessage*, /* [in][optional] */ PVOID)> DnsResolveFqdnOpCallback;

    public:
        static void Create(
            /* [out] */ DnsResolveFqdnOp::SPtr& spResolveOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    private:
        DnsResolveFqdnOp(
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    public:
        void StartResolve(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KStringView& activityId,
            /* [in] */ KString& strQuestion,
            /* [in] */ DnsResolveFqdnOpCallback resolveCallback,
            /* [in][optional] */ PVOID context
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;
        using KAsyncContextBase::Reuse;

        virtual void OnStart() override;
        virtual void OnCompleted() override;
        virtual void OnCancel() override;

    private:
        void OnDnsRemoteQueryCompleted(
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytesInBuffer,
            /* [in][optional] */ PVOID context
        );

    private:
        IDnsTracer& _tracer;
        INetIoManager& _netIoManager;
        IDnsParser& _dnsParser;
        INetworkParams& _networkParams;
        const DnsServiceParams& _params;

        KStringView _activityId;
        KString::SPtr _spQuestionStr;
        DnsResolveFqdnOpCallback _resolveCallback;

        KString::SPtr _spModifiedQuestionStr;
        DnsRemoteQueryOp::SPtr _spQuery;
        IDnsMessage::SPtr _spMessage;

        bool _fIsFqdnRelative;
        std::uint32_t _currentSuffixIndex;
        PVOID _context;
    };
}
