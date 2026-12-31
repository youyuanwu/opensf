// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

namespace Transport
{
    class AcceptThrottle : Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
        DENY_COPY(AcceptThrottle);
        friend class TcpConnection;

    public:
        typedef std::unordered_map<TcpConnection const *, TcpConnectionWPtr> ConnectionGroup;
        typedef std::unordered_map<Common::Endpoint, ConnectionGroup, Common::EndpointHash> ConnectionGroupMap;

        static AcceptThrottle * GetThrottle();

        void AddListener(TcpDatagramTransportSPtr const & listener);
        void RemoveListener(TcpDatagramTransport const * listener);

        bool OnConnectionAccepted(
            TcpDatagramTransport & transport,
            IListenSocket & listenSocket,
            Common::Socket & socket,
            Common::Endpoint const & remoteEndpoint,
            std::uint16_t localListenPort);

        size_t OnConnectionDestructed(
            TcpConnection const * connection,
            Common::Endpoint const & groupId);

        size_t IncomingConnectionCount() const;

        size_t ConnectionDropCount() const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        unsigned int Test_GetThrottle() const;
        void Test_SetThrottle(unsigned int throttle = 0);
        ConnectionGroupMap Test_ConnectionGroups() const;
        void Test_Reset();
        static size_t Test_IncomingConnectionUpperBound();

    private:
        friend Common::Global<AcceptThrottle> Common::make_global<AcceptThrottle>();
        AcceptThrottle();

        bool ShouldSuspendAccept_CallerHoldingLock() const;
        bool ShouldThrottle_CallerHoldingLock(unsigned int newConnectionAccepted = 0) const;
        void ReduceIncomingConnections_CallerHoldingLock(
            /* [out] */ std::vector<TcpConnectionSPtr> & abortedConnections,
            /* [in][optional] */ ConnectionGroup* topGroup = nullptr,
            /* [in][optional] */ Common::Endpoint const* topGroupId = nullptr);

        ConnectionGroup* GetTopConnectionGroup_CallerHoldingLock(/* [out] */ Common::Endpoint const* & groupIdPtr);

        void ResumeAcceptIfNeeded_CallerHoldingLock();

        __forceinline size_t CheckedIncomingConnectionCount_CallerHoldingLock() const
        {
            CODING_ERROR_ASSERT(incomingConnectionCount_ < INT32_MAX);
            return incomingConnectionCount_;
        }

        __forceinline static size_t ThrottleWithMargin(size_t throttle)
        {
            return throttle + (throttle >> 3); // throttle + throttle/8
        }

        MUTABLE_RWLOCK(AcceptThrottle, lock_);

        // Incoming connections grouped by Endpoint(remoteIP, localListenPort), localListenPort is used to distinguish different listeners in this process
        ConnectionGroupMap connectionGroups_;

        size_t incomingConnectionCount_;
        size_t connectionDropCount_;
        bool acceptSuspended_;
        unsigned int throttle_;

        std::unordered_map<TcpDatagramTransport const *, TcpDatagramTransportWPtr> listeners_;
    };
}
