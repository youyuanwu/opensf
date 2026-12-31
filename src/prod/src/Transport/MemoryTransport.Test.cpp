// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/DatagramDeclarations.h"
#include "Transport/Message.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Transport;
using namespace Common;

namespace TransportUnitTest
{
    Common::StringLiteral const TraceType("MemoryTransportTests");
    namespace MemoryTransportTests
    {

    static void SimpleMessageTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::shared_ptr<IDatagramTransport> sender = DatagramTransportFactory::CreateMem(L"sender");
        expect(sender) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        AutoResetEvent replyReceived;
        sender->SetMessageHandler([&replyReceived](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got a message");

            replyReceived.Set();
        });

        std::shared_ptr<IDatagramTransport> receiver = DatagramTransportFactory::CreateMem(L"receiver");
        expect(receiver) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        receiver->SetMessageHandler([&receiver, &messageReceived](MessageUPtr &, ISendTarget::SPtr const & sender) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message");

            messageReceived.Set();

            receiver->SendOneWay(sender, std::make_unique<Message>());
        });

        bool receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(1));
        expect(!(receivedReplyOne)) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(L"receiver");
        expect(target) << fatal;

        sender->SendOneWay(target, std::make_unique<Message>());

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(5));
        expect(receivedMessageOne) << fatal;

        receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(5));
        expect(receivedReplyOne) << fatal;

        receiver->Stop();
        sender->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void InvalidTargetTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::shared_ptr<IDatagramTransport> sender = DatagramTransportFactory::CreateMem(L"invalidTargetTestSender");
        expect(sender->Start().IsSuccess()) << fatal;

        auto target = sender->ResolveTarget(L"second banana");
        expect(target) << fatal;
        std::shared_ptr<IDatagramTransport> secondBanana = DatagramTransportFactory::CreateMem(L"second banana");
        expect(secondBanana->Start().IsSuccess()) << fatal;

        sender->SendOneWay(target, std::make_unique<Message>());

        std::shared_ptr<IDatagramTransport> receiver = DatagramTransportFactory::CreateMem(L"invalidTargetTestSender");
        expect(receiver) << fatal;
        expect(!(receiver->Start().IsSuccess())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void ManyMessagesTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const int TotalMessageCount = 100;
        Common::atomic_long messageCount(0);

        std::shared_ptr<IDatagramTransport> sender = DatagramTransportFactory::CreateMem(L"manyMessagesTestSender");
        std::shared_ptr<IDatagramTransport> receiver = DatagramTransportFactory::CreateMem(L"manyMessagesTestReceiver");

        expect(sender->Start().IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        AutoResetEvent messagesReceived;

        receiver->SetMessageHandler([&messageCount, &messagesReceived, TotalMessageCount](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "received {0} from {1}", msg->TraceId(), st->Address());
            auto count = ++messageCount;

            if (count == TotalMessageCount)
            {
                messagesReceived.Set();
            }
        });

        ISendTarget::SPtr target = sender->ResolveTarget(L"manyMessagesTestReceiver");
        expect(target) << fatal;

        for (int i = 0; i < TotalMessageCount; ++i)
        {
            auto msg = std::make_unique<Message>();
            msg->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "sending {0}", msg->TraceId());
            sender->SendOneWay(target, std::move(msg));
        }

        bool receivedMessages = messagesReceived.WaitOne(TimeSpan::FromSeconds(15));
        ASSERT_IFNOT(receivedMessages, "Need to debug this");

        expect(receivedMessages) << fatal;

        expect(messageCount.load() == TotalMessageCount) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void SendToSelfTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::shared_ptr<IDatagramTransport> sender = DatagramTransportFactory::CreateMem(L"loopback");
        expect(sender) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        sender->SetMessageHandler([&messageReceived](MessageUPtr &, ISendTarget::SPtr const &) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got a message");

            messageReceived.Set();
        });

        ISendTarget::SPtr target = sender->ResolveTarget(L"loopback");
        expect(target) << fatal;

        sender->SendOneWay(target, std::make_unique<Message>());

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(5));
        expect(receivedMessageOne) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"MemoryTransportTests"> tests = []
    {
        using boost::ut::operator""_test;
        "MemoryTransportTests/SimpleMessageTest"_test = SimpleMessageTest;
        "MemoryTransportTests/InvalidTargetTest"_test = InvalidTargetTest;
        "MemoryTransportTests/ManyMessagesTest"_test = ManyMessagesTest;
        "MemoryTransportTests/SendToSelfTest"_test = SendToSelfTest;
    };
    }
}
