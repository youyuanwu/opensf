// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "DnsRemoteQueryOp.h"
#include "DnsResolveOp.h"

namespace DNS
{
    using ::_delete;

    class DnsExchangeOp :
        public StateMachineBase
    {
        K_FORCE_SHARED(DnsExchangeOp);

        BEGIN_STATEMACHINE_DEFINITION
            DECLARE_STATES_15(ReadQuestion, ReadQuestionSucceeded, ReadQuestionFailed, \
                FabricResolve, FabricResolveSucceeded, FabricResolveFailed, \
                IsRemoteResolveEnabled, RemoteResolve, RemoteResolveSucceeded, RemoteResolveFailed, \
                SerializeFabricAnswer, CreateBadRequestAnswer, CreateInternalErrorAnswer,\
                WriteAnswers, DropMessage)
            BEGIN_TRANSITIONS
                TRANSITION(Start, ReadQuestion)
                TRANSITION_BOOL(ReadQuestion, ReadQuestionSucceeded, ReadQuestionFailed)
                TRANSITION(ReadQuestionSucceeded, FabricResolve)
                TRANSITION_BOOL(ReadQuestionFailed, CreateBadRequestAnswer, DropMessage)
                TRANSITION_BOOL(FabricResolve, FabricResolveSucceeded, FabricResolveFailed)
                TRANSITION(FabricResolveSucceeded, SerializeFabricAnswer)
                TRANSITION(FabricResolveFailed, IsRemoteResolveEnabled)
                TRANSITION_BOOL(IsRemoteResolveEnabled, RemoteResolve, CreateInternalErrorAnswer)
                TRANSITION_BOOL(RemoteResolve, RemoteResolveSucceeded, RemoteResolveFailed)
                TRANSITION(RemoteResolveSucceeded, WriteAnswers)
                TRANSITION(RemoteResolveFailed, CreateInternalErrorAnswer)
                TRANSITION(CreateBadRequestAnswer, WriteAnswers)
                TRANSITION(CreateInternalErrorAnswer, SerializeFabricAnswer)
                TRANSITION_BOOL(SerializeFabricAnswer, WriteAnswers, End)
                TRANSITION(DropMessage, End)
                TRANSITION(WriteAnswers, End)
            END_TRANSITIONS
        END_STATEMACHINE_DEFINITION

        virtual void OnBeforeStateChange(
            /* [in] */ LPCWSTR fromState,
            /* [in] */ LPCWSTR toState
        ) override;

    public:
        static void Create(
            /* [out] */ DnsExchangeOp::SPtr& spExchangeOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IUdpListener& udpServer,
            /* [in] */ IFabricResolve& fabricResolve,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    private:
        DnsExchangeOp(
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IUdpListener& udpServer,
            /* [in] */ IFabricResolve& fabricResolve,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    public:
        void StartExchange(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback callbackPtr
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnReuse() override;
        virtual void OnCompleted() override;
        virtual void OnCancel() override;

    private:
        void OnUdpReadCompleted(
            /* [in] */ NTSTATUS status,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t bytesRead
        );

        void OnDnsResolveCompleted(
            /* [in] */ IDnsMessage& message
        );

        void OnDnsRemoteQueryCompleted(
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytesInBuffer,
            /* [in][optional] */ PVOID context
            );

        void OnUdpWriteCompleted(
            /* [in] */ NTSTATUS status,
            /* [in] */ std::uint32_t bytesSent
        );

    private:
        IDnsTracer& _tracer;
        IDnsParser& _dnsParser;
        INetIoManager& _netIoManager;
        IUdpListener& _udpServer;
        IFabricResolve& _fabricResolve;
        const DnsServiceParams& _params;

        KLocalString<64> _activityId;
        IDnsMessage::SPtr _spMessage;
        KBuffer::SPtr _spBuffer;
        std::uint32_t _bytesWrittenToBuffer;

        DnsResolveOp::SPtr _spDnsResolveOp;
        DnsRemoteQueryOp::SPtr _spDnsRemoteQueryOp;

        ISocketAddress::SPtr _spAddressFrom;
    };
}
