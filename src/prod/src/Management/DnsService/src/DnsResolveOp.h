// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include <mutex>
#include "DnsResolveFqdnOp.h"

namespace DNS
{
    using ::_delete;

    class DnsResolveOp :
        public StateMachineBase
    {
        K_FORCE_SHARED(DnsResolveOp);

        BEGIN_STATEMACHINE_DEFINITION
            DECLARE_STATES_10(StartFabricResolveOps, WaitForFabricResolveOpsToFinish, ZeroFabricResolveOpsStarted, \
                ReceivedValidResponse, ReceivedEmptyResponse, \
                StartResolveHostnameOps, WaitForResolveHostnameOpsToFinish, ZeroResolveHostnameOpsStarted, ResolveHostnamesFinished, \
                AggregateResults)
            BEGIN_TRANSITIONS
                TRANSITION(Start, StartFabricResolveOps)
                TRANSITION_BOOL(StartFabricResolveOps, WaitForFabricResolveOpsToFinish, ZeroFabricResolveOpsStarted)
                TRANSITION_BOOL(WaitForFabricResolveOpsToFinish, ReceivedValidResponse, ReceivedEmptyResponse)
                TRANSITION(ReceivedValidResponse, StartResolveHostnameOps)
                TRANSITION_BOOL(StartResolveHostnameOps, WaitForResolveHostnameOpsToFinish, ZeroResolveHostnameOpsStarted)
                TRANSITION(WaitForResolveHostnameOpsToFinish, ResolveHostnamesFinished)
                TRANSITION(ZeroResolveHostnameOpsStarted, ResolveHostnamesFinished)
                TRANSITION(ResolveHostnamesFinished, AggregateResults)
                TRANSITION(ReceivedEmptyResponse, End)
                TRANSITION(AggregateResults, End)
                TRANSITION(ZeroFabricResolveOpsStarted, End)
            END_TRANSITIONS
        END_STATEMACHINE_DEFINITION

    virtual void OnBeforeStateChange(
        /* [in] */ LPCWSTR fromState,
        /* [in] */ LPCWSTR toState
    ) override;

    public:
        typedef KDelegate<void(/* [in] */ IDnsMessage&)> DnsResolveCallback;

    public:
        static void Create(
            /* [out] */ DnsResolveOp::SPtr& spResolveOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ IFabricResolve& fabricResolve,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    private:
        DnsResolveOp(
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ IFabricResolve& fabricResolve,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    public:
        void StartResolve(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KStringView& activityId,
            /* [in] */ IDnsMessage& message,
            /* [in] */ DnsResolveCallback resolveCallback
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCompleted() override;
        virtual void OnReuse() override;
        virtual void OnCancel() override;

    private:
        void OnFabricResolveCompleted(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KArray<KString::SPtr>& arrResults
        );

        void OnDnsResolveCompleted(
            /* [in][optional] */ KAsyncContextBase* const,
            /* [in] */ KAsyncContextBase&
        );

        void OnDnsResolveFqdnCompleted(
            /* [in][optional] */ IDnsMessage* message,
            /* [in][optional] */ PVOID context
        );

        static void Shuffle(
            /* [in][out] */ KArray<KString::SPtr>& arr
        );

    private:
        IDnsTracer& _tracer;
        INetIoManager& _netIoManager;
        IDnsParser& _dnsParser;
        IFabricResolve& _fabricResolve;
        INetworkParams& _networkParams;
        const DnsServiceParams& _params;
        KStringView _activityId;
        IDnsMessage::SPtr _spMessage;
        DnsResolveCallback _resolveCallback;

    private:
        // Fabric Ops and answers, has to cleaned up on Reuse
        KArray<IFabricResolveOp::SPtr> _arrFabricOps;
        std::mutex _lockFabricResolveOps;
        std::uint32_t _pendingFabricResolveOps;

    private:
        // FQDN Ops, has to be cleaned up on Reuse
        KArray<DnsResolveFqdnOp::SPtr> _arrFqdnOps;
        std::mutex _lockFqdnOps;
        std::uint32_t _pendingFqdnOps;

    private:
        class DnsAnswer :
            public KShared<DnsAnswer>
        {
            K_FORCE_SHARED(DnsAnswer);

        public:
            static void Create(
                /* [out] */ DnsAnswer::SPtr& spAnswer,
                /* [in] */ KAllocator& allocator,
                /* [in] */ IDnsRecord& question,
                /* [in] */ KString& rawAnswer
            );

        private:
            DnsAnswer(
                /* [in] */ IDnsRecord& question,
                /* [in] */ KString& rawAnswer
            );

        public:
            bool IsFqdnHost() const { return _fIsFqdnHost; }
            IDnsRecord& Question() const { return *_spQuestion; }
            KString& RawAnswer() const { return *_spRawAnswer; }
            KString& Host() const { return *_spHostStr; }
            std::uint32_t HostIpAddress() const { return _hostIpAddress; } // network byte order
            std::uint32_t Port() const { return _port; }

            void SetHostIpAddress(/* [in] */ std::uint32_t address) { _hostIpAddress = address; }

        private:
            static void FindHostAndPort(
                /* [in] */ KStringView strRawUri,
                /* [out] */ KStringView& strHost,
                /* [out] */ std::uint32_t& port
            );

        private:
            bool _fIsFqdnHost;
            IDnsRecord::SPtr _spQuestion;
            KString::SPtr _spRawAnswer;
            KString::SPtr _spHostStr;
            std::uint32_t _hostIpAddress; // network byte order
            std::uint32_t _port;
        };

        // Has to be cleaned up on Reuse
        KHashTable<KString::SPtr, KSharedArray<DnsAnswer::SPtr>::SPtr> _htAnswers;
    };
}
