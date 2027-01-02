// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <memory>

namespace Transport
{
    struct TcpAddressComparision
    {
        bool operator()(const std::wstring & lhs, const std::wstring &rhs) const
        {
            return Common::StringUtility::CompareCaseInsensitive(lhs, rhs) < 0;
        }
    };

    typedef std::map<std::wstring, TcpSendTargetWPtr, TcpAddressComparision> NamedSendTargetMap;
    typedef std::pair<std::wstring, TcpSendTargetWPtr> NamedSendTargetPair;

    typedef std::map<TcpSendTarget const*, TcpSendTargetWPtr> AnonymousSendTargetMap;
    typedef std::pair<TcpSendTarget const*, TcpSendTargetWPtr> AnonymousSendTargetPair;

    class TcpDatagramTransport
        : public IDatagramTransport, public std::enable_shared_from_this<TcpDatagramTransport>
        , public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
        DENY_COPY(TcpDatagramTransport);
        friend class TcpSendTarget;
        friend class TcpConnection;
        friend class AcceptThrottle;

    public:
        static TcpDatagramTransportSPtr Create(
            std::wstring const & address,
            std::wstring const & id = L"",
            std::wstring const & owner = L"");

        static TcpDatagramTransportSPtr CreateClient(std::wstring const & id = L"", std::wstring const & owner = L"");

        TcpDatagramTransport(std::wstring const & id, std::wstring const & owner);
        TcpDatagramTransport(std::wstring const & listenAddress, std::wstring const & id, std::wstring const & owner);
        ~TcpDatagramTransport() override;

        Common::ErrorCode Start(bool completeStart = true) override;
        Common::ErrorCode CompleteStart() override;
        void Stop(Common::TimeSpan timeout = Common::TimeSpan::Zero) override;

        std::wstring const & TraceId() const override; 

        void SetMessageHandler(MessageHandler const & handler) override;

        size_t SendTargetCount() const override;

        virtual Common::ErrorCode SendOneWay(
            ISendTarget::SPtr const & target,
            MessageUPtr && message,
            Common::TimeSpan expiration = Common::TimeSpan::MaxValue,
            TransportPriority::Enum = TransportPriority::Normal) override;

        void SetConnectionAcceptedHandler(ConnectionAcceptedHandler const &) override;
        void RemoveConnectionAcceptedHandler() override;

        DisconnectHHandler RegisterDisconnectEvent(DisconnectEventHandler eventHandler) override;
        bool UnregisterDisconnectEvent(DisconnectHHandler hHandler) override;

        void SetConnectionFaultHandler(ConnectionFaultHandler const &) override;
        void RemoveConnectionFaultHandler() override;

        std::wstring const & ListenAddress() const override;

        TransportSecuritySPtr Security() const override;
        Common::ErrorCode SetSecurity(SecuritySettings const & securitySettings);
        Common::ErrorCode SetSscSecurity(SecuritySettings const & securitySettings) override;

        void SetFrameHeaderErrorChecking(bool enabled) override;
        void SetMessageErrorChecking(bool enabled) override;
        bool FrameHeaderErrorCheckingEnabled() const { return frameHeaderErrorCheckingEnabled_; }
        bool MessageErrorCheckingEnabled() const { return messageErrorCheckingEnabled_; }

        std::wstring const & get_IdString() const override;

        void DisableSecureSessionExpiration() override;

        std::uint32_t PerTargetSendQueueLimit() const; // limit in bytes
        Common::ErrorCode SetPerTargetSendQueueLimit(std::uint32_t limitInBytes) override;

        Common::ErrorCode SetOutgoingMessageExpiration(Common::TimeSpan expiration) override;

        void SetClaimsRetrievalMetadata(ClaimsRetrievalMetadata &&) override;
        void SetClaimsRetrievalHandler(ClaimsRetrievalHandler const & handler) override;
        void RemoveClaimsRetrievalHandler() override;

        void SetClaimsHandler(ClaimsHandler const & handler) override;
        void RemoveClaimsHandler() override;

        void SetMaxIncomingFrameSize(std::uint32_t value) override;
        void SetMaxOutgoingFrameSize(std::uint32_t value) override;

        Common::TimeSpan ConnectionOpenTimeout() const override;
        void SetConnectionOpenTimeout(Common::TimeSpan timeout) override;

        Common::TimeSpan ConnectionIdleTimeout() const override;
        void SetConnectionIdleTimeout(Common::TimeSpan timeout) override;

        Common::TimeSpan KeepAliveTimeout() const override; // how long TCP waits before sending keep alive packet for an idle connection
        void SetKeepAliveTimeout(Common::TimeSpan timeout) override;

        bool ShouldTraceInboundActivity() const;
        void EnableInboundActivityTracing() override;

        bool ShouldTracePerMessage() const;
        void DisableAllPerMessageTraces() override;

        void SetIoService(TcpIoService & service) override { ioService_ = &service; }
        void SetReadDispatchAsync(bool asyncDispatch) override { dispatchReadAsync_ = asyncDispatch; }
        void SetWriteDispatchAsync(bool asyncDispatch) override { dispatchWriteAsync_ = asyncDispatch; }

        void SetBufferFactory(std::unique_ptr<IBufferFactory> && bufferFactory) override;

        std::uint64_t Instance() const;
        virtual void SetInstance(std::uint64_t instance);

        std::wstring const & Owner() const;

        bool IsClientOnly() const;

        unsigned int RecvBufferSize() const;
        void SetRecvBufferSize(unsigned int size);

        void DisableThrottle();
        void AllowThrottleReplyMessage();

        bool ShouldSendListenInstance() const { return shouldSendListenInstance_; }
        void DisableListenInstanceMessage() override;

        void ValidateConnections();

        PerfCountersSPtr const & PerfCounters() const;

        static std::uint64_t GetObjCount();

        // For testing only
        std::vector<Common::Endpoint> const & Test_ListenEndpoints() const { return listenEndpoints_; }

        void Test_DisableAccept();
        bool Test_AcceptSuspended() const;
        void Test_Reset() override;

        static bool Test_ReceiveMissingAssertDisabled;
        static bool Test_ReceiveMissingDetected;

    protected:
        ISendTarget::SPtr Resolve(
            std::wstring const & address,
            std::wstring const & targetId,
            std::wstring const & sspiTarget,
            std::uint64_t instance) override;

    private:
        void Initialize();
        Common::ErrorCode ApplySecurity(SecuritySettings const & settings, TransportSecuritySPtr security);

        void SetMessageHandler_CallerHoldingLock(MessageHandler const & handler);

        Throttle* GetThrottle();
        bool AllowedToThrottleReply() const;

        IListenSocket::SPtr CreateListenSocket(Common::Endpoint const & endpoint);

        Common::ErrorCode CompleteStart_CallerHoldingLock();
        void EnsureMessageHandlerOnSendTargets_CallerHoldingLock();

        void StartTimers_CallerHoldingWLock();
        void CancelTimers();

        void StartConnectionValicationTimer_CallerHoldingWLock();
        void ConnectionValidationTimerCallback();

        void StartSendQueueCheckTimer_CallerHoldingWLock();
        void SendQueueCheckCallback();

        void OnConnectionFault(ISendTarget const & target, Common::ErrorCode const & fault);

        TcpSendTargetSPtr InnerResolveTarget(
            std::wstring const & address,
            std::wstring const & targetId,
            std::wstring const & sspiTarget,
            bool ensureSspiTarget,
            std::uint64_t instance);

        void SubmitAccept(IListenSocket & listenSocket);
        void SubmitAcceptWithDelay(IListenSocket & listenSocket, Common::TimeSpan delay);

        TcpConnectionSPtr OnConnectionAccepted(Common::Socket & socket, Common::Endpoint const & remoteEndpoint);

        void OnListenInstanceMessage(
            Message & message,
            IConnection & connection,
            ISendTarget::SPtr const & target);

        void AcceptComplete(IListenSocket & listenSocket, Common::ErrorCode const & error);
        void OnAcceptFailure(Common::ErrorCode const & error, IListenSocket & listenSocket);

        void OnMessageReceived(
            MessageUPtr && message,
            IConnection & connection,
            ISendTarget::SPtr const & target);

        void RemoveSendTargetEntry(TcpSendTarget const & target);

        ResolveOptions::Enum HostnameResolveOption() { return this->hostnameResolveOption_; }

        Common::ErrorCode SetDynamicListenPortForHostName(std::vector<IListenSocket::SPtr> & listenSockets);

        void UpdateListenAddress(Common::Endpoint const & Endpoint);

        std::vector<TcpSendTargetSPtr> CreateSendTargetSnapshot_CallerHoldingLock();
        std::vector<TcpSendTargetSPtr> CreateSendTargetSnapshot();

        Common::ErrorCode CheckConfig();
        void EnsureSendQueueCapacity();
        void SetSendLimits(std::vector<TcpSendTargetSPtr> const & sendTargets, unsigned int maxFrameSize, unsigned int sendQueueLimit);
        void SetRecvLimit(std::vector<TcpSendTargetSPtr> const & sendTargets, unsigned int maxFrameSize);

        void StartListenerStateTraceTimer_CallerHoldingWLock();
        void ListenerStateTraceCallback();

        void StartCertMonitorTimerIfNeeded_CallerHoldingWLock();
        void CertMonitorTimerCallback();
        void RefreshIssuersIfNeeded();

        void ResumeAcceptIfNeeded();

        void RemoveMessageHandlerCallerHoldingLock();

        IBufferFactory& BufferFactory() { return *bufferFactory_; }

    private:
        MUTABLE_RWLOCK(TcpDatagramTransport, lock_);

        std::wstring const id_;
        std::wstring const traceId_;
        std::wstring const owner_;
        std::wstring listenAddress_;
        std::uint64_t instance_ = 0;
        ResolveOptions::Enum hostnameResolveOption_;
        std::vector<Common::Endpoint> listenEndpoints_;
        std::vector<IListenSocket::SPtr> listenSockets_;
        NamedSendTargetMap namedSendTargets_;
        AnonymousSendTargetMap anonymousSendTargets_;

        MessageHandlerSPtr handler_;

        ConnectionAcceptedHandler connectionAcceptedHandler_;

        DisconnectEvent disconnectEvent_;
        ConnectionFaultHandler connectionFaultHandler_;

        bool clientOnly_;
        bool stopping_ = false;
        bool started_ = false;
        bool starting_ = false;
        bool shouldTraceInboundActivity_ = false;
        bool listenOnHostname_ = false;
        bool allowThrottleReplyMessage_ = false;
        bool shouldSendListenInstance_ = true;
        bool test_acceptDisabled_ = false;
        bool shouldTracePerMessage_ = true;
        bool frameHeaderErrorCheckingEnabled_ = TransportConfig::GetConfig().FrameHeaderErrorCheckingEnabled;
        bool messageErrorCheckingEnabled_ = TransportConfig::GetConfig().MessageErrorCheckingEnabled;

        bool dispatchReadAsync_ = true;
        bool dispatchWriteAsync_ = false;

        unsigned int recvBufferSize_;
        unsigned int perTargetSendQueueSizeLimitInBytes_;

        Common::TimeSpan outgoingMessageExpiration_;
        Common::TimerSPtr sendQueueCheckTimer_;

        Common::TimeSpan connectionOpenTimeout_;
        Common::TimeSpan connectionIdleTimeout_;
        Common::TimerSPtr connectionValidationTimer_;
 
        //how long TCP waits before sending keep alive packet for an idle connection
        Common::TimeSpan keepAliveTimeout_ = Common::TimeSpan::Zero;

        TransportSecuritySPtr security_;
        Common::TimerSPtr certMonitorTimer_;

        Common::TimerSPtr listenerStateTraceTimer_;

        Throttle * throttle_;
        PerfCountersSPtr perfCounters_;

        std::unique_ptr<IBufferFactory> bufferFactory_ = std::make_unique<TcpBufferFactory>();

        static Common::atomic_uint64 objCount_;

        TcpIoService * ioService_ = nullptr;
    };
}
