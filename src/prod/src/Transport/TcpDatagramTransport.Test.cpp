// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/Stopwatch.h"
#include "Transport/ConnectionTypes.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/TransportSecurity.h"
#include "Transport/TcpSendTarget.h"
#include "Transport/AcceptThrottle.h"
#include "Transport/LTBufferFactory.h"
#include "Transport/Demuxer.h"
#include "TestCommon.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

namespace Transport
{
    class TcpTransportTests
    {
    protected:
        void SimpleTcpTest(std::wstring const & senderAddress, std::wstring const & receiverAddress);
        void DrainTest(int messageSize, bool successExpected, Common::TimeSpan drainTimeout);
        void ClientTcpTest(std::wstring const & serverAddress);
        void IdleTimeoutTest(bool idleTimeoutExpected, bool keepExternalSendTargetReference);
        void SendQueueExpirationTest(SecurityProvider::Enum provider);

        void ConnectionFaultTest_SenderClose(bool abortConnection);
        void ConnectionFaultTest_ReceiverClose(bool abortConnection);

        void ReceiveThreadDeadlockDetectionTest(SecurityProvider::Enum securityProvider);

        static void TargetInstanceTestSendRequest(
            IDatagramTransportSPtr const & srcNode,
            ISendTarget::SPtr const & target,
            std::wstring const & action);

        static void TargetInstanceTestCheckConnecitonCount(
            ISendTarget::SPtr const & target,
            std::wstring const & connectionType,
            std::size_t expected);
    };

    Common::StringLiteral const TraceType("TcpSuite");
    namespace TcpSuite
    {
    struct Cases : TcpTransportTests
    {
        void IncomingConnectionThrottle_SingleListener();
        void IncomingConnectionThrottle_3Listeners();
        void IncomingConnectionThrottle_ConcurrentClients();
        void IncomingConnectionThrottle_RandomClients();
        void TargetInstanceTest();
        void ReceiveThreadDeadlockDetectionTest1();
        void ReceiveThreadDeadlockDetectionTest2();
        void ReceiveThreadDeadlockDetectionTest3();
        void ListenEndpointTest();
        void ConcurrentClientStart();
        void TargetIdentityTest();
        void IdleTimeoutTestBasic();
        void IdleTimeoutTestWithExternalRefCount();
        void TcpGracefulShutdownByClient();
        void TcpGracefulShutdownByServer();
        void SimpleIPv4TcpTest();
        void SimpleIPv6TcpTest();
        void SimpleTcpTestWithLocalhost();
        void SimpleTcpTestWithLocalhost1();
        void SimpleTcpTestWithLocalhost2();
        void SimpleTcpTestWithLocalhost3();
        void SimpleTcpTestWithLocalFqdn();
        void SimpleTcpTestWithLocalFqdnResolvedToIPv4Only();
        void SimpleTcpTestWithLocalFqdnResolvedToIPv6Only();
        void MixedAddressTestWithIPv4Receiver();
        void MixedAddressTestWithIPv6Receiver();
        void TestListenPort0WithIPv6();
        void TestListenPort0WithIPv4();
        void DrainCompleteTest();
        void DrainFailTest();
        void DrainFailTest2();
        void BindToSameAddress();
        void SimpleTcpTestWithAbortInCallback();
        void SimpleTcpTestWithUserBuffer();
        void ClientModeTestWithIPv4Server();
        void ClientModeTestWithIPv6Server();
        void RequestSendFailureTest();
        void RequestReplyQueueFullTest();
        void RequestReplyTimeoutWithSendFailed();
        void RequestReplyTimeoutTestWhenReplyNotRecieved();
        void RequestReply_ConnectionClosedByRemoteAfterRequestSent();
        void DuplexRequestReplyTest();
        void ConnectionFaultTest_ConnectionRefused();
        void ConnectionFaultTest_SenderCloseConnection();
        void ConnectionFaultTest_SenderAbortConnection();
        void ConnectionFaultTest_ReceiverCloseConnection();
        void ConnectionFaultTest_ReceiverAbortConnection();
        void ManyMessagesTest();
        void AbortReceiver();
        void AbortReceiverWithManyClients();
        void ConnectionRecoveryTest();
        void TargetResetTest();
        void TargetCloseTest();
        void SendTimeoutTest();
        void SendQueueFullTest();
        void LeaseTransportMode();
        void SendBeyond_IOV_MAX();
        void SendQueueExpirationTest_ZeroExpiration();
        void SendQueueExpirationTest1();
        void SendQueueExpirationTest2();
        void SendQueueExpirationTest3();
        void SendQueueExpirationTest4();
    };

    void Cases::IncomingConnectionThrottle_SingleListener()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        AcceptThrottle::GetThrottle()->Test_SetThrottle(17);
        auto restore = Common::OnScopeExit([] { AcceptThrottle::GetThrottle()->Test_SetThrottle(); });

        auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        std::wstring testAction = TTestUtil::GetGuidAction();
        auto messageReceived = std::make_shared<AutoResetEvent>(false);
        TTestUtil::SetMessageHandler(
            server,
            testAction,
            [testAction, messageReceived](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "server received message {0} from {1}", msg->TraceId(), st->Address());
                messageReceived->Set();
            });

        expect(server->Start().IsSuccess()) << fatal;

        std::vector<IDatagramTransportSPtr> clients;
        std::vector<ISendTarget::SPtr> targets;
        while (targets.size() < AcceptThrottle::GetThrottle()->Test_GetThrottle() * 3)
        {
            auto client = TcpDatagramTransport::CreateClient();
            expect(client->Start().IsSuccess()) << fatal;

            ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress());
            expect(target) << fatal;

            auto oneway(std::make_unique<Message>());
            oneway->Headers.Add(ActionHeader(testAction));
            oneway->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "client sending {0}", oneway->MessageId);
            client->SendOneWay(target, std::move(oneway));

            clients.push_back(std::move(client));
            targets.push_back(std::move(target));

            if (targets.size() < (AcceptThrottle::GetThrottle()->Test_GetThrottle() -1))
            {
                expect(AcceptThrottle::GetThrottle()->ConnectionDropCount() == 0) << fatal;
                expect(TcpConnection::ConnectionFailureCount() == 0) << fatal;
            }
        }

        expect(messageReceived->WaitOne(TimeSpan::FromSeconds(3))) << fatal;

        Trace.WriteInfo(TraceType, "AcceptThrottle dump: {0}", *AcceptThrottle::GetThrottle());
        auto connectionGroups = AcceptThrottle::GetThrottle()->Test_ConnectionGroups();
        expect(connectionGroups.size() == 1) << fatal;
        expect(connectionGroups.cbegin()->second.size() < AcceptThrottle::GetThrottle()->Test_GetThrottle()) << fatal;

        Trace.WriteInfo(
            TraceType, "client count = {0}, incoming connection count = {1}, IncomingConnectionThrottle = {2}", 
            clients.size(), AcceptThrottle::GetThrottle()->IncomingConnectionCount(), AcceptThrottle::GetThrottle()->Test_GetThrottle());

        expect(AcceptThrottle::GetThrottle()->IncomingConnectionCount() < AcceptThrottle::Test_IncomingConnectionUpperBound()) << fatal;

        auto expectedConnectionDropCountMin = targets.size() - AcceptThrottle::GetThrottle()->Test_GetThrottle() + 1;
        Trace.WriteInfo(
            TraceType,
            "expected connection drop count min = {0}, explicitDrop = {1}, ConnectionFailureCount= {2}",
            expectedConnectionDropCountMin,
            AcceptThrottle::GetThrottle()->ConnectionDropCount(),
            TcpConnection::ConnectionFailureCount());

        expect(TTestUtil::WaitUntil(
            [=] { return (AcceptThrottle::GetThrottle()->ConnectionDropCount() + TcpConnection::ConnectionFailureCount()) >= expectedConnectionDropCountMin; },
            TimeSpan::FromSeconds(3))) << fatal;

        Trace.WriteInfo(TraceType, "waiting for incoming connection count to drop below throttle");
        expect(TTestUtil::WaitUntil(
            [] { return AcceptThrottle::GetThrottle()->IncomingConnectionCount() < AcceptThrottle::GetThrottle()->Test_GetThrottle(); },
            TimeSpan::FromSeconds(3))) << fatal;

        expect(TTestUtil::WaitUntil(
                [=] { return ((TcpDatagramTransport const&)(*server)).Test_AcceptSuspended() == false; },
                TimeSpan::FromSeconds(30))) << fatal;

        server->Stop();

        for (auto const & client : clients)
        {
            client->Stop();
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IncomingConnectionThrottle_3Listeners()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        AcceptThrottle::GetThrottle()->Test_SetThrottle(21);
        auto restore = Common::OnScopeExit([] { AcceptThrottle::GetThrottle()->Test_SetThrottle(); });

        std::vector<IDatagramTransportSPtr> servers;
        Common::atomic_bool connectionFaultOnFirstListener(false);
        AutoResetEvent connectionFaulted;
        std::wstring testAction = TTestUtil::GetGuidAction();
        Common::atomic_long counter(0);
        AutoResetEvent receivedAllTracked;
        Common::atomic_long outgoingMsgTracked(0);
        for (int i = 0; i < 3; ++i)
        {
            auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            TTestUtil::SetMessageHandler(
                server,
                testAction,
                [&counter, &outgoingMsgTracked, &receivedAllTracked](MessageUPtr &, ISendTarget::SPtr const &) -> void
            {
                if (++counter == outgoingMsgTracked.load())
                    receivedAllTracked.Set();
            });

            server->SetConnectionFaultHandler([i, &connectionFaulted, &connectionFaultOnFirstListener](ISendTarget const &, ErrorCode) -> void
            {
                if (i == 0)
                {
                    connectionFaultOnFirstListener.store(true);
                }
                connectionFaulted.Set();
            });

            expect(server->Start().IsSuccess()) << fatal;
            servers.push_back(server);
        }

        std::vector<IDatagramTransportSPtr> clients;
        std::vector<ISendTarget::SPtr> targets;

        auto client = TcpDatagramTransport::CreateClient();
        expect(client->Start().IsSuccess()) << fatal;
        for (auto const & server : servers)
        {
            ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress());
            expect(target) << fatal;

            auto oneway(std::make_unique<Message>());
            oneway->Headers.Add(ActionHeader(testAction));
            oneway->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "client sending {0}", oneway->MessageId);
            client->SendOneWay(target, std::move(oneway));
            ++outgoingMsgTracked;

            targets.push_back(std::move(target));
        }

        // There should be no throttle so far
        expect(AcceptThrottle::GetThrottle()->ConnectionDropCount() == 0) << fatal;
        expect(TcpConnection::ConnectionFailureCount() == 0) << fatal;

        // Add more connections to the first listeners
        while (targets.size() < (AcceptThrottle::GetThrottle()->Test_GetThrottle() - 1))
        {
            auto client1 = TcpDatagramTransport::CreateClient();
            expect(client1->Start().IsSuccess()) << fatal;

            ISendTarget::SPtr target = client1->ResolveTarget(servers.front()->ListenAddress());
            expect(target) << fatal;

            auto oneway(std::make_unique<Message>());
            oneway->Headers.Add(ActionHeader(testAction));
            oneway->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "client sending {0}", oneway->MessageId);
            client1->SendOneWay(target, std::move(oneway));
            ++outgoingMsgTracked;

            targets.push_back(std::move(target));
            clients.push_back(std::move(client1));
        }

        // There should be no throttle so far
        expect(AcceptThrottle::GetThrottle()->ConnectionDropCount() == 0) << fatal;
        expect(TcpConnection::ConnectionFailureCount() == 0) << fatal;

        Trace.WriteInfo(TraceType, "messages sent previously should all be received as throttle will not be hit");
        expect(receivedAllTracked.WaitOne(TimeSpan::FromSeconds(3))) << fatal;

        Trace.WriteInfo(TraceType, "creating more cliens to the first listener to trigger throttle");
        for (unsigned int i = 0; i < AcceptThrottle::GetThrottle()->Test_GetThrottle() * 2; ++i)
        {
            auto client1 = TcpDatagramTransport::CreateClient();
            expect(client1->Start().IsSuccess()) << fatal;

            ISendTarget::SPtr target = client1->ResolveTarget(servers.front()->ListenAddress());
            expect(target) << fatal;

            auto oneway(std::make_unique<Message>());
            oneway->Headers.Add(ActionHeader(testAction));
            oneway->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "client1 sending {0}", oneway->MessageId);
            client1->SendOneWay(target, std::move(oneway));

            targets.push_back(std::move(target));
            clients.push_back(std::move(client1));
        }

        Trace.WriteInfo(TraceType, "waiting for throttle to abort connections on the first listener");
        expect(connectionFaulted.WaitOne(TimeSpan::FromSeconds(1))) << fatal;

        Trace.WriteInfo(TraceType, "connection faults should happen to the first listener at least");
        expect(connectionFaultOnFirstListener.load()) << fatal;

        Trace.WriteInfo(TraceType, "AcceptThrottle dump: {0}", *AcceptThrottle::GetThrottle());
        auto connectionGroups = AcceptThrottle::GetThrottle()->Test_ConnectionGroups();
        expect(connectionGroups.size() == servers.size()) << fatal;
        unsigned int totalConnectionInAllGroups = 0;
        for (auto const & connectionGroup : connectionGroups)
        {
            totalConnectionInAllGroups += static_cast<unsigned int>(connectionGroup.second.size());
        }

        expect(totalConnectionInAllGroups < AcceptThrottle::GetThrottle()->Test_GetThrottle()) << fatal;

        auto incomingCurrent = AcceptThrottle::GetThrottle()->IncomingConnectionCount();
        Trace.WriteInfo(TraceType, "incoming connection count = {0}", incomingCurrent);
        expect(incomingCurrent < (AcceptThrottle::GetThrottle()->Test_GetThrottle() + servers.size())) << fatal;

        auto expectedConnectionDropCountMin = targets.size() - AcceptThrottle::GetThrottle()->Test_GetThrottle() + 1;
        Trace.WriteInfo(
            TraceType,
            "expected connection drop count min = {0}, explicitDrop = {1}, implicitDropByAcceptSuspend= {2}",
            expectedConnectionDropCountMin,
            AcceptThrottle::GetThrottle()->ConnectionDropCount(),
            TcpConnection::ConnectionFailureCount());

        expect(TTestUtil::WaitUntil(
            [=] { return (AcceptThrottle::GetThrottle()->ConnectionDropCount() + TcpConnection::ConnectionFailureCount()) >= expectedConnectionDropCountMin; },
            TimeSpan::FromSeconds(3))) << fatal;

        Trace.WriteInfo(TraceType, "waiting for incoming connection count to drop below throttle");
        expect(TTestUtil::WaitUntil(
            [] { return AcceptThrottle::GetThrottle()->IncomingConnectionCount() < AcceptThrottle::GetThrottle()->Test_GetThrottle(); },
            TimeSpan::FromSeconds(3))) << fatal;

        for (auto const & server : servers)
        {
            expect(TTestUtil::WaitUntil(
                    [=] { return ((TcpDatagramTransport const&)(*server)).Test_AcceptSuspended() == false; },
                    TimeSpan::FromSeconds(30))) << fatal;

            server->Stop();
        }

        for (auto const & c : clients)
        {
            c->Stop();
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IncomingConnectionThrottle_ConcurrentClients()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        AcceptThrottle::GetThrottle()->Test_SetThrottle(16);
        auto saved2 = TransportConfig::GetConfig().TcpFastLoopbackEnabled;
        TransportConfig::GetConfig().TcpFastLoopbackEnabled = false;
        auto saved3 = TransportConfig::GetConfig().TcpListenBacklog;
        TransportConfig::GetConfig().TcpListenBacklog = 1;
        auto restore = Common::OnScopeExit([=]
        {
            AcceptThrottle::GetThrottle()->Test_SetThrottle();
            TransportConfig::GetConfig().TcpFastLoopbackEnabled = saved2;
            TransportConfig::GetConfig().TcpListenBacklog = saved3;
        });

        std::vector<IDatagramTransportSPtr> servers;
        AutoResetEvent connectionFaulted;
        std::wstring testAction = TTestUtil::GetGuidAction();
        for (int i = 0; i < 5; ++i)
        {
            auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            TTestUtil::SetMessageHandler(
                server,
                testAction,
                [](MessageUPtr &, ISendTarget::SPtr const &) -> void {});

            expect(server->Start().IsSuccess()) << fatal;
            servers.push_back(server);
        }

        ManualResetEvent shouldStart;
        Common::atomic_long completed(0);
        RwLock lock;
        std::vector<IDatagramTransportSPtr> clients;
        std::vector<ISendTarget::SPtr> targets;

        int processorCount = Environment::GetNumberOfProcessors();
        int clientThreadCount = (processorCount > 2) ? processorCount : 3;
        Trace.WriteInfo(TraceType, "client thread count = {0}", clientThreadCount);

#ifdef PLATFORM_UNIX
        const int round = 2; //LINUXTODO, increase this
#else
        const int round = 20;
#endif

        for (int i = 0; i < clientThreadCount; ++i)
        {
            Threadpool::Post([&]
            {
                Trace.WriteInfo(TraceType, "client thread waiting to start");
                shouldStart.WaitOne();

                for (int i = 0; i < round ; ++i)
                {
                    auto client = TcpDatagramTransport::CreateClient();
                    client->SetKeepAliveTimeout(TimeSpan::FromSeconds(1));
                    expect(client->Start().IsSuccess()) << fatal;

                    for (auto const & server : servers)
                    {
                        ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress());
                        expect(target) << fatal;

                        auto oneway(std::make_unique<Message>());
                        oneway->Headers.Add(ActionHeader(testAction));
                        oneway->Headers.Add(MessageIdHeader());
                        client->SendOneWay(target, std::move(oneway));

                        {
                            AcquireWriteLock grab(lock);
                            targets.push_back(std::move(target));
                        }
                    }

                    {
                        AcquireWriteLock grab(lock);
                        clients.push_back(std::move(client));
                    }

                    std::this_thread::yield();
                }

                ++completed;
            });
        }

        Trace.WriteInfo(TraceType, "start clients");
        shouldStart.Set();

        Trace.WriteInfo(TraceType, "wait for all clients to complete");
        expect(TTestUtil::WaitUntil(
            [&] { return completed.load() == clientThreadCount; },
            TimeSpan::FromMinutes(1))) << fatal;

        Trace.WriteInfo(TraceType, "AcceptThrottle dump: {0}", *AcceptThrottle::GetThrottle());
        auto connectionGroups = AcceptThrottle::GetThrottle()->Test_ConnectionGroups();
        expect(connectionGroups.size() <= servers.size()) << fatal;
        unsigned int totalConnectionInAllGroups = 0;
        for (auto const & connectionGroup : connectionGroups)
        {
            totalConnectionInAllGroups += static_cast<unsigned int>(connectionGroup.second.size());
        }

        expect(totalConnectionInAllGroups < AcceptThrottle::GetThrottle()->Test_GetThrottle()) << fatal;

        auto incomingCurrent = AcceptThrottle::GetThrottle()->IncomingConnectionCount();
        Trace.WriteInfo(TraceType, "incoming connection count = {0}", incomingCurrent);
        expect(incomingCurrent < (AcceptThrottle::GetThrottle()->Test_GetThrottle() + servers.size())) << fatal;

        auto expectedConnectionDropCountMin = targets.size() - AcceptThrottle::GetThrottle()->Test_GetThrottle() + 1;
        Trace.WriteInfo(
            TraceType,
            "expected connection drop count min = {0}, explicitDrop = {1}, ConnectionFailureCount = {2}",
            expectedConnectionDropCountMin,
            AcceptThrottle::GetThrottle()->ConnectionDropCount(),
            TcpConnection::ConnectionFailureCount());

        expect(TTestUtil::WaitUntil([=]
                {
                    Trace.WriteInfo(
                        TraceType,
                        "ConnectionDropCount = {0}, ConnectionFailureCount = {1}",
                        AcceptThrottle::GetThrottle()->ConnectionDropCount(),
                        TcpConnection::ConnectionFailureCount());

                    return (AcceptThrottle::GetThrottle()->ConnectionDropCount() + TcpConnection::ConnectionFailureCount()) >= expectedConnectionDropCountMin;
                },
                TimeSpan::FromSeconds(60))) << fatal;

        Trace.WriteInfo(TraceType, "waiting for incoming connection count to drop below throttle");
        expect(TTestUtil::WaitUntil(
            [] { return AcceptThrottle::GetThrottle()->IncomingConnectionCount() < AcceptThrottle::GetThrottle()->Test_GetThrottle(); },
            TimeSpan::FromSeconds(60))) << fatal;

        Trace.WriteInfo(TraceType, "clean up");
        for (auto const & server : servers)
        {
            expect(TTestUtil::WaitUntil(
                    [=] { return ((TcpDatagramTransport const&)(*server)).Test_AcceptSuspended() == false; },
                    TimeSpan::FromSeconds(30))) << fatal;

            server->Stop();
        }

        for (auto const & client : clients)
        {
            client->Stop();
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IncomingConnectionThrottle_RandomClients()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        AcceptThrottle::GetThrottle()->Test_SetThrottle(16);
        auto saved2 = TransportConfig::GetConfig().TcpFastLoopbackEnabled;
        TransportConfig::GetConfig().TcpFastLoopbackEnabled = false;
        auto restore = Common::OnScopeExit([=]
        {
            AcceptThrottle::GetThrottle()->Test_SetThrottle();
            TransportConfig::GetConfig().TcpFastLoopbackEnabled = saved2;
        });

        std::vector<IDatagramTransportSPtr> servers;
        AutoResetEvent connectionFaulted;
        std::wstring testAction = TTestUtil::GetGuidAction();
        for (int i = 0; i < 5; ++i)
        {
            auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            TTestUtil::SetMessageHandler(
                server,
                testAction,
                [](MessageUPtr &, ISendTarget::SPtr const &) -> void {});

            expect(server->Start().IsSuccess()) << fatal;
            servers.push_back(server);
        }

        ManualResetEvent shouldStart;
        Common::atomic_long completed(0);
        RwLock lock;
        std::vector<IDatagramTransportSPtr> clients;
        std::vector<ISendTarget::SPtr> targets;

        int processorCount = Environment::GetNumberOfProcessors();
        int clientThreadCount = (processorCount > 2) ? processorCount : 3;
        Trace.WriteInfo(TraceType, "client thread count = {0}", clientThreadCount);

        for (int i = 0; i < clientThreadCount; ++i)
        {
            Threadpool::Post([&]
            {
                Trace.WriteInfo(TraceType, "client thread waiting to start");
                shouldStart.WaitOne();

                Random r;
                for (int i = 0; i < 100; ++i)
                {
                    auto client = TcpDatagramTransport::CreateClient();
                    client->SetKeepAliveTimeout(TimeSpan::FromSeconds(1));
                    expect(client->Start().IsSuccess()) << fatal;

                    ISendTarget::SPtr target = client->ResolveTarget(servers[r.Next(0, static_cast<int>(servers.size()))]->ListenAddress());
                    expect(target) << fatal;

                    auto oneway(std::make_unique<Message>());
                    oneway->Headers.Add(ActionHeader(testAction));
                    oneway->Headers.Add(MessageIdHeader());
                    client->SendOneWay(target, std::move(oneway));

                    {
                        AcquireWriteLock grab(lock);
                        targets.push_back(std::move(target));
                        clients.push_back(std::move(client));
                    }

                    std::this_thread::yield();
                }

                ++completed;
            });
        }

        Trace.WriteInfo(TraceType, "start clients");
        shouldStart.Set();

        Trace.WriteInfo(TraceType, "wait for all clients to complete");
        auto w = TTestUtil::WaitUntil(
            [&] { return completed.load() == clientThreadCount; },
            TimeSpan::FromMinutes(1));

        expect(w) << fatal;

        Trace.WriteInfo(TraceType, "AcceptThrottle dump: {0}", *AcceptThrottle::GetThrottle());
        auto connectionGroups = AcceptThrottle::GetThrottle()->Test_ConnectionGroups();
        expect(connectionGroups.size() <= servers.size()) << fatal;
        unsigned int totalConnectionInAllGroups = 0;
        for (auto const & connectionGroup : connectionGroups)
        {
            totalConnectionInAllGroups += static_cast<unsigned int>(connectionGroup.second.size());
        }

        expect(totalConnectionInAllGroups < AcceptThrottle::GetThrottle()->Test_GetThrottle()) << fatal;

        auto incomingCurrent = AcceptThrottle::GetThrottle()->IncomingConnectionCount();
        Trace.WriteInfo(TraceType, "incoming connection count = {0}", incomingCurrent);
        expect(incomingCurrent < (AcceptThrottle::GetThrottle()->Test_GetThrottle() + servers.size())) << fatal;

        auto expectedConnectionDropCountMin = targets.size() - AcceptThrottle::GetThrottle()->Test_GetThrottle() + 1;
        Trace.WriteInfo(
            TraceType,
            "expected connection drop count min = {0}, explicitDrop = {1}, implicitDropByAcceptSuspend= {2}",
            expectedConnectionDropCountMin,
            AcceptThrottle::GetThrottle()->ConnectionDropCount(),
            TcpConnection::ConnectionFailureCount());

        expect(TTestUtil::WaitUntil([=]
                {
                    for (auto const & client : clients)
                    {
                        ((TcpDatagramTransport&)(*client)).ValidateConnections();
                    }

                    Trace.WriteInfo(
                        TraceType,
                        "ConnectionDropCount = {0}, ConnectionFailureCount = {1}",
                        AcceptThrottle::GetThrottle()->ConnectionDropCount(),
                        TcpConnection::ConnectionFailureCount());

                    return (AcceptThrottle::GetThrottle()->ConnectionDropCount() + TcpConnection::ConnectionFailureCount()) >= expectedConnectionDropCountMin;
                },
                TimeSpan::FromSeconds(60))) << fatal;

        Trace.WriteInfo(TraceType, "waiting for incoming connection count to drop below throttle");
        expect(TTestUtil::WaitUntil(
            [] { return AcceptThrottle::GetThrottle()->IncomingConnectionCount() < AcceptThrottle::GetThrottle()->Test_GetThrottle(); },
            TimeSpan::FromSeconds(60))) << fatal;

        Trace.WriteInfo(TraceType, "clean up");
        targets.clear();

        for (auto const & server : servers)
        {
            expect(TTestUtil::WaitUntil(
                    [=] { return ((TcpDatagramTransport const&)(*server)).Test_AcceptSuspended() == false; },
                    TimeSpan::FromSeconds(30))) << fatal;
            server->Stop();
        }

        for (auto const & client : clients)
        {
            client->Stop();
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TargetInstanceTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "test TargetDown on inbound send target");
        {
            auto node1 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node1->SetInstance(10000);

            auto node2 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node2->SetInstance(20000);

            ISendTarget::SPtr inboundSendTarget;
            std::wstring testAction = TTestUtil::GetGuidAction();
            TTestUtil::SetMessageHandler(
                node2,
                testAction,
                [testAction, &inboundSendTarget, &node1, &node2] (MessageUPtr & message, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node2 received {0} from {1} at {2}",
                        message->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node1->ListenAddress()) << fatal;
                    inboundSendTarget = target;

                    // reply
                    auto reply = std::make_unique<Message>();
                    reply->Headers.Add(ActionHeader(testAction));
                    reply->Headers.Add(RelatesToHeader(message->MessageId));
                    Trace.WriteInfo(
                        TraceType,
                        "node2 sending reply {0} to {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());
                    node2->SendOneWay(target, std::move(reply));
                });

            expect(node2->Start().IsSuccess()) << fatal;

            AutoResetEvent replyReceived(false);
            TTestUtil::SetMessageHandler(
                node1,
                testAction,
                [&replyReceived, &node2] (MessageUPtr & reply, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node1 received {0} from {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node2->ListenAddress()) << fatal;
                    replyReceived.Set();
                });

            expect(node1->Start().IsSuccess()) << fatal;

            auto outboundSendTarget = node1->ResolveTarget(node2->ListenAddress());
            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);

            Trace.WriteInfo(TraceType, "wait for node1 getting ListenInstance from node2, which comes before reply");
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);

            Trace.WriteInfo(TraceType, "TargetDown with older instance will not work");
            inboundSendTarget->TargetDown(node1->Instance() - 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);

            Trace.WriteInfo(TraceType, "TargetDown with current instance should close the connection");
            inboundSendTarget->TargetDown(node1->Instance());
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 0);

            Trace.WriteInfo(TraceType, "Request after incrementing node1 instance");
            node1->SetInstance(node1->Instance() + 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 0);
            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        }

        Trace.WriteInfo(TraceType, "test TargetDown on outbound send target");
        {
            auto node1 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node1->SetInstance(10000);

            auto node2 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node2->SetInstance(20000);

            ISendTarget::SPtr inboundSendTarget;
            std::wstring testAction = TTestUtil::GetGuidAction();
            TTestUtil::SetMessageHandler(
                node2,
                testAction,
                [testAction, &inboundSendTarget, &node1, &node2] (MessageUPtr & message, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node2 received {0} from {1} at {2}",
                        message->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node1->ListenAddress()) << fatal;
                    inboundSendTarget = target;

                    // reply
                    auto reply = std::make_unique<Message>();
                    reply->Headers.Add(ActionHeader(testAction));
                    reply->Headers.Add(RelatesToHeader(message->MessageId));
                    Trace.WriteInfo(
                        TraceType,
                        "node2 sending reply {0} to {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());
                    node2->SendOneWay(target, std::move(reply));
                });

            expect(node2->Start().IsSuccess()) << fatal;

            AutoResetEvent replyReceived(false);
            TTestUtil::SetMessageHandler(
                node1,
                testAction,
                [&replyReceived, &node2] (MessageUPtr & reply, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node1 received {0} from {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node2->ListenAddress()) << fatal;
                    replyReceived.Set();
                });

            expect(node1->Start().IsSuccess()) << fatal;

            auto outboundSendTarget = node1->ResolveTarget(node2->ListenAddress());
            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);

            Trace.WriteInfo(TraceType, "wait for node1 getting ListenInstance from node2, which comes before reply");
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);

            Trace.WriteInfo(TraceType, "TargetDown with older instance will not work");
            outboundSendTarget->TargetDown(node2->Instance() - 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);

            Trace.WriteInfo(TraceType, "TargetDown with newer instance should close the connection");
            outboundSendTarget->TargetDown(node2->Instance() + 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 0);

            Trace.WriteInfo(TraceType, "Request after updating node2 instance to an even larger value");
            node2->SetInstance(node2->Instance() + 2);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 0);
            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        }

        Trace.WriteInfo(TraceType, "test ResolveTarget with different instances on outboundTarget");
        {
            auto node1 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node1->SetInstance(10000);

            auto node2 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node2->SetInstance(20000);

            ISendTarget::SPtr inboundSendTarget;
            std::wstring testAction = TTestUtil::GetGuidAction();
            TTestUtil::SetMessageHandler(
                node2,
                testAction,
                [testAction, &inboundSendTarget, &node1, &node2] (MessageUPtr & message, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node2 received {0} from {1} at {2}",
                        message->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node1->ListenAddress()) << fatal;
                    inboundSendTarget = target;

                    // reply
                    auto reply = std::make_unique<Message>();
                    reply->Headers.Add(ActionHeader(testAction));
                    reply->Headers.Add(RelatesToHeader(message->MessageId));
                    Trace.WriteInfo(
                        TraceType,
                        "node2 sending reply {0} to {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());
                    node2->SendOneWay(target, std::move(reply));
                });

            expect(node2->Start().IsSuccess()) << fatal;

            AutoResetEvent replyReceived(false);
            TTestUtil::SetMessageHandler(
                node1,
                testAction,
                [&replyReceived, &node2] (MessageUPtr & reply, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node1 received {0} from {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node2->ListenAddress()) << fatal;
                    replyReceived.Set();
                });

            expect(node1->Start().IsSuccess()) << fatal;

            auto outboundSendTarget = node1->ResolveTarget(node2->ListenAddress());
            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);

            Trace.WriteInfo(TraceType, "wait for node1 getting ListenInstance from node2, which comes before reply");
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);

            Trace.WriteInfo(TraceType, "resolve with older instance, the connections should be still up");
            auto resolveWithOlderInstance = node1->ResolveTarget(node2->ListenAddress(), L"", node2->Instance() - 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);

            Trace.WriteInfo(TraceType, "resolve with current instance, the connections should be still up");
            auto resolveWithCurrentInstance = node1->ResolveTarget(node2->ListenAddress(), L"", node2->Instance());

            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);

            Trace.WriteInfo(TraceType, "resolve with newer instance, the connections should be down");
            auto resolveWithNewerInstance = node1->ResolveTarget(node2->ListenAddress(), L"", node2->Instance() + 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 0);

            Trace.WriteInfo(TraceType, "New request after incrementing node2 instance");
            node2->SetInstance(node2->Instance() + 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 0);
            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        }

        Trace.WriteInfo(TraceType, "test ResolveTarget with different instances on inboundTarget");
        {
            auto node1 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node1->SetInstance(10000);
            auto node2 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
            node2->SetInstance(20000);

            ISendTarget::SPtr inboundSendTarget;
            std::wstring testAction = TTestUtil::GetGuidAction();
            TTestUtil::SetMessageHandler(
                node2,
                testAction,
                [testAction, &inboundSendTarget, &node1, &node2] (MessageUPtr & message, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node2 received {0} from {1} at {2}",
                        message->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node1->ListenAddress()) << fatal;
                    inboundSendTarget = target;

                    // reply
                    auto reply = std::make_unique<Message>();
                    reply->Headers.Add(ActionHeader(testAction));
                    reply->Headers.Add(RelatesToHeader(message->MessageId));
                    Trace.WriteInfo(
                        TraceType,
                        "node2 sending reply {0} to {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());
                    node2->SendOneWay(target, std::move(reply));
                });

            AutoResetEvent replyReceived(false);
            TTestUtil::SetMessageHandler(
                node1,
                testAction,
                [&replyReceived, &node2] (MessageUPtr & reply, ISendTarget::SPtr const & target)
                {
                    Trace.WriteInfo(
                        TraceType,
                        "node1 received {0} from {1} at {2}",
                        reply->TraceId(), TextTracePtrAs(target.get(), ISendTarget), target->Address());

                    expect(target->Address() == node2->ListenAddress()) << fatal;
                    replyReceived.Set();
                });

            expect(node1->Start().IsSuccess()) << fatal;
            expect(node2->Start().IsSuccess()) << fatal;

            auto outboundSendTarget = node1->ResolveTarget(node2->ListenAddress());

            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);
            Trace.WriteInfo(TraceType, "wait for node1 getting ListenInstance from node2, which comes before reply");
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);

            Trace.WriteInfo(TraceType, "resolve with older instance, the connections should be still up");
            auto resolveWithOlderInstance = node2->ResolveTarget(node1->ListenAddress(), L"", node1->Instance() - 1);

            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);

            Trace.WriteInfo(TraceType, "resolve with current instance, the connections should be still up");
            auto resolveWithCurrentInstance = node2->ResolveTarget(
                node1->ListenAddress(), L"", node1->Instance());

            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 1);

            Trace.WriteInfo(TraceType, "resolve with newer instance, the connections should be down");
            auto resolveWithNewerInstance = node2->ResolveTarget(node1->ListenAddress(), L"", node1->Instance() + 1);
            TargetInstanceTestCheckConnecitonCount(inboundSendTarget, L"inbound", 0);

            Trace.WriteInfo(TraceType, "Request after updating node1 instance to an even larger value");
            node1->SetInstance(node1->Instance() + 1);
            TargetInstanceTestCheckConnecitonCount(outboundSendTarget, L"outbound", 0);
            TargetInstanceTestSendRequest(node1, outboundSendTarget, testAction);
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ReceiveThreadDeadlockDetectionTest1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ReceiveThreadDeadlockDetectionTest(SecurityProvider::None);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifndef PLATFORM_UNIX
    void Cases::ReceiveThreadDeadlockDetectionTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ReceiveThreadDeadlockDetectionTest(SecurityProvider::Ssl);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ReceiveThreadDeadlockDetectionTest3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ReceiveThreadDeadlockDetectionTest(SecurityProvider::Negotiate);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }
#endif

    void Cases::ListenEndpointTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        TransportConfig & config = TransportConfig::GetConfig();

        std::wstring resolveOptionSaved = config.ResolveOption;
        config.ResolveOption = L"unspecified";
        Trace.WriteInfo(TraceType, "test with resolve type {0}", config.ResolveOption);

        {
            auto transport = TcpDatagramTransport::Create(L"127.0.0.1:0", L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(listenEndpoints.size() == 1) << fatal;
            expect(listenEndpoints[0].IsLoopback()) << fatal;
        }

        {
            auto transport = TcpDatagramTransport::Create(L"[::1]:0", L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(listenEndpoints.size() == 1) << fatal;
            expect(listenEndpoints[0].IsLoopback()) << fatal;
        }

        {
            auto transport = TcpDatagramTransport::Create(L"localhost:0", L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(!(listenEndpoints.empty())) << fatal;
            for (auto iter = listenEndpoints.cbegin(); iter != listenEndpoints.cend(); ++ iter)
            {
                expect(!(listenEndpoints.empty())) << fatal;
                for (auto iter1 = listenEndpoints.cbegin(); iter1 != listenEndpoints.cend(); ++ iter1)
                {
                    expect(iter1->IsLoopback()) << fatal;
                }
            }
        }

        std::wstring hostname;
        expect(TcpTransportUtility::GetLocalFqdn(hostname).IsSuccess()) << fatal;
        std::wstring hostnameAddress = hostname + L":0";
        {
            auto transport = TcpDatagramTransport::Create(hostnameAddress, L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(!(listenEndpoints.empty())) << fatal;
            for (auto iter = listenEndpoints.cbegin(); iter != listenEndpoints.cend(); ++ iter)
            {
                if (iter->IsIPv4())
                {
                    expect(iter->EqualAddress(IPv4AnyAddress)) << fatal;
                }
                else if (iter->IsIPv6())
                {
                    expect(iter->EqualAddress(IPv6AnyAddress)) << fatal;
                }
            }
        }

        config.ResolveOption = L"ipv4";
        Trace.WriteInfo(TraceType, "test with resolve type {0}", config.ResolveOption);

        {
            auto transport = TcpDatagramTransport::Create(L"127.0.0.1:0", L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(listenEndpoints.size() == 1) << fatal;
            expect(listenEndpoints[0].IsIPv4()) << fatal;
            expect(listenEndpoints[0].IsLoopback()) << fatal;
        }

        {
            auto transport = TcpDatagramTransport::Create(L"localhost:0", L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(!(listenEndpoints.empty())) << fatal;
            for (auto iter = listenEndpoints.cbegin(); iter != listenEndpoints.cend(); ++ iter)
            {
                expect(!(listenEndpoints.empty())) << fatal;
                for (auto iter1 = listenEndpoints.cbegin(); iter1 != listenEndpoints.cend(); ++ iter1)
                {
                    expect(iter1->IsIPv4()) << fatal;
                    expect(iter1->IsLoopback()) << fatal;
                }
            }
        }

        {
            auto transport = TcpDatagramTransport::Create(hostnameAddress, L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(!(listenEndpoints.empty())) << fatal;
            for (auto iter = listenEndpoints.cbegin(); iter != listenEndpoints.cend(); ++ iter)
            {
                expect(iter->IsIPv4()) << fatal;

                expect(iter->EqualAddress(IPv4AnyAddress)) << fatal;
            }
        }

        config.ResolveOption = L"ipv6";
        Trace.WriteInfo(TraceType, "test with resolve type {0}", config.ResolveOption);

        {
            auto transport = TcpDatagramTransport::Create(L"[::1]:0", L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(listenEndpoints.size() == 1) << fatal;
            expect(listenEndpoints[0].IsIPv6()) << fatal;
            expect(listenEndpoints[0].IsLoopback()) << fatal;
        }

#ifndef PLATFORM_UNIX //LINUXTODO Xubuntu maps ::1 to ipv6-localhost, need to check if this is true for other distros 
        {
            auto transport = TcpDatagramTransport::Create(L"localhost:0", L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(!(listenEndpoints.empty())) << fatal;
            for (auto iter = listenEndpoints.cbegin(); iter != listenEndpoints.cend(); ++ iter)
            {
                expect(!(listenEndpoints.empty())) << fatal;
                for (auto iter1 = listenEndpoints.cbegin(); iter1 != listenEndpoints.cend(); ++ iter1)
                {
                    Trace.WriteInfo(TraceType, "localhost endpoint: {0}", *iter1); 
                    expect(iter1->IsIPv6()) << fatal;
                    expect(iter1->IsLoopback()) << fatal;
                }
            }
        }

        {
            auto transport = TcpDatagramTransport::Create(hostnameAddress, L"");
            expect(transport->Start().IsSuccess()) << fatal;
            std::vector<Endpoint> listenEndpoints = transport->Test_ListenEndpoints();

            expect(!(listenEndpoints.empty())) << fatal;
            for (auto iter = listenEndpoints.cbegin(); iter != listenEndpoints.cend(); ++ iter)
            {
                expect(iter->IsIPv6()) << fatal;
                expect(iter->EqualAddress(IPv6AnyAddress)) << fatal;
            }
        }
#endif

        config.ResolveOption = resolveOptionSaved;
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ConcurrentClientStart()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto client = DatagramTransportFactory::CreateTcpClient();

        atomic_uint64 count(32);
        AutoResetEvent completed(false);
        for(auto startCount = count.load(); startCount > 0; --startCount)
        {
            Threadpool::Post([&]
            {
                auto error = client->Start();
                Trace.WriteInfo(TraceType, "start returned {0}", error);
                expect(error.IsSuccess() || error.IsError(ErrorCodeValue::InvalidState)) << fatal;
                if (--count == 0)
                {
                    completed.Set();
                }
            });
        }

        expect(completed.WaitOne(TimeSpan::FromSeconds(10))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TargetIdentityTest()
    {
        auto transport = TcpDatagramTransport::CreateClient();
        expect(transport->Start().IsSuccess()) << fatal;

        auto target1 = transport->ResolveTarget(L"localhost:20000", L"");
        expect(target1) << fatal;

        auto target2 = transport->ResolveTarget(L"localhost:20000", L"");
        expect(target2) << fatal;
        expect(target2 == target1) << fatal;

        auto target3 = transport->ResolveTarget(L"localhost:20000/blahblah", L"");
        expect(target3) << fatal;
        expect(target3 == target1) << fatal;

        auto target4 = transport->ResolveTarget(L"localhost:20001", L"");
        expect(target4) << fatal;
        expect(!(target4 == target1)) << fatal;

        auto target5 = transport->ResolveTarget(L"10.0.0.1:20000", L"");
        expect(target5) << fatal;
        expect(!(target5 == target1)) << fatal;

        auto target6 = transport->ResolveTarget(L"www.bing.com:80", L"");
        expect(target6) << fatal;

        auto target7 = transport->ResolveTarget(L"WWW.Bing.com:80", L"");
        expect(target7) << fatal;
        expect(target6 == target7) << fatal;

        expect(static_cast<TcpDatagramTransport*>(transport.get())->SendTargetCount() == 4) << fatal;

        transport->Stop();
    }

    void Cases::IdleTimeoutTestBasic()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        IdleTimeoutTest(true, false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IdleTimeoutTestWithExternalRefCount()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        IdleTimeoutTest(true, true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpGracefulShutdownByClient()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

#ifdef DBG
        // The counters are process-wide; an earlier test may still be draining sockets.
        expect(TTestUtil::WaitUntil([] { return TcpConnection::GetObjCount() == 0; }, TimeSpan::FromSeconds(3))) << fatal;
        auto sendShutdownBefore = TcpConnection::socketSendShutdownCount_.load();
        auto receiveDrainedBefore = TcpConnection::socketReceiveDrainedCount_.load();
#endif

        auto client = TcpDatagramTransport::CreateClient();
        expect(client->Start().IsSuccess()) << fatal;

        auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        std::wstring testAction = TTestUtil::GetGuidAction();
        AutoResetEvent messageReceived;
        TTestUtil::SetMessageHandler(
            server,
            testAction,
            [testAction, &messageReceived](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "server received message {0} from {1}", msg->TraceId(), st->Address());
            messageReceived.Set();
        });

        expect(server->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress());
        expect(target) << fatal;

        auto oneway(std::make_unique<Message>());
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());
        Trace.WriteInfo(TraceType, "client sending {0}", oneway->MessageId);
        client->SendOneWay(target, std::move(oneway));

        Trace.WriteInfo(TraceType, "waiting for messageReceived");
        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(5));
        expect(receivedMessageOne) << fatal;

        Trace.WriteInfo(TraceType, "closing the connection from client side");
        target->Reset();

        Trace.WriteInfo(TraceType, "waiting for connection object destruction");
        expect(TTestUtil::WaitUntil([] { return TcpConnection::GetObjCount() == 0; }, TimeSpan::FromSeconds(3))) << fatal;

#ifdef DBG
        auto sendShutdownAfter = TcpConnection::socketSendShutdownCount_.load();
        auto receiveDrainedAfter = TcpConnection::socketReceiveDrainedCount_.load();

        expect(sendShutdownAfter - sendShutdownBefore == 2) << fatal;
        expect(receiveDrainedAfter - receiveDrainedBefore == 2) << fatal;
#endif

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpGracefulShutdownByServer()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

#ifdef DBG
        expect(TTestUtil::WaitUntil([] { return TcpConnection::GetObjCount() == 0; }, TimeSpan::FromSeconds(3))) << fatal;
        auto sendShutdownBefore = TcpConnection::socketSendShutdownCount_.load();
        auto receiveDrainedBefore = TcpConnection::socketReceiveDrainedCount_.load();
#endif

        auto client = TcpDatagramTransport::CreateClient();
        expect(client->Start().IsSuccess()) << fatal;

        auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        std::wstring testAction = TTestUtil::GetGuidAction();
        AutoResetEvent messageReceived;
        TTestUtil::SetMessageHandler(
            server,
            testAction,
            [testAction, &messageReceived](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "server received message {0} from {1}", msg->TraceId(), st->Address());
            messageReceived.Set();

            Trace.WriteInfo(TraceType, "closing the connection from server side");
            st->Reset();
        });

        expect(server->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress());
        expect(target) << fatal;

        auto oneway(std::make_unique<Message>());
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());
        Trace.WriteInfo(TraceType, "client sending {0}", oneway->MessageId);
        client->SendOneWay(target, std::move(oneway));

        Trace.WriteInfo(TraceType, "waiting for messageReceived");
        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(5));
        expect(receivedMessageOne) << fatal;

        Trace.WriteInfo(TraceType, "waiting for connection object destruction");
        expect(TTestUtil::WaitUntil([] { return TcpConnection::GetObjCount() == 0; }, TimeSpan::FromSeconds(3))) << fatal;

#ifdef DBG
        auto sendShutdownAfter = TcpConnection::socketSendShutdownCount_.load();
        auto receiveDrainedAfter = TcpConnection::socketReceiveDrainedCount_.load();

        expect(sendShutdownAfter - sendShutdownBefore == 2) << fatal;
        expect(receiveDrainedAfter - receiveDrainedBefore == 2) << fatal;
#endif

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }


    void Cases::SimpleIPv4TcpTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(TTestUtil::GetListenAddress(), TTestUtil::GetListenAddress());
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleIPv6TcpTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(
            TTestUtil::GetListenAddress(ListenAddressType::LoopbackIpv6),
            TTestUtil::GetListenAddress(L"[0:0:0:0:0:0:0:1]"));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithLocalhost()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(L"localhost:0", L"localhost:0"); // Test dynamic listen port
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithLocalhost1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(TTestUtil::GetListenAddress(ListenAddressType::Localhost), TTestUtil::GetListenAddress(ListenAddressType::Localhost));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithLocalhost2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(L"localhost:0", L"127.0.0.1:0"); // Test dynamic listen port
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithLocalhost3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(TTestUtil::GetListenAddress(ListenAddressType::LoopbackIpv4), TTestUtil::GetListenAddress(ListenAddressType::Localhost));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithLocalFqdn()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        std::wstring thisHost;
        expect(TcpTransportUtility::GetLocalFqdn(thisHost).IsSuccess()) << fatal;
        thisHost += L":0";
        SimpleTcpTest(thisHost, thisHost);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithLocalFqdnResolvedToIPv4Only()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        TransportConfig & config = TransportConfig::GetConfig();
        std::wstring savedResolveOption = config.ResolveOption;
        config.ResolveOption = L"ipv4";
        auto restore = Common::OnScopeExit([&] { config.ResolveOption = savedResolveOption; });

        SimpleTcpTest(TTestUtil::GetListenAddress(ListenAddressType::Fqdn), TTestUtil::GetListenAddress(ListenAddressType::Fqdn));

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

//LINUXTODO
#ifndef PLATFORM_UNIX
    void Cases::SimpleTcpTestWithLocalFqdnResolvedToIPv6Only()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        TransportConfig & config = TransportConfig::GetConfig();
        std::wstring savedResolveOption = config.ResolveOption;
        config.ResolveOption = L"ipv6";
        KFinally([&] { config.ResolveOption = savedResolveOption; });

        SimpleTcpTest(TTestUtil::GetListenAddress(ListenAddressType::Fqdn), TTestUtil::GetListenAddress(ListenAddressType::Fqdn));

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }
#endif

    void Cases::MixedAddressTestWithIPv4Receiver()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(L"[::1]:0", L"127.0.0.1:0");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::MixedAddressTestWithIPv6Receiver()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(L"127.0.0.1:0", L"[::1]:0");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TestListenPort0WithIPv6()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(L"[::1]:0", L"[::1]:0");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TestListenPort0WithIPv4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SimpleTcpTest(L"127.0.0.1:0", L"127.0.0.1:0");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::DrainCompleteTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        this->DrainTest(1024*1024, true, TimeSpan::FromMinutes(5));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::DrainFailTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        this->DrainTest(10*1024*1024, false, TimeSpan::FromSeconds(0));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::DrainFailTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        this->DrainTest(1024 * 1024, false, TimeSpan::FromMilliseconds(1000));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::BindToSameAddress()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring ipv4Address = TTestUtil::GetListenAddress(ListenAddressType::LoopbackIpv4);
        std::wstring ipv6Address = TTestUtil::GetListenAddress(ListenAddressType::LoopbackIpv6);

        auto ipv4Sender1 = TcpDatagramTransport::Create(ipv4Address);
        expect(ipv4Sender1->Start().IsSuccess()) << fatal;

        auto ipv4Sender2 = TcpDatagramTransport::Create(ipv4Address);
        expect(!(ipv4Sender2->Start().IsSuccess())) << fatal;

        auto ipv6Sender1 = TcpDatagramTransport::Create(ipv6Address);
        expect(ipv6Sender1->Start().IsSuccess()) << fatal;

        auto ipv6Sender2 = TcpDatagramTransport::Create(ipv6Address);
        expect(!(ipv6Sender2->Start().IsSuccess())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithAbortInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent replyReceived;
        sender->SetMessageHandler([&replyReceived, &sender](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got a message");

            sender->Stop();

            replyReceived.Set();
        });

        AutoResetEvent messageReceived;
        receiver->SetMessageHandler([&receiver, &sender, &messageReceived](MessageUPtr &, ISendTarget::SPtr const & target) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message");

            receiver->SendOneWay(target, std::make_unique<Message>());

            std::this_thread::sleep_for(std::chrono::seconds(1));

            receiver->Stop();

            messageReceived.Set();
        });

        expect(sender->Start().IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        auto target = sender->ResolveTarget(receiver->ListenAddress());

        TcpTestMessage body(L"Message message message message oh yeah");
        auto oneway(std::make_unique<Message>(body));
        sender->SendOneWay(target, std::move(oneway));

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        bool receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedReplyOne) << fatal;

        std::this_thread::sleep_for(std::chrono::seconds(3)); // wait for the Receiver to react to the connection break

        target.reset();
        expect(sender->SendTargetCount() == 0) << fatal;
        expect(receiver->SendTargetCount() == 0) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SimpleTcpTestWithUserBuffer()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto myString = std::wstring(L"Message message message message oh yeah");

        AutoResetEvent replyReceived;
        sender->SetMessageHandler([&replyReceived](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got a message");

            replyReceived.Set();
        });

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&receiver, &sender, &messageReceived, &myString](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", sender->ListenAddress(), st->Address());

                expect(sender->ListenAddress() == st->Address()) << fatal;

                std::vector<const_buffer> buffers;
                message->GetBody(buffers);

                std::size_t bufferSizeTotal = buffers[0].size();
                for (int i = 1; i < buffers.size(); ++ i)
                {
                    bufferSizeTotal += buffers[i].size();
                }

                expect(message->SerializedBodySize() == bufferSizeTotal) << fatal;

                std::size_t offset = 0;
                auto stringBuffer = reinterpret_cast<std::byte const *>(myString.c_str());
                for (int i = 0; i < buffers.size(); ++ i)
                {
                    expect(memcmp(stringBuffer + offset, buffers[i].data(), buffers[i].size()) == 0) << fatal;
                    offset += buffers[i].size();
                }

                messageReceived.Set();

                // ping back
                receiver->SendOneWay(st, std::make_unique<Message>());
            });

        expect(sender->Start().IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        bool receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(1));
        expect(!(receivedReplyOne)) << fatal;

        AutoResetEvent messageSent(false);

        std::vector<const_buffer> buffers;
        const_buffer myBuffer(myString.c_str(), myString.size() * 2 + 2);
        buffers.push_back(myBuffer);

        auto oneway = std::make_unique<Message>(buffers,
            [&myString, &messageSent](std::vector<const_buffer> const & buffers, void * state)
            {
                expect(state == &myString) << fatal;
                expect(buffers.size() == 1) << fatal;
                expect(buffers[0].data() == reinterpret_cast<std::byte const*>(myString.c_str())) << fatal;

                std::wstring receiverString(reinterpret_cast<wchar_t const*>(buffers[0].data()));

                expect(receiverString == myString) << fatal;
                expect(receiverString.c_str() != myString.c_str()) << fatal;

                messageSent.Set();
            },
            &myString);

        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());
        sender->SendOneWay(target, std::move(oneway));

        expect(messageSent.WaitOne(4000)) << fatal;

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedReplyOne) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClientModeTestWithIPv4Server()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ClientTcpTest(TTestUtil::GetListenAddress());
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClientModeTestWithIPv6Server()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ClientTcpTest(TTestUtil::GetListenAddress(ListenAddressType::LoopbackIpv6));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RequestSendFailureTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = TcpDatagramTransport::CreateClient();
        expect(sender->Start().IsSuccess()) << fatal;

        auto noneListening = sender->ResolveTarget(TTestUtil::GetListenAddress());
        expect(noneListening != nullptr) << fatal;

        auto rrw = RequestReplyWrapper::Create(sender);
        auto requestReply = rrw->InitRequestReply();

        auto request = std::make_unique<Message>();
        request->Headers.Add(MessageIdHeader());

        ManualResetEvent requestCompleted(false);
        ErrorCode error;
        TimeSpan timeout = TimeSpan::FromSeconds(20);
        requestReply->BeginRequest(
            std::move(request),
            noneListening,
            timeout,
            [requestReply, &requestCompleted, &error](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                error = requestReply->EndRequest(operation, reply);
                requestCompleted.Set();
            },
            rrw->CreateAsyncOperationRoot());

        expect(requestCompleted.WaitOne(timeout)) << fatal;
        Trace.WriteInfo(TraceType, "request&reply result: {0}", error);
        expect(error.IsError(ErrorCodeValue::CannotConnect)) << fatal;

        sender->Stop();
        requestReply->Close();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }


    void Cases::RequestReplyQueueFullTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        auto sender = TcpDatagramTransport::CreateClient();
        expect(sender->Start().IsSuccess()) << fatal;
        const std::uint32_t sendQueueLimit = 1024;
        sender->SetPerTargetSendQueueLimit(sendQueueLimit);
        std::uint32_t messageBodySize = sendQueueLimit * 2;
        auto request = (std::make_unique<Message>(TestMessageBody(messageBodySize)));
        request->Headers.Add(MessageIdHeader());
        expect(receiver->Start().IsSuccess()) << fatal;
        auto address = sender->ResolveTarget(receiver->ListenAddress());
        expect(address != nullptr) << fatal;

        auto rrw = RequestReplyWrapper::Create(sender);
        auto requestReply = rrw->InitRequestReply();

        ManualResetEvent requestCompleted(false);
        ErrorCode error;
        TimeSpan timeout = TimeSpan::FromSeconds(20);
        requestReply->BeginRequest(
            std::move(request),
            address,
            timeout,
            [requestReply, &requestCompleted, &error](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                error = requestReply->EndRequest(operation, reply);
                requestCompleted.Set();
            },
            rrw->CreateAsyncOperationRoot());

        expect(requestCompleted.WaitOne(timeout)) << fatal;
        Trace.WriteInfo(TraceType, "request&reply result: {0}", error);
        expect(error.IsError(ErrorCodeValue::TransportSendQueueFull)) << fatal;

        sender->Stop();
        requestReply->Close();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RequestReplyTimeoutWithSendFailed()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = TransportConfig::GetConfig().EventLoopCleanupDelay;
        TransportConfig::GetConfig().EventLoopCleanupDelay = TimeSpan::FromSeconds(3);
        auto restore = Common::OnScopeExit([=] { TransportConfig::GetConfig().EventLoopCleanupDelay = saved; });

        auto sender = TcpDatagramTransport::CreateClient();
        expect(sender->Start().IsSuccess()) << fatal;

        auto request = (std::make_unique<Message>(TestMessageBody()));
        request->Headers.Add(MessageIdHeader());
        auto address = sender->ResolveTarget(TTestUtil::GetListenAddress(), L"");

        expect(address != nullptr) << fatal;

        auto rrw = RequestReplyWrapper::Create(sender);
        auto requestReply = rrw->InitRequestReply();

        requestReply->EnableDifferentTimeoutError();
        ManualResetEvent requestCompleted(false);
        ErrorCode error;
        TimeSpan timeout = TimeSpan::FromSeconds(1);
        requestReply->BeginRequest(
            std::move(request),
            address,
            timeout,
            [requestReply, &requestCompleted, &error](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                error = requestReply->EndRequest(operation, reply);
                requestCompleted.Set();
            },
            rrw->CreateAsyncOperationRoot());

        expect(requestCompleted.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
        Trace.WriteInfo(TraceType, "request&reply result: {0}", error);
        expect(error.IsError(ErrorCodeValue::SendFailed) || error.IsError(ErrorCodeValue::CannotConnect)) << fatal;

        sender->Stop();
        requestReply->Close();
        
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RequestReplyTimeoutTestWhenReplyNotRecieved()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        receiver->SetMessageHandler([](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            std::this_thread::sleep_for(std::chrono::seconds(30));
        });
        auto sender = TcpDatagramTransport::CreateClient();
        expect(sender->Start().IsSuccess()) << fatal;
        auto request = (std::make_unique<Message>());
        request->Headers.Add(MessageIdHeader());
        expect(receiver->Start().IsSuccess()) << fatal;
        auto address = sender->ResolveTarget(receiver->ListenAddress());
        expect(address != nullptr) << fatal;

        auto rrw = RequestReplyWrapper::Create(sender);
        auto requestReply = rrw->InitRequestReply();

        ManualResetEvent requestCompleted(false);
        ErrorCode error;
        TimeSpan timeout = TimeSpan::FromSeconds(20);
        requestReply->BeginRequest(
            std::move(request),
            address,
            timeout,
            [requestReply, &requestCompleted, &error](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                error = requestReply->EndRequest(operation, reply);
                requestCompleted.Set();
            },
            rrw->CreateAsyncOperationRoot());

        expect(requestCompleted.WaitOne(TimeSpan::FromSeconds(50))) << fatal;
        Trace.WriteInfo(TraceType, "request&reply result: {0}", error);
        expect(error.IsError(ErrorCodeValue::Timeout)) << fatal;

        sender->Stop();
        requestReply->Close();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RequestReply_ConnectionClosedByRemoteAfterRequestSent()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto faultyReceiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            faultyReceiver,
            testAction,
            [testAction](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "faulty receiver received reqeust {0} from {1}, will reset connection", msg->TraceId(), st->Address());
                st->Reset();
            });

        expect(faultyReceiver->Start().IsSuccess()) << fatal;

        auto goodReceiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        TTestUtil::SetMessageHandler(
            goodReceiver,
            testAction,
            [goodReceiver, testAction](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "good receiver received reqeust {0} from {1}, will reply after delay", msg->TraceId(), st->Address());
                auto reply = std::make_unique<Message>();
                reply->Headers.Add(RelatesToHeader(msg->MessageId));
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                goodReceiver->SendOneWay(st, std::move(reply));
            });

        expect(goodReceiver->Start().IsSuccess()) << fatal;

        auto sender = TcpDatagramTransport::CreateClient();
        auto senderRootSPtr = std::make_shared<ComponentRoot>();

        auto rrw = RequestReplyWrapper::Create(sender);
        auto requestReply = rrw->InitRequestReply();

        auto senderDemuxer = std::make_shared<Demuxer>(*senderRootSPtr, sender);
        senderDemuxer->SetReplyHandler(*requestReply);

        expect(senderDemuxer->Open().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        auto goodTarget = sender->ResolveTarget(goodReceiver->ListenAddress());
        expect(goodTarget != nullptr) << fatal;

        ManualResetEvent requestSucceeded(false);
        ErrorCode requestResult;
        TimeSpan testWait = TimeSpan::FromSeconds(10);
        TimeSpan timeout = testWait + TimeSpan::FromSeconds(5);

        auto request = std::make_unique<Message>();
        request->Headers.Add(MessageIdHeader());
        request->Headers.Add(ActionHeader(testAction));

        requestReply->BeginRequest(
            std::move(request),
            goodTarget,
            timeout,
            [requestReply, &requestSucceeded, &requestResult](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                requestResult = requestReply->EndRequest(operation, reply);
                requestSucceeded.Set();
            },
            rrw->CreateAsyncOperationRoot());

        auto faultyTarget = sender->ResolveTarget(faultyReceiver->ListenAddress());
        expect(faultyTarget != nullptr) << fatal;

        auto requestWillFail = std::make_unique<Message>();
        requestWillFail->Headers.Add(MessageIdHeader());
        requestWillFail->Headers.Add(ActionHeader(testAction));

        ManualResetEvent requestFailed(false);
        ErrorCode error;
        requestReply->BeginRequest(
            std::move(requestWillFail),
            faultyTarget,
            timeout,
            [requestReply, &requestFailed, &error](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                error = requestReply->EndRequest(operation, reply);
                requestFailed.Set();
            },
            rrw->CreateAsyncOperationRoot());

        expect(requestFailed.WaitOne(testWait)) << fatal;
        Trace.WriteInfo(TraceType, "request to faulty receiver: result: {0}", error);
        expect(error.IsError(ErrorCodeValue::ConnectionClosedByRemoteEnd)) << fatal;

        expect(requestSucceeded.WaitOne(testWait)) << fatal;

        goodReceiver->Stop();
        faultyReceiver->Stop();

        expect(senderDemuxer->Close().IsSuccess()) << fatal;
        requestReply->Close();
        sender->Stop();

        // connection fault with faulty receiver should not affect request-reply with the good receiver
        Trace.WriteInfo(TraceType, "request to good receiver: result: {0}", requestResult);
        expect(requestResult.IsSuccess()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::DuplexRequestReplyTest()
    {
        std::int32_t notificationCount = 100;

        auto sender = TcpDatagramTransport::CreateClient();
        auto senderRootSPtr = std::make_shared<ComponentRoot>();

        auto rrw = DuplexRequestReplyWrapper::Create(sender);
        auto senderRequestReply = rrw->InitRequestReply();

        auto senderDemuxer = std::make_shared<Demuxer>(*senderRootSPtr, sender);
        senderDemuxer->SetReplyHandler(*senderRequestReply);

        expect(senderDemuxer->Open().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto receiverRootSPtr = std::make_shared<ComponentRoot>();

        auto rrw2 = DuplexRequestReplyWrapper::Create(receiver);
        auto receiverRequestReply = rrw2->InitRequestReply();

        auto receiverDemuxer = std::make_shared<Demuxer>(*receiverRootSPtr, receiver);
        receiverDemuxer->SetReplyHandler(*receiverRequestReply);

        ManualResetEvent notificationReplyEvent(false);
        Common::atomic_long pendingNotificationReplies(notificationCount);

        receiverDemuxer->RegisterMessageHandler(
            Actor::NamingGateway,
            [&](MessageUPtr & msg, ReceiverContextUPtr & receiverContext)
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message {0}", *msg);

                // Normal reply
                receiverContext->Reply(std::make_unique<Message>());

                // Notifications (uncorrelated replies)
                auto replyTarget = receiverContext->ReplyTarget;
                for (auto ix=0; ix<notificationCount; ++ix)
                {
                    auto notification = std::make_unique<Message>();

                    ManualResetEvent receiverEvent(false);

                    auto operation = receiverRequestReply->BeginNotification(
                        std::move(notification),
                        replyTarget,
                        TimeSpan::FromSeconds(10),
                        [&](AsyncOperationSPtr const &) { receiverEvent.Set(); },
                        AsyncOperationSPtr());

                    receiverEvent.WaitOne();

                    MessageUPtr receiverReply;
                    auto error = receiverRequestReply->EndNotification(operation, receiverReply);

                    expect(error.IsSuccess()) << fatal;
                    expect(static_cast<bool>(receiverReply)) << fatal;

                    Trace.WriteInfo(TraceType, "[receiver] got a reply {0}", *receiverReply);

                    if (--pendingNotificationReplies == 0)
                    {
                        notificationReplyEvent.Set();
                    }
                }
            },
            false);

        expect(receiverDemuxer->Open().IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        ManualResetEvent notificationEvent(false);
        Common::atomic_long pendingNotifications(notificationCount);
        senderRequestReply->SetNotificationHandler([&](Message & msg, ReceiverContextUPtr & receiverContext)
        {
            Trace.WriteInfo(TraceType, "[sender] got a notification {0}", msg);

            // Notification reply
            receiverContext->Reply(std::make_unique<Message>());

            if (--pendingNotifications == 0)
            {
                notificationEvent.Set();
            }
        },
        true);

        auto sendTarget = sender->ResolveTarget(receiver->ListenAddress());
        expect(sendTarget) << fatal;

        ManualResetEvent requestReplyEvent(false);

        // Send initial request, which will trigger notifications
        auto msg = std::make_unique<Message>();
        msg->Headers.Add(ActorHeader(Actor::NamingGateway));

        auto operation = senderRequestReply->BeginRequest(
            std::move(msg),
            sendTarget,
            TimeSpan::FromSeconds(10),
            [&](AsyncOperationSPtr const &) { requestReplyEvent.Set(); },
            AsyncOperationSPtr());

        requestReplyEvent.WaitOne();

        MessageUPtr reply;
        auto error = senderRequestReply->EndRequest(operation, reply);

        expect(error.IsSuccess()) << fatal;
        expect(static_cast<bool>(reply)) << fatal;

        Trace.WriteInfo(TraceType, "[sender] got a reply {0}", *reply);

        notificationEvent.WaitOne();

        Trace.WriteInfo(TraceType, "[sender] got {0} notifications", notificationCount);

        senderRequestReply->RemoveNotificationHandler();

        notificationReplyEvent.WaitOne();

        Trace.WriteInfo(TraceType, "[receiver] got {0} notification replies", notificationCount);

        receiver->Stop();
        expect(receiverDemuxer->Close().IsSuccess()) << fatal;
        receiverRequestReply->Close();

        sender->Stop();
        expect(senderDemuxer->Close().IsSuccess()) << fatal;
        senderRequestReply->Close();
    }


    void Cases::ConnectionFaultTest_ConnectionRefused()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        ManualResetEvent waitHandle(false);
        std::wstring invalidAddress = TTestUtil::GetListenAddress();
        sender->SetConnectionFaultHandler(
            [&waitHandle, &invalidAddress](ISendTarget const & target, ErrorCode lastError) -> void
            {
                // ERROR_CONNECTION_REFUSED = 1225 = The remote computer refused the network connection.
                expect(lastError.IsError(ErrorCodeValue::CannotConnect)) << fatal;
                expect(invalidAddress == target.Address()) << fatal;
                waitHandle.Set();
            });

        expect(sender->Start().IsSuccess()) << fatal;

        auto target = sender->ResolveTarget(invalidAddress);
        expect(target) << fatal;

        TcpTestMessage body(L"Message message message message oh yeah");
        auto oneway(std::make_unique<Message>(body));
        sender->SendOneWay(target, std::move(oneway));

        expect(waitHandle.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ConnectionFaultTest_SenderCloseConnection()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ConnectionFaultTest_SenderClose(false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ConnectionFaultTest_SenderAbortConnection()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ConnectionFaultTest_SenderClose(true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }


    void Cases::ConnectionFaultTest_ReceiverCloseConnection()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ConnectionFaultTest_ReceiverClose(false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ConnectionFaultTest_ReceiverAbortConnection()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ConnectionFaultTest_ReceiverClose(true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }


    void Cases::ManyMessagesTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        constexpr std::int32_t TotalMessageCount = 100;
        std::atomic<std::int32_t> messageCount{0};

        auto sender = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent messagesReceived;

        receiver->SetMessageHandler([&messageCount, &messagesReceived](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            auto count = ++messageCount;

            if (count == TotalMessageCount)
            {
                messagesReceived.Set();
            }
        });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        for (std::int32_t i = 0; i < TotalMessageCount; ++i)
        {
            TcpTestMessage body(L"Message message message message oh yeah");
            auto oneway(std::make_unique<Message>(body));
            sender->SendOneWay(target, std::move(oneway));
        }

        bool receivedMessages = messagesReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessages) << fatal;
            
        expect(messageCount == TotalMessageCount) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::AbortReceiver()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const int TotalMessageCount = 50;

        auto sender = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent messagesSentWaitHandle;
        AutoResetEvent readyToAbortWaitHandle;

        receiver->SetMessageHandler([](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            // No Need to do anything
        });

        expect(sender->Start().IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;
        Common::Threadpool::Post(
            [sender, target, &readyToAbortWaitHandle, &messagesSentWaitHandle, TotalMessageCount]() mutable
            {
                for (int i = 0; i < TotalMessageCount; ++i)
                {
                    TcpTestMessage body(L"Message message message message oh yeah");
                    auto oneway(std::make_unique<Message>(body));
                    sender->SendOneWay(target, std::move(oneway));
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));

                    if (i == TotalMessageCount / 2)
                    {
                        readyToAbortWaitHandle.Set();
                    }
                }

                target = nullptr;
                sender = nullptr;

                messagesSentWaitHandle.Set();
            });

        bool readyToAbort = readyToAbortWaitHandle.WaitOne(TimeSpan::FromSeconds(30));
        expect(readyToAbort) << fatal;

        receiver->Stop();

        bool sentMessages = messagesSentWaitHandle.WaitOne(TimeSpan::FromSeconds(30));
        expect(sentMessages) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::AbortReceiverWithManyClients()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const int TotalClientCount = 50;
        const int TotalMessageCount = 50;

        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        std::vector<TcpDatagramTransportSPtr> clients;
        clients.reserve(TotalClientCount);
        std::vector<ISendTarget::SPtr> targets;
        targets.reserve(TotalClientCount);

        for (int i = 0; i < TotalClientCount; ++i)
        {
            auto sender = TcpDatagramTransport::CreateClient();
            expect(sender->Start().IsSuccess()) << fatal;

            clients.push_back(sender);

            auto target = sender->ResolveTarget(receiver->ListenAddress());
            targets.push_back(target);
        }

        AutoResetEvent messagesSentWaitHandle;
        AutoResetEvent readyToAbortWaitHandle;

        receiver->SetMessageHandler([](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            // No Need to do anything
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        Common::Threadpool::Post(
            [&clients, &targets, &readyToAbortWaitHandle, &messagesSentWaitHandle, TotalMessageCount, TotalClientCount]() mutable
            {
                for (int i = 0; i < TotalMessageCount; ++i)
                {
                    for (int j = 0; j < TotalClientCount; ++j)
                    {
                        TcpTestMessage body(L"Message message message message oh yeah");
                        auto oneway(std::make_unique<Message>(body));
                        clients[j]->SendOneWay(targets[j], std::move(oneway));
                    }

                    std::this_thread::sleep_for(std::chrono::milliseconds(100));

                    if (i == TotalMessageCount / 2)
                    {
                        readyToAbortWaitHandle.Set();
                    }
                }

                targets.clear();
                clients.clear();

                messagesSentWaitHandle.Set();
            });

        bool readyToAbort = readyToAbortWaitHandle.WaitOne(TimeSpan::FromSeconds(30));
        expect(readyToAbort) << fatal;

        receiver->Stop();

        bool sentMessages = messagesSentWaitHandle.WaitOne(TimeSpan::FromSeconds(30));
        expect(sentMessages) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ConnectionRecoveryTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        ManualResetEvent messageReceived(false);
        ManualResetEvent replyReceived(false);

        sender->SetMessageHandler([&replyReceived](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got a reply");
            replyReceived.Set();
        });

        receiver->SetMessageHandler([&sender, &receiver,&messageReceived](MessageUPtr &, ISendTarget::SPtr const & replyTarget) -> void
        {
            // break the connection before sending the reply
            Trace.WriteInfo(TraceType, "[receiver] got a message");

            replyTarget->TargetDown(sender->Instance());

            // Wait for connection clean up to complete before sending reply
            Threadpool::Post([replyTarget, &sender, &receiver, &messageReceived]
            {
                bool allConnectionsClosed = TTestUtil::WaitUntil(
                    [&]
                    {
                        std::size_t connectionCount = replyTarget->ConnectionCount();
                        Trace.WriteInfo(TraceType, "[receiver] replyTarget connection count: {0}", connectionCount);
                        return connectionCount == 0; 
                    },
                    TimeSpan::FromSeconds(30));

                expect(allConnectionsClosed) << fatal;

                // Need to increment instance to allow new connections to be established
                sender->SetInstance(sender->Instance() + 1);

                Trace.WriteInfo(TraceType, "[receiver] sending reply");
                TcpTestMessage body(L"Message message message message oh yeah");
                auto replyMessage(std::make_unique<Message>(body));
                receiver->SendOneWay(replyTarget, std::move(replyMessage));
                messageReceived.Set();
            });
        });

        expect(sender->Start().IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        Trace.WriteInfo(TraceType, "[sender] sending request 1");
        TcpTestMessage body(L"Message message message message oh yeah");
        auto testMessage(std::make_unique<Message>(body));
        sender->SendOneWay(target, std::move(testMessage));

        bool receivedMessages = messageReceived.WaitOne(TimeSpan::FromSeconds(60));
        expect(receivedMessages) << fatal;

        bool receivedReply = replyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedReply) << fatal;

        target->TargetDown(receiver->Instance());

        // Wait for connection clean up to complete before sending reply
        for(;;)
        {
            std::size_t connectionCount = target->ConnectionCount();
            Trace.WriteInfo(TraceType, "[sender] target connection count: {0}", connectionCount);
            if (connectionCount == 0)
            {
                break;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }

        messageReceived.Reset();
        replyReceived.Reset();

        receivedReply = replyReceived.WaitOne(TimeSpan::FromSeconds(1));
        expect(!(receivedReply)) << fatal;

        // Need to increment instance to allow new connections to be established
        receiver->SetInstance(receiver->Instance() + 1);

        Trace.WriteInfo(TraceType, "[sender] sending request 2");
        TcpTestMessage body2(L"Message message message message oh yeah");
        auto testMessage2 = std::make_unique<Message>(body2);
        sender->SendOneWay(target, std::move(testMessage2));

        receivedMessages = messageReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessages) << fatal;
            
        receivedReply = replyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedReply) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TargetResetTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent messageReceived;
        receiver->SetMessageHandler([&messageReceived](MessageUPtr & message, ISendTarget::SPtr const & st)
        {
            Trace.WriteInfo(TraceType, "[receiver] got message {0} from {1}", message->MessageId, st->Address());
            messageReceived.Set();
        });

        auto error = receiver->Start();
        expect(error.IsSuccess()) << fatal;

        auto sender = TcpDatagramTransport::CreateClient();
        error = sender->Start();
        expect(error.IsSuccess()) << fatal;

        auto sendTarget = sender->ResolveTarget(receiver->ListenAddress());
        expect(sendTarget != nullptr) << fatal;

        auto message = std::make_unique<Message>();
        message->Headers.Add(MessageIdHeader());

        error = sender->SendOneWay(sendTarget, std::move(message));
        expect(error.IsSuccess()) << fatal;

        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        sendTarget->Reset();

        message = std::make_unique<Message>();
        message->Headers.Add(MessageIdHeader());

        error = sender->SendOneWay(sendTarget, std::move(message));
        expect(error.IsSuccess()) << fatal;

        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        sender.reset();
        receiver.reset();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TargetCloseTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent messageReceived;
        receiver->SetMessageHandler([&messageReceived](MessageUPtr & message, ISendTarget::SPtr const & st)
        {
            Trace.WriteInfo(TraceType, "[receiver] got message {0} from {1}", message->MessageId, st->Address());
            messageReceived.Set();
        });

        auto error = receiver->Start();
        expect(error.IsSuccess()) << fatal;

        auto sender = TcpDatagramTransport::CreateClient();
        error = sender->Start();
        expect(error.IsSuccess()) << fatal;

        auto sendTarget = sender->ResolveTarget(receiver->ListenAddress());
        expect(sendTarget != nullptr) << fatal;

        auto message = std::make_unique<Message>();
        message->Headers.Add(MessageIdHeader());

        error = sender->SendOneWay(sendTarget, std::move(message));
        expect(error.IsSuccess()) << fatal;

        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        ((TcpSendTarget&)(*sendTarget)).Close();

        message = std::make_unique<Message>();
        message->Headers.Add(MessageIdHeader());

        error = sender->SendOneWay(sendTarget, std::move(message));
        expect(!(error.IsSuccess())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SendTimeoutTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved1 = TransportConfig::GetConfig().SendTimeout;
        TransportConfig::GetConfig().SendTimeout = TimeSpan::FromSeconds(1);
        auto saved2 = TransportConfig::GetConfig().ConnectionIdleTimeout;
        TransportConfig::GetConfig().ConnectionIdleTimeout = TimeSpan::FromSeconds(1);
        auto restore = Common::OnScopeExit([=]
        {
            TransportConfig::GetConfig().SendTimeout = saved1;
            TransportConfig::GetConfig().ConnectionIdleTimeout = saved2;
        });

        auto node1 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        node1->SetMessageHandler([=](MessageUPtr &, ISendTarget::SPtr const &) {});
        auto connectionFaulted1 = std::make_shared<ManualResetEvent>(false);
        node1->RegisterDisconnectEvent([=](const IDatagramTransport::DisconnectEventArgs& e)
        {
            Trace.WriteInfo(TraceType, "node1: disconnected: target={0}, fault={1}", e.Target->TraceId(), e.Fault);
            if (!connectionFaulted1->IsSet())
            {
                expect(e.Fault.IsError(ErrorCodeValue::OperationCanceled)) << fatal;
                connectionFaulted1->Set();
            }
        });


        expect(node1->Start().IsSuccess()) << fatal;

        auto node2 = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        auto node2Received = std::make_shared<ManualResetEvent>(false);
        auto completeTest = std::make_shared<ManualResetEvent>(false);
        node2->SetMessageHandler([=](MessageUPtr & message, ISendTarget::SPtr const &)
        {
            Trace.WriteInfo(TraceType, "node2 received {0}, blocking receive thread, node1 send will time out", message->TraceId());
            node2Received->Set();
            completeTest->WaitOne(); //block to apply TCP back-pressure to sending side
            Trace.WriteInfo(TraceType, "node2 receive thread unblocked");
        });

        auto connectionFaulted2 = std::make_shared<ManualResetEvent>(false);
        node2->RegisterDisconnectEvent([=](const IDatagramTransport::DisconnectEventArgs& e)
        {
            Trace.WriteInfo(TraceType, "node2: disconnected: target={0}, fault={1}", e.Target->TraceId(), e.Fault);
            connectionFaulted2->Set();
        });

        expect(node2->Start().IsSuccess()) << fatal;

        auto target1 = node2->ResolveTarget(node1->ListenAddress());
        expect(target1) << fatal;

        auto target2 = node1->ResolveTarget(node2->ListenAddress());
        expect(target2) << fatal;

        TestMessageBody body(64 * 1024);
        auto firstMsg = std::make_unique<Message>(body);
        firstMsg->Headers.Add(MessageIdHeader());
        Trace.WriteInfo(TraceType, "node1 sending first message {0} to node2", firstMsg->TraceId());
        node1->SendOneWay(target2, std::move(firstMsg));

        //Ensure a connection is set up before node2 starts sending to avoid duplicate connections
        expect(node2Received->WaitOne(TimeSpan::FromSeconds(5))) << fatal;

        auto startTime = Stopwatch::Now();
        while ((Stopwatch::Now() - startTime) < TimeSpan::FromMinutes(1))
        {
            Trace.WriteInfo(TraceType, "connectionFaulted1->IsSet() = {0}", connectionFaulted1->IsSet());
            Trace.WriteInfo(TraceType, "connectionFaulted2->IsSet() = {0}", connectionFaulted2->IsSet());
            if (connectionFaulted1->IsSet())
            {
                completeTest->Set();
                if (connectionFaulted2->IsSet()) break;

                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }

            if (target2->MessagesPendingForSend() == 0) //Check to avoid send queue full
            {
                auto testMsg = std::make_unique<Message>(body);
                testMsg->Headers.Add(MessageIdHeader());
                Trace.WriteInfo(TraceType, "node1 sending {0} to node2", testMsg->TraceId());
                node1->SendOneWay(target2, std::move(testMsg));
            }

            if (target1->MessagesPendingForSend() == 0) //Check to avoid send queue full
            {
                auto testMsg = std::make_unique<Message>(body);
                testMsg->Headers.Add(MessageIdHeader());
                Trace.WriteInfo(TraceType, "node2 sending {0} to node1", testMsg->TraceId());
                node2->SendOneWay(target1, std::move(testMsg));
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        Trace.WriteInfo(TraceType, "connectionFaulted1->IsSet() = {0}", connectionFaulted1->IsSet());
        expect(connectionFaulted1->IsSet()) << fatal;
        Trace.WriteInfo(TraceType, "connectionFaulted2->IsSet() = {0}", connectionFaulted2->IsSet());
        expect(connectionFaulted2->IsSet()) << fatal;

        node1->Stop(TimeSpan::FromSeconds(10));
        node2->Stop(TimeSpan::FromSeconds(10));

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SendQueueFullTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent messageReceived;
        receiver->SetMessageHandler([&messageReceived](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", message->MessageId, st->Address());
            messageReceived.Set();
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        auto sender = TcpDatagramTransport::CreateClient();
        const std::uint32_t sendQueueLimit = 1024;
        sender->SetPerTargetSendQueueLimit(sendQueueLimit);
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        std::uint32_t messageBodySize = sendQueueLimit * 2;
        auto testMsg(std::make_unique<Message>(TestMessageBody(messageBodySize)));
        testMsg->Headers.Add(MessageIdHeader());
        std::uint32_t newSendQueueSizeLimit = testMsg->SerializedSize() * 2;
        expect(sender->SendOneWay(target, std::move(testMsg)).IsError(ErrorCodeValue::TransportSendQueueFull)) << fatal;

        expect(!(messageReceived.WaitOne(TimeSpan::FromSeconds(0.1)))) << fatal;

        sender->SetPerTargetSendQueueLimit(newSendQueueSizeLimit);

        auto testMsg2(std::make_unique<Message>(TestMessageBody(messageBodySize)));
        testMsg2->Headers.Add(MessageIdHeader());
        auto err = sender->SendOneWay(target, std::move(testMsg2));
        expect(err.IsSuccess()) << fatal;
        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        // Sending completes on a different thread than receiving, thus we might 
        // need to wait a bit before verifying that send queue becomes empty
        for (int i = 0; i < 100; ++i)
        {
            auto pendingBytesForSend = target->BytesPendingForSend();
            Trace.WriteInfo(TraceType, "target->BytesPendingForSend = {0}", pendingBytesForSend);
            if (pendingBytesForSend == 0)
            {
                break;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        expect(target->BytesPendingForSend() == 0) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }


#ifdef PLATFORM_UNIX

    void Cases::LeaseTransportMode()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = TcpDatagramTransport::Create(L"127.0.0.1:0");
        sender->DisableListenInstanceMessage();
        sender->SetBufferFactory(std::make_unique<LTBufferFactory>());
        auto receiver = TcpDatagramTransport::Create(L"127.0.0.1:0");
        receiver->DisableListenInstanceMessage();
        receiver->SetBufferFactory(std::make_unique<LTBufferFactory>());

        const std::uint64_t replyId = std::numeric_limits<std::uint64_t>::max() / 11;
        AutoResetEvent replyReceived;
        sender->SetMessageHandler(
            [&replyReceived](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[sender] got reply from {0}", st->Address());

                std::vector<const_buffer> buffers;
                Invariant(msg->GetBody(buffers));

                std::size_t totalBytes = 0;
                for(auto const & buffer : buffers)
                {
                    totalBytes += buffer.size();
                }

                auto bufUPtr = std::make_unique<std::byte[]>(totalBytes);
                auto buf = bufUPtr.get(); 

                auto ptr = buf;
                for(auto const & buffer : buffers)
                {
                    memcpy(ptr, buffer.data(), buffer.size());
                    ptr += buffer.size();
                }

                auto testLeaseMessage = (TestLeaseMessage*)buf;
                Trace.WriteInfo(TraceType, "[sender] reply id = {0}", testLeaseMessage->MessageIdentifier.QuadPart);
                Invariant(testLeaseMessage->MessageIdentifier.QuadPart == replyId);
                Invariant(testLeaseMessage->Verify());
                replyReceived.Set();
            });

        const std::uint64_t requestId = std::numeric_limits<std::uint64_t>::max() / 7;
        AutoResetEvent messageReceived;
        receiver->SetMessageHandler(
            [&receiver, &messageReceived, &sender](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got request from {0}", st->Address());

                std::vector<const_buffer> buffers;
                Invariant(msg->GetBody(buffers));

                std::size_t totalBytes = 0;
                for(auto const & buffer : buffers)
                {
                    totalBytes += buffer.size();
                }

                auto bufUPtr = std::make_unique<std::byte[]>(totalBytes);
                auto buf = bufUPtr.get(); 

                auto ptr = buf;
                for(auto const & buffer : buffers)
                {
                    memcpy(ptr, buffer.data(), buffer.size());
                    ptr += buffer.size();
                }

                auto testLeaseMessage = (TestLeaseMessage*)buf;
                Trace.WriteInfo(TraceType, "[receiver] request id = {0}", testLeaseMessage->MessageIdentifier.QuadPart);
                Invariant(testLeaseMessage->MessageIdentifier.QuadPart == requestId);
                Invariant(testLeaseMessage->Verify());
                messageReceived.Set();

                auto replyBody = new TestLeaseMessage(replyId);
                TestLeaseMessage testReply(replyId);
                std::vector<const_buffer> replyBufferList(1, const_buffer(replyBody, sizeof(TestLeaseMessage)));
                auto reply = std::make_unique<Message>(
                    replyBufferList,
                    [] (std::vector<Common::const_buffer> const &, void* bodyBuffer) { delete bodyBuffer; },
                    replyBody);

                Trace.WriteInfo(TraceType, "[receiver] sending reply {0}", replyBody->MessageIdentifier.QuadPart); 
                ISendTarget::SPtr target = receiver->ResolveTarget(sender->ListenAddress());
                expect(target) << fatal;
                receiver->SendOneWay(target, std::move(reply));
            });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        TestLeaseMessage testLeaseMessage(requestId);
        std::vector<const_buffer> bufferList(1, const_buffer(&testLeaseMessage, sizeof(testLeaseMessage)));
        auto oneway = std::make_unique<Message>(
            bufferList,
            [] (std::vector<Common::const_buffer> const &, void*) {},
            nullptr);

        Trace.WriteInfo(TraceType, "[sender] sending {0}", testLeaseMessage.MessageIdentifier.QuadPart); 
        sender->SendOneWay(target, std::move(oneway));

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        bool receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedReplyOne) << fatal;

        expect(sender->SendTargetCount() > 0) << fatal;
        expect(receiver->SendTargetCount() > 0) << fatal;

        sender->Stop(TimeSpan::FromSeconds(10));
        receiver->Stop(TimeSpan::FromSeconds(10));

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SendBeyond_IOV_MAX()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = TcpDatagramTransport::CreateClient();
        auto receiver = TcpDatagramTransport::Create(L"127.0.0.1:0");

        std::size_t toSend = 3;
        std::wstring testAction = TTestUtil::GetGuidAction();
        AutoResetEvent messageReceived;
        atomic_uint64 receiveCount(0);
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&, toSend](MessageUPtr &, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", sender->ListenAddress(), st->Address());
                if (++receiveCount == toSend)
                {
                    messageReceived.Set();
                }
            });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        for(std::size_t bodySize = 1024*1024; ; bodySize += bodySize)
        {
            TestMessageBody body(bodySize);
            auto msg = std::make_unique<Message>(body);
            msg->Headers.Add(ActionHeader(testAction));
            msg->Headers.Add(MessageIdHeader());

            std::size_t chunkCount = 0;
            for (BiqueChunkIterator chunk = msg->BeginHeaderChunks(); chunk != msg->EndHeaderChunks(); ++chunk)
            {
                ++chunkCount;
            }

            for (BufferIterator chunk = msg->BeginBodyChunks(); chunk != msg->EndBodyChunks(); ++chunk)
            {
                ++chunkCount;
            }

            Trace.WriteInfo(TraceType, "bodySize = {0}, chunkCount = {1}", bodySize, chunkCount);
            if (chunkCount <= IOV_MAX*2) continue;

            Trace.WriteInfo(TraceType, "[sender] sending {0}", msg->MessageId);
            sender->SendOneWay(target, std::move(msg));
            --toSend;

            for (; toSend > 0; --toSend)
            {
                auto msg = std::make_unique<Message>(body);
                msg->Headers.Add(ActionHeader(testAction));
                msg->Headers.Add(MessageIdHeader());
                Trace.WriteInfo(TraceType, "[sender] sending {0}", msg->MessageId);
                sender->SendOneWay(target, std::move(msg));
            }

            break;
        }

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#else //LINUXTODO: enable the following tests for Linux

    void Cases::SendQueueExpirationTest_ZeroExpiration()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved1 = TransportConfig::GetConfig().OutgoingMessageExpirationCheckInterval;
        TransportConfig::GetConfig().OutgoingMessageExpirationCheckInterval = TimeSpan::FromMilliseconds(1);
        KFinally([=] {
            TransportConfig::GetConfig().OutgoingMessageExpirationCheckInterval = saved1;
        });

        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "receiver: got a message {0} {1}", message->MessageId, st->Address());
                auto target = std::static_pointer_cast<TcpSendTarget>(st);
                target->Test_SuspendReceive();
                Threadpool::Post([target] { target->Test_ResumeReceive(); }, TimeSpan::FromSeconds(30));
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        auto sender = TcpDatagramTransport::CreateClient();
        sender->SetPerTargetSendQueueLimit(4096 * 1024);

        ManualResetEvent connectionFault(false);
        sender->SetConnectionFaultHandler([&connectionFault](ISendTarget const & target, ErrorCode fault) {
            Trace.WriteError(TraceType, "sender: unexpected fault {0} on target {1}", fault, target.Address());
            connectionFault.Set();
        });

        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        ULONG messageBodySize = 4096;
        std::shared_ptr<ManualResetEvent> messageExpired = std::make_shared<ManualResetEvent>(false);

        Stopwatch stopwatch;
        stopwatch.Start();

        while (!messageExpired->WaitOne(TimeSpan::Zero) && (stopwatch.Elapsed < TimeSpan::FromSeconds(6)))
        {
            auto testMsg(std::make_unique<Message>(TestMessageBody(messageBodySize)));
            testMsg->Headers.Add(MessageIdHeader());
            testMsg->Headers.Add(ActionHeader(testAction));
            testMsg->SetSendStatusCallback([messageExpired](ErrorCode const & failure, MessageUPtr&&)
            {
                Trace.WriteInfo(TraceType, "sender: send failed: {0}", failure);
                if (failure.IsError(ErrorCodeValue::MessageExpired))
                {
                    messageExpired->Set();
                }
            });

            sender->SendOneWay(target, std::move(testMsg), TimeSpan::Zero);
            std::this_thread::yield();
        }

        expect(messageExpired->WaitOne(TimeSpan::Zero)) << fatal;

        stopwatch.Stop();

        expect(!(connectionFault.WaitOne(TimeSpan::FromMilliseconds(300)))) << fatal;
        sender->RemoveConnectionFaultHandler();
        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SendQueueExpirationTest1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SendQueueExpirationTest(SecurityProvider::None);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SendQueueExpirationTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SendQueueExpirationTest(SecurityProvider::Ssl);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SendQueueExpirationTest3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SendQueueExpirationTest(SecurityProvider::Kerberos);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SendQueueExpirationTest4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SendQueueExpirationTest(SecurityProvider::Negotiate);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }
#endif

    static const boost::ut::suite<"TcpSuite"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
        boost::ut::tag("manual") / "TcpSuite/IncomingConnectionThrottle_SingleListener"_test = [] { Cases().IncomingConnectionThrottle_SingleListener(); };
        boost::ut::tag("manual") / "TcpSuite/IncomingConnectionThrottle_3Listeners"_test = [] { Cases().IncomingConnectionThrottle_3Listeners(); };
        boost::ut::tag("manual") / "TcpSuite/IncomingConnectionThrottle_ConcurrentClients"_test = [] { Cases().IncomingConnectionThrottle_ConcurrentClients(); };
        boost::ut::tag("manual") / "TcpSuite/IncomingConnectionThrottle_RandomClients"_test = [] { Cases().IncomingConnectionThrottle_RandomClients(); };
        "TcpSuite/TargetInstanceTest"_test = [] { Cases().TargetInstanceTest(); };
        "TcpSuite/ReceiveThreadDeadlockDetectionTest1"_test = [] { Cases().ReceiveThreadDeadlockDetectionTest1(); };
#ifndef PLATFORM_UNIX
        "TcpSuite/ReceiveThreadDeadlockDetectionTest2"_test = [] { Cases().ReceiveThreadDeadlockDetectionTest2(); };
        "TcpSuite/ReceiveThreadDeadlockDetectionTest3"_test = [] { Cases().ReceiveThreadDeadlockDetectionTest3(); };
#endif
        boost::ut::tag("manual") / "TcpSuite/ListenEndpointTest"_test = [] { Cases().ListenEndpointTest(); };
        "TcpSuite/ConcurrentClientStart"_test = [] { Cases().ConcurrentClientStart(); };
        "TcpSuite/TargetIdentityTest"_test = [] { Cases().TargetIdentityTest(); };
        "TcpSuite/IdleTimeoutTestBasic"_test = [] { Cases().IdleTimeoutTestBasic(); };
        "TcpSuite/IdleTimeoutTestWithExternalRefCount"_test = [] { Cases().IdleTimeoutTestWithExternalRefCount(); };
        "TcpSuite/TcpGracefulShutdownByClient"_test = [] { Cases().TcpGracefulShutdownByClient(); };
        "TcpSuite/TcpGracefulShutdownByServer"_test = [] { Cases().TcpGracefulShutdownByServer(); };
        "TcpSuite/SimpleIPv4TcpTest"_test = [] { Cases().SimpleIPv4TcpTest(); };
        "TcpSuite/SimpleIPv6TcpTest"_test = [] { Cases().SimpleIPv6TcpTest(); };
        boost::ut::tag("manual") / "TcpSuite/SimpleTcpTestWithLocalhost"_test = [] { Cases().SimpleTcpTestWithLocalhost(); };
        boost::ut::tag("manual") / "TcpSuite/SimpleTcpTestWithLocalhost1"_test = [] { Cases().SimpleTcpTestWithLocalhost1(); };
        boost::ut::tag("manual") / "TcpSuite/SimpleTcpTestWithLocalhost2"_test = [] { Cases().SimpleTcpTestWithLocalhost2(); };
        boost::ut::tag("manual") / "TcpSuite/SimpleTcpTestWithLocalhost3"_test = [] { Cases().SimpleTcpTestWithLocalhost3(); };
        boost::ut::tag("manual") / "TcpSuite/SimpleTcpTestWithLocalFqdn"_test = [] { Cases().SimpleTcpTestWithLocalFqdn(); };
        boost::ut::tag("manual") / "TcpSuite/SimpleTcpTestWithLocalFqdnResolvedToIPv4Only"_test = [] { Cases().SimpleTcpTestWithLocalFqdnResolvedToIPv4Only(); };
#ifndef PLATFORM_UNIX
        boost::ut::tag("manual") / "TcpSuite/SimpleTcpTestWithLocalFqdnResolvedToIPv6Only"_test = [] { Cases().SimpleTcpTestWithLocalFqdnResolvedToIPv6Only(); };
#endif
        "TcpSuite/MixedAddressTestWithIPv4Receiver"_test = [] { Cases().MixedAddressTestWithIPv4Receiver(); };
        "TcpSuite/MixedAddressTestWithIPv6Receiver"_test = [] { Cases().MixedAddressTestWithIPv6Receiver(); };
        "TcpSuite/TestListenPort0WithIPv6"_test = [] { Cases().TestListenPort0WithIPv6(); };
        "TcpSuite/TestListenPort0WithIPv4"_test = [] { Cases().TestListenPort0WithIPv4(); };
        boost::ut::tag("manual") / "TcpSuite/DrainCompleteTest"_test = [] { Cases().DrainCompleteTest(); };
        boost::ut::tag("manual") / "TcpSuite/DrainFailTest"_test = [] { Cases().DrainFailTest(); };
        boost::ut::tag("manual") / "TcpSuite/DrainFailTest2"_test = [] { Cases().DrainFailTest2(); };
        "TcpSuite/BindToSameAddress"_test = [] { Cases().BindToSameAddress(); };
        "TcpSuite/SimpleTcpTestWithAbortInCallback"_test = [] { Cases().SimpleTcpTestWithAbortInCallback(); };
        "TcpSuite/SimpleTcpTestWithUserBuffer"_test = [] { Cases().SimpleTcpTestWithUserBuffer(); };
        "TcpSuite/ClientModeTestWithIPv4Server"_test = [] { Cases().ClientModeTestWithIPv4Server(); };
        "TcpSuite/ClientModeTestWithIPv6Server"_test = [] { Cases().ClientModeTestWithIPv6Server(); };
        "TcpSuite/RequestSendFailureTest"_test = [] { Cases().RequestSendFailureTest(); };
        "TcpSuite/RequestReplyQueueFullTest"_test = [] { Cases().RequestReplyQueueFullTest(); };
        "TcpSuite/RequestReplyTimeoutWithSendFailed"_test = [] { Cases().RequestReplyTimeoutWithSendFailed(); };
        "TcpSuite/RequestReplyTimeoutTestWhenReplyNotRecieved"_test = [] { Cases().RequestReplyTimeoutTestWhenReplyNotRecieved(); };
        "TcpSuite/RequestReply_ConnectionClosedByRemoteAfterRequestSent"_test = [] { Cases().RequestReply_ConnectionClosedByRemoteAfterRequestSent(); };
        "TcpSuite/DuplexRequestReplyTest"_test = [] { Cases().DuplexRequestReplyTest(); };
        "TcpSuite/ConnectionFaultTest_ConnectionRefused"_test = [] { Cases().ConnectionFaultTest_ConnectionRefused(); };
        "TcpSuite/ConnectionFaultTest_SenderCloseConnection"_test = [] { Cases().ConnectionFaultTest_SenderCloseConnection(); };
        "TcpSuite/ConnectionFaultTest_SenderAbortConnection"_test = [] { Cases().ConnectionFaultTest_SenderAbortConnection(); };
        "TcpSuite/ConnectionFaultTest_ReceiverCloseConnection"_test = [] { Cases().ConnectionFaultTest_ReceiverCloseConnection(); };
        "TcpSuite/ConnectionFaultTest_ReceiverAbortConnection"_test = [] { Cases().ConnectionFaultTest_ReceiverAbortConnection(); };
        "TcpSuite/ManyMessagesTest"_test = [] { Cases().ManyMessagesTest(); };
        "TcpSuite/AbortReceiver"_test = [] { Cases().AbortReceiver(); };
        "TcpSuite/AbortReceiverWithManyClients"_test = [] { Cases().AbortReceiverWithManyClients(); };
        "TcpSuite/ConnectionRecoveryTest"_test = [] { Cases().ConnectionRecoveryTest(); };
        "TcpSuite/TargetResetTest"_test = [] { Cases().TargetResetTest(); };
        "TcpSuite/TargetCloseTest"_test = [] { Cases().TargetCloseTest(); };
        "TcpSuite/SendTimeoutTest"_test = [] { Cases().SendTimeoutTest(); };
        "TcpSuite/SendQueueFullTest"_test = [] { Cases().SendQueueFullTest(); };
#ifdef PLATFORM_UNIX
        "TcpSuite/PartialVectoredWrite"_test = []
        {
            std::byte bytes[7]{};
            iovec buffers[] = {
                ToSendDescriptor({bytes, 2}), ToSendDescriptor({bytes + 2, 3}),
                ToSendDescriptor({}), ToSendDescriptor({bytes + 5, 2})};
            auto remaining = ConsumeSentBytes(buffers, 3);
            expect(remaining.size() == 3) << fatal;
            expect(remaining.front().iov_base == bytes + 3 && remaining.front().iov_len == 2) << fatal;
            remaining = ConsumeSentBytes(remaining, 2);
            expect(remaining.size() == 1 && remaining.front().iov_base == bytes + 5) << fatal;
            expect(ConsumeSentBytes(remaining, 2).empty()) << fatal;
        };
        "TcpSuite/LeaseTransportMode"_test = [] { Cases().LeaseTransportMode(); };
        "TcpSuite/SendBeyond_IOV_MAX"_test = [] { Cases().SendBeyond_IOV_MAX(); };
#endif
#ifdef PLATFORM_UNIX
#else //LINUXTODO: enable the following tests for Linux
        "TcpSuite/SendQueueExpirationTest_ZeroExpiration"_test = [] { Cases().SendQueueExpirationTest_ZeroExpiration(); };
        "TcpSuite/SendQueueExpirationTest1"_test = [] { Cases().SendQueueExpirationTest1(); };
        "TcpSuite/SendQueueExpirationTest2"_test = [] { Cases().SendQueueExpirationTest2(); };
        "TcpSuite/SendQueueExpirationTest3"_test = [] { Cases().SendQueueExpirationTest3(); };
        "TcpSuite/SendQueueExpirationTest4"_test = [] { Cases().SendQueueExpirationTest4(); };
#endif
    };
    }

    void TcpTransportTests::ReceiveThreadDeadlockDetectionTest(SecurityProvider::Enum securityProvider)
    {
        TransportConfig& config = TransportConfig::GetConfig();
        auto savedReceiveMissingThreshold = config.ReceiveMissingThreshold;
        config.ReceiveMissingThreshold = TimeSpan::FromSeconds(3);
        TcpDatagramTransport::Test_ReceiveMissingAssertDisabled = true;

        auto sender = TcpDatagramTransport::CreateClient();
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        if (securityProvider != SecurityProvider::None)
        {
            SecuritySettings securitySettings = TTestUtil::CreateTestSecuritySettings(
                securityProvider,
                ProtectionLevel::EncryptAndSign);

            expect(sender->SetSecurity(securitySettings).IsSuccess()) << fatal;
            expect(receiver->SetSecurity(securitySettings).IsSuccess()) << fatal;
        }

        std::wstring testAction = L"BlockMe";
        AutoResetEvent blocker(false);
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&blocker](MessageUPtr &, ISendTarget::SPtr const &) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] blocking receive thread");
                blocker.WaitOne(TimeSpan::MaxValue);
                Trace.WriteInfo(TraceType, "[receiver] receive thread unblocked");
        });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        TcpTestMessage body(L"test message for receive thread deadlock detection");
        auto oneway(std::make_unique<Message>(body));
        oneway->Headers.Add(MessageIdHeader());
        oneway->Headers.Add(ActorHeader(Actor::GenericTestActor));
        oneway->Headers.Add(ActionHeader(testAction));
        sender->SendOneWay(target, std::move(oneway));

        TimeSpan checkInterval = TimeSpan::FromSeconds(1);
        TimeSpan totalWaitTime = TimeSpan::Zero;
        for(;;)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(checkInterval.TotalMilliseconds())));
            totalWaitTime = totalWaitTime + checkInterval;

            if (TcpDatagramTransport::Test_ReceiveMissingDetected)
            {
                Trace.WriteInfo(TraceType, "Receive thread deadlock detected");
                break;
            }

            if (totalWaitTime > TimeSpan::FromSeconds(60))
            {
                expect(false) << "Receive thread deadlock detection failed" << fatal;
                break;
            }
        }

        TcpDatagramTransport::Test_ReceiveMissingAssertDisabled = false;
        TcpDatagramTransport::Test_ReceiveMissingDetected = false;
        config.ReceiveMissingThreshold = savedReceiveMissingThreshold;

        Trace.WriteInfo(TraceType, "unblock receive thread to let the connection clean up");
        blocker.Set();
    }

    void TcpTransportTests::IdleTimeoutTest(bool idleTimeoutExpected, bool keepExternalSendTargetReference)
    {
        TcpConnection::Test_IdleTimeoutHappened = false;

        auto sender = TcpDatagramTransport::CreateClient();
        auto idleTimeout = TimeSpan::FromSeconds(6);
        sender->SetConnectionIdleTimeout(idleTimeout);

        expect(sender->Start().IsSuccess()) << fatal;

        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent messageReceived;
        receiver->SetMessageHandler([&messageReceived](MessageUPtr &, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message from {0}", st->Address());
            messageReceived.Set();
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        auto target = sender->ResolveTarget(receiver->ListenAddress());
        auto msg(std::make_unique<Message>());
        sender->SendOneWay(target, std::move(msg));

        if (!keepExternalSendTargetReference)
        {
            target.reset(); // Remove external refcount on the send target
        }

        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        TTestUtil::WaitUntil(
            [&]
            {            
                Trace.WriteInfo(TraceType, "target refcount = {0}", target.use_count());
                return TcpConnection::Test_IdleTimeoutHappened == idleTimeoutExpected;
            },
            idleTimeout + TimeSpan::FromSeconds(3));
    }

    void TcpTransportTests::SimpleTcpTest(std::wstring const & senderAddress, std::wstring const & receiverAddress)
    {
        Trace.WriteInfo(TraceType, "senderAddress ={0},receiverAddress={1}", senderAddress, receiverAddress);
        auto sender = TcpDatagramTransport::Create(senderAddress);
        auto receiver = TcpDatagramTransport::Create(receiverAddress);

        AutoResetEvent replyReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            sender,
            testAction,
            [&replyReceived](MessageUPtr & reply, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "sender got a reply, which is supposed to be set idempotent");
            expect(reply->Idempotent) << fatal;
            replyReceived.Set();
        });

        AutoResetEvent messageReceived;
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [testAction, &receiver, &sender, &messageReceived](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "receiver got a message {0} {1}, it should be non-idempotent", sender->ListenAddress(), st->Address());
            expect(sender->ListenAddress() == st->Address()) << fatal;
            expect(!(msg->Idempotent)) << fatal;
            messageReceived.Set();

            // ping back
            MessageUPtr reply = std::make_unique<Message>();
            reply->Headers.Add(ActionHeader(testAction));
            reply->Headers.Add(MessageIdHeader());
            reply->Idempotent = true;
            Trace.WriteInfo(TraceType, "[receiver] sending {0}", reply->MessageId);
            receiver->SendOneWay(st, std::move(reply));
        });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        bool receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(1));
        expect(!(receivedReplyOne)) << fatal;

        TcpTestMessage body(L"Message message message message oh yeah");
        auto request(std::make_unique<Message>(body));
        request->Headers.Add(ActionHeader(testAction));
        request->Headers.Add(MessageIdHeader());
        Random r;
        if (r.Next() % 2)
        {
            Trace.WriteInfo(TraceType, "sender: changing idempotency more than once");
            request->Idempotent = true;
            request->Idempotent = false;
        }

        Trace.WriteInfo(TraceType, "[sender] sending {0}", request->MessageId);
        sender->SendOneWay(target, std::move(request));

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedReplyOne) << fatal;

        expect(sender->SendTargetCount() > 0) << fatal;
        expect(receiver->SendTargetCount() > 0) << fatal;
        // Verify SendTarget cleanup

        target->TargetDown(); // break connection for receiver
        target = nullptr; // release our reference

        std::size_t targetCountInSender = 0;
        std::size_t targetCountInReceiver = 0;
        for (int i = 0; i < 600; ++i)
        {
            targetCountInSender = sender->SendTargetCount();
            targetCountInReceiver = receiver->SendTargetCount();
            if (targetCountInSender || targetCountInReceiver)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else
            {
                break;
            }
        }

        Trace.WriteInfo(TraceType, "sender->SendTargetCount(): {0}", targetCountInSender);
        expect(targetCountInSender == 0) << fatal;
        Trace.WriteInfo(TraceType, "receiver->SendTargetCount(): {0}", targetCountInReceiver);
        expect(targetCountInReceiver == 0) << fatal;

        expect(sender->Start().ReadValue() == ErrorCodeValue::InvalidState) << fatal;

        sender->Stop(TimeSpan::FromSeconds(10));
        receiver->Stop(TimeSpan::FromSeconds(10));
    }

    void TcpTransportTests::DrainTest(int messageSize, bool successExpected, Common::TimeSpan drainTimeout)
    {
        auto & transportConfig = TransportConfig::GetConfig();
        auto savedSizeLimit = transportConfig.DefaultSendQueueSizeLimit;
        transportConfig.DefaultSendQueueSizeLimit = 0;
        auto savedExpiration = transportConfig.DefaultOutgoingMessageExpiration;
        transportConfig.DefaultOutgoingMessageExpiration = TimeSpan::Zero;
        auto savedCloseDrainTimeout = transportConfig.CloseDrainTimeout;
        transportConfig.CloseDrainTimeout = drainTimeout;
        auto restore = Common::OnScopeExit([&] {
            transportConfig.DefaultSendQueueSizeLimit = savedSizeLimit;
            transportConfig.DefaultOutgoingMessageExpiration = savedExpiration;
            transportConfig.CloseDrainTimeout = savedCloseDrainTimeout;
        });

        auto sender = TcpDatagramTransport::CreateClient();
        auto receiver = TcpDatagramTransport::Create(L"127.0.0.1:0");

        AutoResetEvent receivedEnoughMessages;

        const std::int32_t sendTotal = 400;
        std::shared_ptr<Common::atomic_long> receiveCount = std::make_shared<Common::atomic_long>(0);

        auto bodyByteBlock = std::make_shared<std::vector<std::byte>>(messageSize);
        for (int i = 0; i < messageSize; ++i)
        {
            (*bodyByteBlock)[i] = static_cast<std::byte>(i & 0xff); // set up pattern for receiving side to verify
        }

        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&receivedEnoughMessages, sendTotal, receiveCount, successExpected, bodyByteBlock](MessageUPtr & msg, ISendTarget::SPtr const &)
            {
                ++(*receiveCount);

                std::int32_t receivedSoFar = receiveCount->load();
                Trace.WriteInfo(
                    TraceType, "DrainTest: received {0}, header = {1}, body = {2}, total message received = {3}",
                    msg->TraceId(), msg->SerializedHeaderSize(), msg->SerializedBodySize(), receivedSoFar);

                //verify message body
                std::vector<const_buffer> buffers;
                expect(msg->GetBody(buffers)) << fatal;
                int byteCount = 0;
                for(auto const & buffer : buffers)
                {
                    if(memcmp(bodyByteBlock->data() + byteCount, buffer.data(), buffer.size()) != 0)
                    {
                        expect(false) << "body verification failed" << fatal;
                    }
                    
                    byteCount += static_cast<int>(buffer.size());
                }

                if (receivedSoFar == sendTotal)
                {
                    Trace.WriteInfo(TraceType, "Received enough messages.");
                    receivedEnoughMessages.Set();
                }

                // Use TCP back pressure to slow down sending side
                if (successExpected)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                else
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                }
            });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        auto target = sender->ResolveTarget(receiver->ListenAddress());

        std::vector<const_buffer> buffers;
        const_buffer myBuffer(bodyByteBlock->data(), messageSize);
        buffers.push_back(myBuffer);

        std::shared_ptr<Common::atomic_long> callbackCounter = std::make_shared<Common::atomic_long>(0);

        Transport::Message::DeleteCallback callback = [callbackCounter, sender](std::vector<Common::const_buffer> const &, void *)
        {
            ++(*callbackCounter);

            if (callbackCounter->load() % 100 == 0)
            {
                Trace.WriteInfo(TraceType, "Deleted {0} messages", callbackCounter->load());
            }
        };

        for (int i = 0; i < sendTotal; ++i)
        {
            auto oneway(std::make_unique<Message>(buffers, callback, bodyByteBlock->data()));
            oneway->Headers.Add(MessageIdHeader());
            oneway->Headers.Add(ActionHeader(testAction));
            Trace.WriteInfo(TraceType, "sending {0}: header = {1}, body = {2}", oneway->TraceId(), oneway->SerializedHeaderSize(), oneway->SerializedBodySize());
            sender->SendOneWay(target, std::move(oneway));
        }

        Trace.WriteInfo(TraceType, "All messages have been queued");

        // Wait for the first message to be received by stopping sender, otherwise draining may not be triggered
        TTestUtil::WaitUntil([&] { return receiveCount->load() > 0; }, TimeSpan::FromSeconds(10));
        Trace.WriteInfo(TraceType, "The first message has reached receiver");

        sender->Stop();
        Trace.WriteInfo(TraceType, "Sender has been stopped, draining in progress ...");

        bool waitSucceeded = receivedEnoughMessages.WaitOne(TimeSpan::FromSeconds(5) + drainTimeout);
        expect(waitSucceeded == successExpected) << fatal;

        if (successExpected)
        {
            for (int i = 0; i < 100 && (receiveCount->load() < sendTotal); ++ i)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }

        Trace.WriteInfo(TraceType, "Received {0} messages, send total = {1}", receiveCount->load(), sendTotal);

        receiver->Stop();
    }

    void TcpTransportTests::ClientTcpTest(std::wstring const & serverAddress)
    {
        auto sender = TcpDatagramTransport::CreateClient();
        auto receiver = TcpDatagramTransport::Create(serverAddress);

        AutoResetEvent replyReceived;
        sender->SetMessageHandler([&replyReceived](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got a message");

            replyReceived.Set();
        });

        AutoResetEvent messageReceived;
        receiver->SetMessageHandler([&receiver, &sender, &messageReceived](MessageUPtr &, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message");

            messageReceived.Set();

            // ping back
            receiver->SendOneWay(st, std::make_unique<Message>());
        });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;
        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        bool receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(1));
        expect(!(receivedReplyOne)) << fatal;
            
        TcpTestMessage body(L"Message message message message oh yeah");
        sender->SendOneWay(target, std::make_unique<Message>(body));

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedReplyOne) << fatal;

        sender->Stop();
        receiver->Stop();
    }

    void TcpTransportTests::ConnectionFaultTest_SenderClose(bool abortConnection)
    {
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent receiverGotConnectionFault(false);
        receiver->SetConnectionFaultHandler(
            [&receiverGotConnectionFault, abortConnection](ISendTarget const &, ErrorCode fault) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got connetion fault {0}", fault);
            receiverGotConnectionFault.Set();
        });

        AutoResetEvent receiverGotMessage(false);
        receiver->SetMessageHandler([&receiver, &receiverGotMessage](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got message {0}", msg->TraceId());
            receiverGotMessage.Set();

            auto reply(std::make_unique<Message>());
            reply->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "[receiver] sending reply {0}", reply->TraceId());
            receiver->SendOneWay(st, std::move(msg));
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        auto sender = TcpDatagramTransport::CreateClient();

        AutoResetEvent senderGotConnectionFault(false);
        ErrorCode senderConnectionFault;
        sender->SetConnectionFaultHandler(
            [&senderConnectionFault, &senderGotConnectionFault](ISendTarget const &, ErrorCode fault) -> void
            {
                Trace.WriteInfo(TraceType, "[sender] got connetion fault {0}", fault);
                senderConnectionFault = fault;
                senderGotConnectionFault.Set();
            });

        AutoResetEvent senderGotMessage(false);
        sender->SetMessageHandler([&senderGotMessage](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got message");
            senderGotMessage.Set();
        });

        expect(sender->Start().IsSuccess()) << fatal;

        auto target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        auto msg(std::make_unique<Message>());
        msg->Headers.Add(MessageIdHeader());
        Trace.WriteInfo(TraceType, "[sender] sending message {0}", msg->TraceId());
        sender->SendOneWay(target, std::move(msg));

        expect(receiverGotMessage.WaitOne(TimeSpan::FromSeconds(15))) << fatal;
        expect(senderGotMessage.WaitOne(TimeSpan::FromSeconds(15))) << fatal;

        if (abortConnection)
        {
            Trace.WriteInfo(TraceType, "[sender] abort target to trigger connection fault");
            ((TcpSendTarget&)(*target)).Abort();
        }
        else
        {
            Trace.WriteInfo(TraceType, "[sender] close target to trigger connection fault");
            target->Reset();
        }

        expect(receiverGotConnectionFault.WaitOne(TimeSpan::FromSeconds(15))) << fatal;
        expect(senderGotConnectionFault.WaitOne(TimeSpan::FromSeconds(15))) << fatal;

#ifndef PLATFORM_UNIX
        expect(senderConnectionFault.ReadValue() == (abortConnection? ErrorCodeValue::OperationCanceled : ErrorCodeValue::Success)) << fatal;
#endif

        receiver->Stop();
        sender->Stop();
    }

    void TcpTransportTests::ConnectionFaultTest_ReceiverClose(bool abortConnection)
    {
        auto receiver = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());

        AutoResetEvent receiverGotConnectionFault(false);
        receiver->SetConnectionFaultHandler(
            [&receiverGotConnectionFault](ISendTarget const &, ErrorCode fault) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got connetion fault {0}", fault);
            receiverGotConnectionFault.Set();
        });

        receiver->SetMessageHandler([&receiver, abortConnection](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got message {0}", msg->TraceId());

            if (abortConnection)
            {
                Trace.WriteInfo(TraceType, "[receiver] abort target to trigger connection fault");
                ((TcpSendTarget&)(*st)).Abort();
            }
            else
            {
                Trace.WriteInfo(TraceType, "[receiver] close target to trigger connection fault");
                st->Reset();
            }
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        auto sender = TcpDatagramTransport::CreateClient();

        AutoResetEvent senderGotConnectionFault(false);
        ErrorCode senderConnectionFault;
        sender->SetConnectionFaultHandler(
            [&senderConnectionFault, &senderGotConnectionFault](ISendTarget const &, ErrorCode fault) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got connetion fault {0}", fault);
            senderConnectionFault = fault;
            senderGotConnectionFault.Set();
        });

        expect(sender->Start().IsSuccess()) << fatal;

        auto target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        auto msg(std::make_unique<Message>());
        msg->Headers.Add(MessageIdHeader());
        Trace.WriteInfo(TraceType, "[sender] sending message {0}", msg->TraceId());
        sender->SendOneWay(target, std::move(msg));

        expect(receiverGotConnectionFault.WaitOne(TimeSpan::FromSeconds(15))) << fatal;
        expect(senderGotConnectionFault.WaitOne(TimeSpan::FromSeconds(15))) << fatal;
        expect(senderConnectionFault.ReadValue() == ErrorCodeValue::ConnectionClosedByRemoteEnd) << fatal;
    }


    void TcpTransportTests::SendQueueExpirationTest(SecurityProvider::Enum provider)
    {
        TimeSpan outgoingMessageExpiration = TimeSpan::FromSeconds(10);

        // Disable receiving message in this test
        auto savedCheckInterval = TransportConfig::GetConfig().OutgoingMessageExpirationCheckInterval;
        TransportConfig::GetConfig().OutgoingMessageExpirationCheckInterval =
            TimeSpan::FromMilliseconds(outgoingMessageExpiration.TotalMilliseconds() / 2.0);

        auto restore = Common::OnScopeExit([=] {
            TransportConfig::GetConfig().OutgoingMessageExpirationCheckInterval = savedCheckInterval;
        });

        auto sender = TcpDatagramTransport::CreateClient(L"Sender", L"SendQueueExpirationTest");
        sender->SetOutgoingMessageExpiration(outgoingMessageExpiration);

        auto receiver = TcpDatagramTransport::Create(
            TTestUtil::GetListenAddress(),
            L"Receiver",
            L"SendQueueExpirationTest");

        TimeSpan receiveBlockingTime = TimeSpan::FromMilliseconds(outgoingMessageExpiration.TotalMilliseconds() * 2.0);
        AutoResetEvent messageReceived(false);
        Common::atomic_bool firstReceiveCallback(true);
        std::uint32_t lastReceivedMessageIndex;

        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [receiveBlockingTime, &messageReceived, &firstReceiveCallback, &lastReceivedMessageIndex]
        (MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", message->MessageId, st->Address());
            lastReceivedMessageIndex = message->MessageId.Index;
            messageReceived.Set();

            if (firstReceiveCallback.exchange(false))
            {
                Trace.WriteInfo(TraceType, "[receiver] suspend receiving for {0} to trigger message backup on sender", receiveBlockingTime);
                auto target = std::static_pointer_cast<TcpSendTarget>(st);
                target->Test_SuspendReceive();
                Threadpool::Post([target] { target->Test_ResumeReceive(); }, receiveBlockingTime);
            }
        });

        SecuritySettings securitySettings = TTestUtil::CreateTestSecuritySettings(provider);
        expect(receiver->SetSecurity(securitySettings).IsSuccess()) << fatal;
        expect(sender->SetSecurity(securitySettings).IsSuccess()) << fatal;

        ManualResetEvent connectionFaulted(false);
        sender->SetConnectionFaultHandler([&connectionFaulted](ISendTarget const &, ErrorCode fault)
        {
            Trace.WriteError(TraceType, "[sender] unexpected connection fault: {0}", fault);
            connectionFaulted.Set();
        });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress(), L"", TransportSecurity().LocalWindowsIdentity());
        expect(target) << fatal;

        auto firstMsg = std::make_unique<Message>();
        firstMsg->Headers.Add(ActionHeader(testAction));
        firstMsg->Headers.Add(MessageIdHeader());
        sender->SendOneWay(target, std::move(firstMsg));
        expect(messageReceived.WaitOne(outgoingMessageExpiration + TimeSpan::FromSeconds(30))) << fatal;

        std::shared_ptr<ManualResetEvent> messageExpired = std::make_shared<ManualResetEvent>(false);
        Stopwatch stopwatch;
        stopwatch.Start();

        while (!messageExpired->WaitOne(TimeSpan::Zero) && (stopwatch.Elapsed <= receiveBlockingTime))
        {
            TestMessageBody body(8192);
            auto testMsg(std::make_unique<Message>(body));
            testMsg->Headers.Add(ActionHeader(testAction));
            testMsg->Headers.Add(MessageIdHeader());
            testMsg->SetSendStatusCallback([messageExpired](ErrorCode const & failure, MessageUPtr&&)
            {
                if (failure.IsError(ErrorCodeValue::MessageExpired))
                {
                    Trace.WriteInfo(TraceType, "[sender] message expired");
                    messageExpired->Set();
                }
            });

            sender->SendOneWay(target, std::move(testMsg));
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        stopwatch.Stop();

        expect(messageExpired->WaitOne(TimeSpan::Zero)) << fatal;

        // verify message can reach destination after message expiration happens, without having connection fault
        for (int i = 0; i < 2000; ++ i)
        {
            auto newMsg = std::make_unique<Message>();
            newMsg->Headers.Add(ActionHeader(testAction));
            newMsg->Headers.Add(MessageIdHeader());
            std::uint32_t sendingIndex = newMsg->MessageId.Index;
            sender->SendOneWay(target, std::move(newMsg));

            if (messageReceived.WaitOne(TimeSpan::FromMilliseconds(10)) && (sendingIndex == lastReceivedMessageIndex))
            {
                break;
            }
        }

        expect(!(connectionFaulted.WaitOne(TimeSpan::FromSeconds(1)))) << fatal;
        sender->RemoveConnectionFaultHandler();

        sender->Stop();
        receiver->Stop();
    }

    void TcpTransportTests::TargetInstanceTestSendRequest(
        IDatagramTransportSPtr const & srcNode,
        ISendTarget::SPtr const & target,
        std::wstring const & action)
    {
        auto request = std::make_unique<Message>();
        request->Headers.Add(ActionHeader(action));
        request->Headers.Add(MessageIdHeader());
        Trace.WriteInfo(
            TraceType,
            "node1 sending request {0} to {1} at {2}",
            request->TraceId(), TextTracePtr(target.get()), target->Address());

        srcNode->SendOneWay(target, std::move(request));
    }

    void TcpTransportTests::TargetInstanceTestCheckConnecitonCount(
        ISendTarget::SPtr const & target,
        std::wstring const & connectionType,
        std::size_t expected)
    {
        std::size_t connectionCount = target->ConnectionCount();
        Trace.WriteInfo(
            TraceType,
            "{0} connection count = {1}, expected = {2}",
            connectionType, connectionCount, expected);

        expect(connectionCount == expected) << fatal;
    }
}
