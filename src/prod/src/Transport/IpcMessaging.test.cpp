// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include <cstdint>
#include "Transport/IpcDeclarations.h"
#include "Transport/TransportConfig.h"
#include "Transport/TransportSecurity.h"
#include "TestCommon.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.transport.endpoints;

using boost::ut::expect;
using boost::ut::fatal;

namespace Transport
{
    using namespace Common;

    typedef std::shared_ptr<IpcServer> IpcServerSPtr;
    typedef std::shared_ptr<IpcClient> IpcClientSPtr;

    class IpcTestBase
    {
    protected:
        IpcTestBase()
            : serverSideActor_(Actor::IpcTestActor1)
            , clientSideActor_(Actor::IpcTestActor2)
        {
            expect(Setup()) << fatal;
        }

        bool Setup();

        Actor::Enum serverSideActor_;
        Actor::Enum clientSideActor_;

        void OnewayTest(bool secureMode);
        void RequestReplyTest(bool secureMode);
        void ReconnectTest(bool secureMode);

        IpcServerSPtr OpenServer(std::wstring const & serverAddress, bool secureMode);
        IpcServerSPtr OpenServer(
            std::wstring const & serverAddress,
            std::wstring const & serverAddress2,
            bool secureMode);

        IpcClientSPtr OpenClient(
            std::wstring const & clientId,
            std::wstring const & serverAddress,
            bool secureMode);

        void CloseServer(IpcServerSPtr server);
        void CloseClient(IpcClientSPtr client);
        void Cleanup();

        MessageUPtr CreateServerMessage(Actor::Enum actor);
        MessageUPtr CreateClientMessage(Actor::Enum actor);
        MessageUPtr CreateClientMessageLong(Actor::Enum actor);

        class TestRoot : public Common::ComponentRoot
        {
        public:
            ~TestRoot() {}

            IpcServerSPtr server_;
            IpcClientSPtr client_;
            std::vector<IpcClientSPtr> clients_;
        };

        std::shared_ptr<TestRoot> root_;
    };


    Common::StringLiteral const TraceType("IpcTests");
    namespace IpcTests
    {
    struct Cases : IpcTestBase
    {
        void OnewayTestNonSecure();
        void RequestReplyTestNonSecure();
        void InvalidAddressTest();
        void SecuredOnewayTest();
        void SecuredRequestReplyTest();
        void ClientNotFoundTest();
        void ReconnectTestNonSecure();
        void ReconnectTestSecure();
        void RequestReplyMessageTooLongTest_WithWindowsSecurity();
        void DualListener();
    };

    void Cases::OnewayTestNonSecure()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        OnewayTest(false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifndef PLATFORM_UNIX
    void Cases::RequestReplyTestNonSecure()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RequestReplyTest(false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }
#endif

    void Cases::InvalidAddressTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring serverName;
        auto error = TcpTransportUtility::GetLocalFqdn(serverName);
        expect(error.IsSuccess()) << fatal;

        std::wstring localhost = L"localhost";
        expect(!(StringUtility::AreEqualCaseInsensitive(serverName, localhost))) << fatal;

        std::wstring serverAddress = serverName + L":1234";
        Trace.WriteInfo(TraceType, "test with invalid IPC address {0}", serverAddress);
        {
            auto server = std::make_shared<IpcServer>(
                *root_, serverAddress, L"IpcServer", false /* disallow use of unreliable transport */, L"IpcTestBase::InvalidAddressTest");
            expect(server->Open().IsError(ErrorCodeValue::InvalidAddress)) << fatal;
        }

#ifndef PLATFORM_UNIX
        std::vector<Endpoint> addresses;
        expect(TcpTransportUtility::TryResolveHostNameAddress(serverAddress, ResolveOptions::Unspecified, addresses).IsSuccess()) << fatal;
        serverAddress = addresses[0].ToString();
        Trace.WriteInfo(TraceType, "test with invalid IPC address {0}", serverAddress);
        {
            auto server = std::make_shared<IpcServer>(
                *root_, serverAddress, L"IpcServer", false /* disallow use of unreliable transport */, L"IpcTestBase::InvalidAddressTest");
            expect(server->Open().IsError(ErrorCodeValue::InvalidAddress)) << fatal;
        }
#endif

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifndef PLATFORM_UNIX
    void Cases::SecuredOnewayTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        OnewayTest(true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SecuredRequestReplyTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RequestReplyTest(true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }
#endif

    void Cases::ClientNotFoundTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto cleanup = Common::OnScopeExit([this] { Cleanup(); });

        // set up IpcServer
        auto& server = root_->server_;
        std::wstring serverListenAddress = TTestUtil::GetListenAddress();
        server = OpenServer(serverListenAddress, false);

        ErrorCode errorCode = server->SendOneWay(L"NoSuchClient", CreateServerMessage(clientSideActor_));
        expect(errorCode.IsError(ErrorCodeValue::NotFound)) << fatal;

        Common::AutoResetEvent requestCompleted(false);
        server->BeginRequest(
            CreateServerMessage(clientSideActor_),
            L"NotSuchClient",
            Common::TimeSpan::MaxValue,
            [&] (AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                ErrorCode endRequestErrorCode = server->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsError(ErrorCodeValue::NotFound)) << fatal;
                requestCompleted.Set();
            },
            Common::AsyncOperationSPtr());

        requestCompleted.WaitOne(TimeSpan::FromSeconds(30));

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ReconnectTestNonSecure()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ReconnectTest(false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifndef PLATFORM_UNIX
    void Cases::ReconnectTestSecure()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ReconnectTest(true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    //message size checking only works in secure mode, but Windwos security (default security provider for IPC)
    //is not supported on Linux, thus OpenServer(secureMode=true) is not supproted on Linux.
    void Cases::RequestReplyMessageTooLongTest_WithWindowsSecurity()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        KFinally([this] { Cleanup(); });

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        Assert::DisableTestAssertInThisScope disableTestAssertInThisScope;

        std::wstring clientStr = L"client";        

        auto& server = root_->server_;
        auto& client = root_->client_;

        std::wstring serverListenAddress = TTestUtil::GetListenAddress();
        server = OpenServer(serverListenAddress, true);
        auto isMessageHandled = std::make_shared<AutoResetEvent>(false);
        server->RegisterMessageHandler(
            serverSideActor_,
            [=] (MessageUPtr & message, IpcReceiverContextUPtr & context)
            {
                if (message->Headers.ExpectsReply)
                {
                    context->Reply(CreateServerMessage(clientSideActor_));
                }
            },
            true/*dispatchOnTransportThread*/);
        
        client = OpenClient(clientStr, serverListenAddress, true);

        Trace.WriteInfo(TraceType, "ping first to make sure security negotiation is completed before testing request dropping on sending side");
        auto ping = std::make_unique<Message>();
        ping->Headers.Add(ActorHeader(serverSideActor_));
        ping->Headers.Add(MessageIdHeader());
        ping->Headers.Add(ExpectsReplyHeader(true));
        client->BeginRequest(
            std::move(ping),
            Common::TimeSpan::MaxValue,
            [=](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                auto endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << fatal;
                isMessageHandled->Set();
            },
            Common::AsyncOperationSPtr());

        expect(isMessageHandled->WaitOne(TimeSpan::FromSeconds(10))) << fatal;

        Common::Stopwatch timer;
        timer.Start();

        Trace.WriteInfo(TraceType, "testing request size checking on client side");
        client->BeginRequest(
            CreateClientMessageLong(serverSideActor_),
            Common::TimeSpan::MaxValue,
            [=] (AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply;
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsError(Common::ErrorCodeValue::MessageTooLarge)) << fatal;
                isMessageHandled->Set();
            },
            Common::AsyncOperationSPtr());

        isMessageHandled->WaitOne( TimeSpan::FromSeconds(10) );
        timer.Stop();
        expect(timer.Elapsed < TimeSpan::FromSeconds(10)) << fatal;  //verify that Timeout didn't occur.

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    void Cases::DualListener()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto cleanup = Common::OnScopeExit([this] { Cleanup(); });

        Endpoint ep;
        auto err = TcpTransportUtility::GetFirstLocalAddress(ep, ResolveOptions::IPv4);
        expect(err.IsSuccess()) << fatal;
        std::vector<std::wstring> addresses = { TTestUtil::GetListenAddress(), wformatString("{0}", ep) };

        auto& server = root_->server_;
        auto& clients = root_->clients_;

        std::wstring clientIdArray[] = { L"client0", L"client1" };
        std::int32_t const numberOfClients = sizeof(clientIdArray) / sizeof(std::wstring);

        server = OpenServer(addresses[0], addresses[1], false);
        std::vector<std::wstring> serverListenAddresses = { server->TransportListenAddress, server->TransportListenAddressTls};

        Common::atomic_long serverRequestCounter;
        ManualResetEvent serverReceivedAllRequests(false);
        server->RegisterMessageHandler(
            serverSideActor_,
            [&](MessageUPtr & message, IpcReceiverContextUPtr & context)
            {
                bool foundClientId = false;
                for (std::int32_t i = 0; i < numberOfClients; ++i)
                {
                    if (context->From == clientIdArray[i])
                    {
                        foundClientId = true;
                    }
                }

                expect(foundClientId) << fatal;

                if (message->Headers.ExpectsReply)
                {
                    if (++serverRequestCounter == numberOfClients)
                    {
                        serverReceivedAllRequests.Set();
                    }

                    context->Reply(CreateServerMessage(clientSideActor_));
                }
            },
            true/*dispatchOnTransportThread*/);

        Common::atomic_long clientRequestCounter;
        Common::atomic_long clientReplyCounter;
        ManualResetEvent clientReceivedAllReplies(false);
        for (std::size_t i = 0; i < numberOfClients; ++i)
        {
            auto client = OpenClient(clientIdArray[i], serverListenAddresses[i], false);
            clients.push_back(client);
            client->RegisterMessageHandler(
                clientSideActor_,
                [&](MessageUPtr & message, IpcReceiverContextUPtr & context)
                {
                    Trace.WriteInfo(TraceType, "client got a message {0} {1}", message->TraceId(), message->IsReply());
                    expect(context->From.empty()) << fatal;

                    if (message->Headers.ExpectsReply)
                    {
                        Trace.WriteInfo(TraceType, "This is a request from server");
                        ++clientRequestCounter;
                        context->Reply(CreateClientMessage(serverSideActor_));
                    }
                },
                true/*dispatchOnTransportThread*/);

            // Send request from client to server
            client->BeginRequest(
                CreateClientMessage(serverSideActor_),
                Common::TimeSpan::MaxValue,
                [&](AsyncOperationSPtr const & operation)
                {
                    MessageUPtr reply;
                    ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                    expect(endRequestErrorCode.IsSuccess()) << "Client got a reply" << fatal;
                    Trace.WriteInfo(TraceType, "client got a reply {0}", reply->TraceId());
                    if (++clientReplyCounter == numberOfClients)
                    {
                        clientReceivedAllReplies.Set();
                    }
                },
                Common::AsyncOperationSPtr());
        }

        serverReceivedAllRequests.WaitOne(TimeSpan::FromMinutes(1));

        // Send request from server to client
        Trace.WriteInfo(TraceType, "Sending requests from server to clients...");
        Common::atomic_long serverReplyCounter;
        Common::ManualResetEvent serverReceivedAllReplies(false);
        for (std::wstring const & clientId : clientIdArray)
        {
            server->BeginRequest(
                CreateServerMessage(clientSideActor_),
                clientId,
                Common::TimeSpan::MaxValue,
                [&](AsyncOperationSPtr const & operation)
                {
                    MessageUPtr reply;
                    ErrorCode endRequestErrorCode = server->EndRequest(operation, reply);
                    expect(endRequestErrorCode.IsSuccess()) << "server got a reply" << fatal;
                    Trace.WriteInfo(TraceType, "server got a reply {0}", reply->TraceId());
                    if (++serverReplyCounter == numberOfClients)
                    {
                        serverReceivedAllReplies.Set();
                    }
                },
                Common::AsyncOperationSPtr());
        }

        clientReceivedAllReplies.WaitOne(TimeSpan::FromMinutes(2));
        serverReceivedAllReplies.WaitOne(TimeSpan::FromMinutes(2));

        expect(numberOfClients == serverRequestCounter.load()) << fatal;
        expect(numberOfClients == serverReplyCounter.load()) << fatal;
        expect(numberOfClients == clientRequestCounter.load()) << fatal;
        expect(numberOfClients == clientReplyCounter.load()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"IpcTests"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
        "IpcTests/OnewayTestNonSecure"_test = [] { Cases().OnewayTestNonSecure(); };
#ifndef PLATFORM_UNIX
        "IpcTests/RequestReplyTestNonSecure"_test = [] { Cases().RequestReplyTestNonSecure(); };
#endif
        "IpcTests/InvalidAddressTest"_test = [] { Cases().InvalidAddressTest(); };
#ifndef PLATFORM_UNIX
        "IpcTests/SecuredOnewayTest"_test = [] { Cases().SecuredOnewayTest(); };
        "IpcTests/SecuredRequestReplyTest"_test = [] { Cases().SecuredRequestReplyTest(); };
#endif
        "IpcTests/ClientNotFoundTest"_test = [] { Cases().ClientNotFoundTest(); };
        "IpcTests/ReconnectTestNonSecure"_test = [] { Cases().ReconnectTestNonSecure(); };
#ifndef PLATFORM_UNIX
        "IpcTests/ReconnectTestSecure"_test = [] { Cases().ReconnectTestSecure(); };
        "IpcTests/RequestReplyMessageTooLongTest_WithWindowsSecurity"_test = [] { Cases().RequestReplyMessageTooLongTest_WithWindowsSecurity(); };
#endif
        boost::ut::tag("manual") / "IpcTests/DualListener"_test = [] { Cases().DualListener(); };
    };
    }

    bool IpcTestBase::Setup()
    {
        root_ = std::make_shared<TestRoot>();
        return true;
    }

    void IpcTestBase::OnewayTest(bool secureMode)
    {
        auto cleanup = Common::OnScopeExit([this] { Cleanup(); });

        std::wstring clientIdArray[] = {L"client0", L"client1"};
        std::int32_t const numberOfClients = sizeof(clientIdArray)/sizeof(std::wstring);

        auto& server = root_->server_;
        auto& clients = root_->clients_;

        // set up IpcServer
        std::wstring serverListenAddress = TTestUtil::GetListenAddress();
        server = OpenServer(serverListenAddress, secureMode);
        Common::atomic_long serverRequestCounter;
        Common::ManualResetEvent serverReceiveDone(false);

        server->RegisterMessageHandler(
            serverSideActor_,
            [&] (MessageUPtr & msg, IpcReceiverContextUPtr & context)
            {
                Trace.WriteInfo(TraceType, "server received {0} from {1}", msg->TraceId(), context->From);

                bool foundClientId = false;
                for (std::int32_t i = 0; i < numberOfClients; ++ i)
                {
                    if (context->From == clientIdArray[i])
                    {
                        foundClientId = true;
                    }
                }

                expect(foundClientId) << fatal;

                Trace.WriteInfo(TraceType, "server sending response");
                server->SendOneWay(context->From, CreateServerMessage(clientSideActor_));
                if (++ serverRequestCounter == numberOfClients)
                {
                    Trace.WriteInfo(TraceType, "set serverReceiveDone");
                    serverReceiveDone.Set();
                }
            },
            true/*dispatchOnTransportThread*/);

        Common::atomic_long clientMessageCounterArray[numberOfClients];

        Common::atomic_long clientMessageTotal;
        Common::ManualResetEvent clientReceivedAllRequests(false);

        for(int i = 0; i < numberOfClients; i++)
        {
            auto client = OpenClient(clientIdArray[i], serverListenAddress, secureMode);
            clients.push_back(client);
            Common::atomic_long & messageCounter = clientMessageCounterArray[i];

            client->RegisterMessageHandler(
                clientSideActor_,
                [&] (MessageUPtr &, IpcReceiverContextUPtr & context)
                {
                    expect(context->From.empty()) << fatal;
                    ++ messageCounter;
                    if (++ clientMessageTotal == numberOfClients * 2)
                    {
                        clientReceivedAllRequests.Set();
                    }
                },
                true/*dispatchOnTransportThread*/);
        }

        for (auto const & client : clients)
        {
            Trace.WriteInfo(TraceType, "{0} sending bad message", client->ClientId);
            client->SendOneWay(CreateClientMessage(Actor::GenericTestActor)); // message will be dropped
            Trace.WriteInfo(TraceType, "{0} sending good message", client->ClientId);
            client->SendOneWay(CreateClientMessage(serverSideActor_));
        }

        expect(serverReceiveDone.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        Trace.WriteInfo(TraceType, "serverReceiveDone.WaitOne returned, serverRequestCounter = {0}", serverRequestCounter.load());

        // Send from server to clients
        for (std::wstring const & clientId : clientIdArray)
        {
            Trace.WriteInfo(TraceType, "server sending bad message");
            server->SendOneWay(clientId, CreateServerMessage(Actor::GenericTestActor2)); // message will be dropped
            Trace.WriteInfo(TraceType, "server sending good message");
            server->SendOneWay(clientId, CreateServerMessage(clientSideActor_));
        }

        clientReceivedAllRequests.WaitOne(TimeSpan::FromMinutes(2));
        Trace.WriteInfo(
            TraceType,
            "clientReceivedAllRequests.WaitOne returned, serverRequestCounter = {0}, clientMessageTotal = {1}",
            serverRequestCounter.load(), clientMessageTotal.load());

        expect(2 == serverRequestCounter.load()) << fatal;
        expect(numberOfClients * 2 == clientMessageTotal.load()) << fatal;
        for (Common::atomic_long const & counter : clientMessageCounterArray)
        {
            auto value = counter.load();
            Trace.WriteInfo(TraceType, "counter = {0}", value);
            expect(2 == value) << fatal;
        }
    }

    void IpcTestBase::ReconnectTest(bool secureMode)
    {
        auto cleanup = Common::OnScopeExit([this] { Cleanup(); });

        auto saved = TransportConfig::GetConfig().IpcReconnectDelay;
        auto restore = Common::OnScopeExit([=] { TransportConfig::GetConfig().IpcReconnectDelay = saved; });

        std::wstring clientId = L"clientX";

        auto& server = root_->server_;
        auto& client = root_->client_;

        // set up IpcServer
        std::wstring serverListenAddress = TTestUtil::GetListenAddress();
        server = OpenServer(serverListenAddress, secureMode);
        Common::atomic_long serverRequestCounter;
        auto serverReceivedClientRequest = std::make_shared<AutoResetEvent>(false);

        server->RegisterMessageHandler(
            serverSideActor_,
            [serverReceivedClientRequest] (MessageUPtr & message, IpcReceiverContextUPtr & context)
            {
                Trace.WriteInfo(
                    TraceType, "ipcServer: got message {0} from {1}",
                    message->TraceId(), context->From);

                Trace.WriteInfo(TraceType, "ipcServer: kill client connection to trigger reconnect");
                context->ReplyTarget->Reset();

                serverReceivedClientRequest->Set();
            },
            true/*dispatchOnTransportThread*/);

        auto clientReceivedServerMessage = std::make_shared<AutoResetEvent>(false);
        client = OpenClient(clientId, serverListenAddress, secureMode);
        client->RegisterMessageHandler(
            clientSideActor_,
            [clientReceivedServerMessage] (MessageUPtr & message, IpcReceiverContextUPtr & context)
            {
                Trace.WriteInfo(TraceType, "client got message {0} from {1}", message->TraceId(), context->From);
                expect(context->From.empty()) << fatal;
                clientReceivedServerMessage->Set();
            },
            false/*dispatchOnTransportThread*/);

        Trace.WriteInfo(TraceType, "First disable reconnect timer to test reconnect when IpcClient sends messages");
        TimeSpan savedIpcReconnectDelay = TransportConfig::GetConfig().IpcReconnectDelay;
        TransportConfig::GetConfig().IpcReconnectDelay = TimeSpan::MaxValue;
        auto restoreDelay = Common::OnScopeExit([=] { TransportConfig::GetConfig().IpcReconnectDelay = savedIpcReconnectDelay; });

        Trace.WriteInfo(TraceType, "IpcClient sending first message");
        client->SendOneWay(CreateClientMessage(serverSideActor_));
        expect(serverReceivedClientRequest->WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        Trace.WriteInfo(TraceType, "IpcServer must have started resetting the connection, now send more messages to prove that IpcClient can send after connection reset");
        bool serverReceivedMessage = false;
        for (int i = 0; i < 300; ++i)
        {
            Trace.WriteInfo(TraceType, "client sending a message");
            client->SendOneWay(CreateClientMessage(serverSideActor_));
            if (serverReceivedClientRequest->WaitOne(TimeSpan::FromMilliseconds(100)))
            {
                serverReceivedMessage = true;
                break;
            }
        }

        expect(serverReceivedMessage) << fatal;

        Trace.WriteInfo(TraceType, "Enable reconnect timer to test reconnect without outgoing messages from IpcClient");
        TransportConfig::GetConfig().IpcReconnectDelay = TimeSpan::FromMilliseconds(100);

        Trace.WriteInfo(TraceType, "IpcClient sends messages to IpcServer, who closes connection on incoming message, which triggers reconnect timer in IpcClient");
        bool serverClosedConnection = false;
        for (int i = 0; i < 300; ++i)
        {
            Trace.WriteInfo(TraceType, "client sending a message to trigger reconnect timer");
            client->SendOneWay(CreateClientMessage(serverSideActor_));
            if (serverReceivedClientRequest->WaitOne(TimeSpan::FromMilliseconds(100)))
            {
                // IpcServer must have closed or started closing the connection
                serverClosedConnection = true;
                break;
            }
        }

        expect(serverClosedConnection) << fatal;

        // sending from IpcServer to IpcClient will not succeed until IpcClient reconnect
        bool received = false;
        for (int i = 0; i < 300; ++i)
        {
            Trace.WriteInfo(TraceType, "ipcServer sending a message");
            server->SendOneWay(clientId, CreateServerMessage(clientSideActor_));
            if ((received = clientReceivedServerMessage->WaitOne(30)) == true)
            {
                break;
            }
        }
        expect(received) << fatal;
    }

    void IpcTestBase::RequestReplyTest(bool secureMode)
    {
        auto cleanup = Common::OnScopeExit([this] { Cleanup(); });

        std::wstring clientIdArray[] = {L"client0", L"client1"};
        std::int32_t const numberOfClients = sizeof(clientIdArray)/sizeof(std::wstring);

        auto& server = root_->server_;
        auto& clients = root_->clients_;

        // set up IpcServer
        std::wstring serverListenAddress = TTestUtil::GetListenAddress();
        server = OpenServer(serverListenAddress, secureMode);
        Common::atomic_long serverRequestCounter;
        Common::ManualResetEvent serverReceivedAllRequests(false);

        server->RegisterMessageHandler(
            serverSideActor_,
            [&] (MessageUPtr & message, IpcReceiverContextUPtr & context)
            {
                bool foundClientId = false;
                for (std::int32_t i = 0; i < numberOfClients; ++ i)
                {
                    if (context->From == clientIdArray[i])
                    {
                        foundClientId = true;
                    }
                }

                expect(foundClientId) << fatal;

                if (message->Headers.ExpectsReply)
                {
                    if (++ serverRequestCounter == numberOfClients)
                    {
                        serverReceivedAllRequests.Set();
                    }

                    context->Reply(CreateServerMessage(clientSideActor_));
                }
            },
            true/*dispatchOnTransportThread*/);

        Common::atomic_long clientRequestCounter;
        Common::atomic_long clientReplyCounter;
        Common::ManualResetEvent clientReceivedAllReplies(false);
        for (std::size_t i = 0; i < numberOfClients; ++ i)
        {
            auto client = OpenClient(clientIdArray[i], serverListenAddress, secureMode);
            clients.push_back(client);
            client->RegisterMessageHandler(
                clientSideActor_,
                [&] (MessageUPtr & message, IpcReceiverContextUPtr & context)
                {
                    Trace.WriteInfo(TraceType, "client got a message {0} {1}", message->TraceId(), message->IsReply());
                    expect(context->From.empty()) << fatal;

                    if (message->Headers.ExpectsReply)
                    {
                        Trace.WriteInfo(TraceType, "This is a request from server");
                        ++ clientRequestCounter;
                        context->Reply(CreateClientMessage(serverSideActor_));
                    }
                },
                true/*dispatchOnTransportThread*/);

            // Send request from client to server
            client->BeginRequest(
                CreateClientMessage(serverSideActor_),
                Common::TimeSpan::MaxValue,
                [&] (AsyncOperationSPtr const & operation)
                {
                    MessageUPtr reply;
                    ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                    expect(endRequestErrorCode.IsSuccess()) << "Client got a reply" << fatal;
                    Trace.WriteInfo(TraceType, "client got a reply {0}", reply->TraceId());
                    if (++ clientReplyCounter == numberOfClients)
                    {
                        clientReceivedAllReplies.Set();
                    }
                },
                Common::AsyncOperationSPtr());
        }

        serverReceivedAllRequests.WaitOne(TimeSpan::FromMinutes(2));

        // Send request from server to client
        Trace.WriteInfo(TraceType, "Sending requests from server to clients...");
        Common::atomic_long serverReplyCounter;
        Common::ManualResetEvent serverReceivedAllReplies(false);
        for (std::wstring const & clientId : clientIdArray)
        {
            server->BeginRequest(
                CreateServerMessage(clientSideActor_),
                clientId,
                Common::TimeSpan::MaxValue,
                [&] (AsyncOperationSPtr const & operation)
                {
                    MessageUPtr reply;
                    ErrorCode endRequestErrorCode = server->EndRequest(operation, reply);
                    expect(endRequestErrorCode.IsSuccess()) << "server got a reply" << fatal;
                    Trace.WriteInfo(TraceType, "server got a reply {0}", reply->TraceId());
                    if (++ serverReplyCounter == numberOfClients)
                    {
                        serverReceivedAllReplies.Set();
                    }
                },
                Common::AsyncOperationSPtr());
        }

        clientReceivedAllReplies.WaitOne(TimeSpan::FromMinutes(2));
        serverReceivedAllReplies.WaitOne(TimeSpan::FromMinutes(2));

        expect(numberOfClients == serverRequestCounter.load()) << fatal;
        expect(numberOfClients == serverReplyCounter.load()) << fatal;
        expect(numberOfClients == clientRequestCounter.load()) << fatal;
        expect(numberOfClients == clientReplyCounter.load()) << fatal;
    }

    void IpcTestBase::Cleanup()
    {
        for(auto & client : root_->clients_)
        {
            CloseClient(client);
        }

        if (root_->client_) CloseClient(root_->client_);
        if (root_->server_) CloseServer(root_->server_);

        root_.reset();
    }

    IpcServerSPtr IpcTestBase::OpenServer(std::wstring const & serverAddress, bool secureMode)
    {
        return OpenServer(serverAddress, L"", secureMode);
    }

    IpcServerSPtr IpcTestBase::OpenServer(std::wstring const & serverAddress, std::wstring const & serverAddress2, bool secureMode)
    {
        IpcServerSPtr server = std::make_shared<IpcServer>(
            *root_,
            serverAddress,
            serverAddress2,
            L"IpcTestBase",
            false /* disallow use of unreliable transport */,
            L"IpcTestBase");

        if (secureMode)
        {
            SecuritySettings securitySettings;
            auto error = SecuritySettings::CreateNegotiateServer(L"", securitySettings);
            expect(error.IsSuccess()) << fatal;

            expect(server->SetSecurity(securitySettings).IsSuccess()) << fatal;
        }

        auto errorCode = server->Open();
        expect(errorCode.IsSuccess()) << "IpcServer opened." << fatal;
        
        return server;
    }

    IpcClientSPtr IpcTestBase::OpenClient(
        std::wstring const & clientId,
        std::wstring const & serverAddress,
        bool secureMode)
    {
        IpcClientSPtr client = std::make_shared<IpcClient>(
            *root_, clientId, serverAddress, false /* disallow use of unreliable transport */, L"IpcTestBase");

        if (secureMode)
        {
            SecuritySettings securitySettings;
            auto error = SecuritySettings::CreateNegotiateClient(
                TransportSecurity().LocalWindowsIdentity(),
                securitySettings);

            expect(error.IsSuccess()) << fatal;
            client->SecuritySettings = securitySettings;
        }

        auto errorCode = client->Open();
        expect(errorCode.IsSuccess()) << "IpcClient opened." << fatal;
      
        return client;
    }

    void IpcTestBase::CloseClient(IpcClientSPtr client)
    {
        ErrorCode error = client->Close();
        expect(error.IsSuccess()) << fatal;
    }

    void IpcTestBase::CloseServer(IpcServerSPtr server)
    {
        ErrorCode error = server->Close();
        expect(error.IsSuccess()) << fatal;
    }

    MessageUPtr IpcTestBase::CreateServerMessage(Actor::Enum actor)
    {
        MessageUPtr message = std::make_unique<Message>();

        message->Headers.Add(MessageIdHeader());
        message->Headers.Add(ActorHeader(actor));

        return message;
    }

    MessageUPtr IpcTestBase::CreateClientMessage(Actor::Enum actor)
    {
        MessageUPtr message = std::make_unique<Message>();

        message->Headers.Add(MessageIdHeader());
        message->Headers.Add(ActorHeader(actor));

        return message;
    }

    struct IpcTestMessage : public Serialization::FabricSerializable
    {
        IpcTestMessage()
        {
        }

        IpcTestMessage(std::wstring const & message)
            : message_(message)
        {
        }

        FABRIC_FIELDS_01(message_);

        std::wstring message_;
    };

    MessageUPtr IpcTestBase::CreateClientMessageLong(Actor::Enum actor)
    {
        std::wstring requestBodyString;
        while(requestBodyString.size() * sizeof(wchar_t) < TransportSecurity::GetInternalMaxFrameSize(TransportConfig::GetConfig().IpcMaxMessageSize))
        {
            requestBodyString += L"Message ";
        }
        requestBodyString += L"oh yeah now message too long";
        IpcTestMessage requestBody(requestBodyString); 
        MessageUPtr message = std::make_unique<Message>(requestBody);
        
        //MessageUPtr message = Common::make_unique<Message>();

        message->Headers.Add(ActorHeader(actor));

        return message;
    }
}
