// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include <cstdint>
#include "Transport/DatagramDeclarations.h"
#include "Transport/Message.h"
#include "Transport/MessageHeadersCollection.h"
#include "Transport/MulticastSendTarget.h"
#include "Transport/MulticastDatagramSender.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

namespace TransportUnitTest
{
    using namespace Transport;

    Common::StringLiteral const TraceType("MulticastTransportTests");
    namespace MulticastTransportTests
    {

    class Receiver;
    class MulticastSender;

    typedef std::shared_ptr<Receiver> ReceiverSPtr;
    typedef std::shared_ptr<MulticastSender> MulticastSenderSPtr;

    class TestMessageBody : public Serialization::FabricSerializable
    {
    public:
        TestMessageBody() {}

        TestMessageBody(std::wstring&& str)
            : str_(std::move(str))
        {
        }

        std::wstring const & Value() const
        { 
            return str_; 
        }

        FABRIC_FIELDS_01(str_);

    private:
        std::wstring str_;
    };

    struct TestHeader : MessageHeader<MessageHeaderId::MulticastTest_TargetSpecificHeader>, public Serialization::FabricSerializable
    {
        TestHeader() {}

        TestHeader(std::wstring && key, std::wstring && value)
            : key_(std::move(key)), value_(std::move(value)) {}
        
        FABRIC_FIELDS_02(key_, value_);

        std::wstring const & Key() const { return key_; }
        std::wstring const & Value() const { return value_; }

    private:
        std::wstring key_;
        std::wstring value_;
    };

    struct Utility
    {
        static IDatagramTransportSPtr CreateTransport(std::wstring const & address);

        static void CreateReceivers(
            std::size_t numReceivers,
            /* [out] */ std::shared_ptr<std::vector<std::wstring>> & addresses,
            /* [out] */ std::shared_ptr<std::vector<ReceiverSPtr>> & receivers,
            bool verifyContent);

        static MulticastSenderSPtr CreateMulticastSender(/* [in] */ std::shared_ptr<std::vector<std::wstring>> const & receiverAddresses);

        static void VerifySent(int numExpected, MulticastSenderSPtr const & sender);

        static void VerifyReceived(
            MulticastSenderSPtr const & sender,
            std::shared_ptr<std::vector<ReceiverSPtr>> const & receivers,
            bool verifyBody = false,
            bool verifyHeaders = false);

    private:
        static void VerifyReceivedBody(TestMessageBody const & expectedBody, MessageUPtr const & receivedMessage);
        
        static void VerifyReceivedHeaders(MessageHeaders & expected, MessageUPtr const & receviedMessage);

        static void VerifyReceivedMessages(
            MulticastSenderSPtr const & sender, 
            ReceiverSPtr const & receiver, 
            bool verifyBody, 
            bool verifyHeaders);
    };

    struct Tests
    {
        static void TestNoHeaders(std::size_t numReceivers, int numMessages, bool verifyContent = false);
        static void TestWithHeaders(std::size_t numReceivers, int numMessages, bool verifyContent = false);

    private:
        static void Run(std::size_t numReceivers, int numMessages, bool headers, bool verifyBody, bool verifyHeaders);
    };
    
    class MulticastSender
    {
        DENY_COPY(MulticastSender)

    public:
        __declspec(property(get=get_SentMessageCount)) std::int32_t SentMessageCount;
        __declspec(property(get=get_TestBody)) TestMessageBody const & TestBody;
        __declspec(property(get=get_TestHeaders)) MessageHeadersCollection & TestHeaders;

        MulticastSender(std::wstring const & myaddress, std::shared_ptr<std::vector<std::wstring>> const & targets)
            :   transport_(Utility::CreateTransport(myaddress)),
                sender_(std::make_shared<MulticastDatagramSender>(transport_)),
                sentMessageCount_(0),
                testBody_((std::wstring)L"This is a test message."),
                testHeaders_((std::size_t)(targets->end() - targets->begin()))
        {
            std::vector<NamedAddress> namedTargets;
            for(std::wstring const & target : *targets)
            {
                namedTargets.push_back(NamedAddress(target));
            }

            std::size_t failureCount = 0;
            target_ = sender_->Resolve(namedTargets.begin(), namedTargets.end(), failureCount);

            expect(failureCount == 0) << fatal;

            for(std::size_t i = 0; i < testHeaders_.size(); i++)
            {
                AddCommonHeaders(testHeaders_[i]);
            }

            AddTargetSpecificHeaders(testHeaders_);
        }

        void SendMessage_Headers()
        {
            std::wstring str = L"This is a test message.";
            TestMessageBody body(std::move(str));
            auto message = std::make_unique<Message>(body);

            // add a common header
            AddCommonHeaders(message->Headers);

            // add target specific headers
            MessageHeadersCollection targetHeaders(target_->size());
            AddTargetSpecificHeaders(targetHeaders);

            sender_->Send(
                target_,
                std::move(message),
                std::move(targetHeaders));
                
            sentMessageCount_++;
        }

        void SendMessage_NoHeaders()
        {
            std::wstring str = L"This is a test message.";
            TestMessageBody body(std::move(str));
            sender_->Send(
                target_, 
                std::make_unique<Message>(body));
            sentMessageCount_++;
        }

        std::int32_t get_SentMessageCount() const
        {
            return sentMessageCount_.load();
        }

        TestMessageBody const & get_TestBody() const
        {
            return testBody_;
        }

        MessageHeadersCollection & get_TestHeaders()
        {
            return testHeaders_;
        }

        void Stop()
        {
            transport_->Stop();
        }

    private:
        IDatagramTransportSPtr transport_;
        MulticastSendTargetSPtr target_;
        MulticastDatagramSenderSPtr sender_;
        TestMessageBody testBody_;
        MessageHeadersCollection testHeaders_;
        Common::atomic_long sentMessageCount_;

        void AddCommonHeaders(MessageHeaders & headers)
        {
            headers.Add(ActionHeader(L"Test Action"));
        }

        void AddTargetSpecificHeaders(MessageHeadersCollection & targetHeaders)
        {
            for(std::size_t i = 0; i < targetHeaders.size(); i ++)
            {
                targetHeaders[i].Add(TestHeader(wformatString("Key{0}",i), wformatString("Value{0}",i)));
            }
        }
    };

    class Receiver
    {
        DENY_COPY(Receiver)

    public:
        __declspec(property(get=get_Address)) std::wstring const & Address;
        __declspec(property(get=get_Index)) std::size_t Index;
        __declspec(property(get=get_ReceivedMessageCount)) std::int32_t ReceivedMessageCount;
        __declspec(property(get=get_ReceivedMessages)) std::vector<MessageUPtr> const & ReceivedMessages;

        Receiver(std::wstring const & address, std::size_t index = 0, bool storeMessages = false)
            : address_(address),
            index_(index),
            storeMessages_(storeMessages),
            transport_(Utility::CreateTransport(address)),
            receivedMessageCount_(0)
        {
            transport_->SetMessageHandler(
                [&](MessageUPtr & message,
                ISendTarget::SPtr const & sender){ this->OnMessageReceived(*message, sender); });
        };

        void OnMessageReceived(Message & message, ISendTarget::SPtr const & )
        {
            if (storeMessages_)
            {
                auto clone = message.Clone();
                receivedMessages_.push_back(std::move(clone));
            }

            receivedMessageCount_++;
        }

        std::int32_t get_ReceivedMessageCount() const
        {
            return receivedMessageCount_.load();
        }

        std::wstring const & get_Address() const
        {
            return address_;
        }

        std::size_t get_Index() const
        {
            return index_;
        };

        std::vector<MessageUPtr> const & get_ReceivedMessages() const
        {
            return (receivedMessages_);
        }

        void Stop()
        {
            transport_->Stop();
        }

    private:
        std::wstring address_;
        std::size_t index_;
        bool storeMessages_;
        IDatagramTransportSPtr transport_;
        Common::atomic_long receivedMessageCount_;
        std::vector<MessageUPtr> receivedMessages_;
    };

    //
    // Utility Implementation
    // 
    IDatagramTransportSPtr Utility::CreateTransport(std::wstring const & address)
    {
        auto transport = DatagramTransportFactory::CreateMem(address);

        auto errorCode = transport->Start();
        ASSERT_IFNOT(errorCode.IsSuccess(), "Failed to start: {0}", errorCode);

        return transport;
    }

    void Utility::CreateReceivers(
            std::size_t numReceivers,
            /* [out] */ std::shared_ptr<std::vector<std::wstring>> & addresses,
            /* [out] */ std::shared_ptr<std::vector<ReceiverSPtr>> & receivers,
            bool verifyContent)
    {
        Trace.WriteInfo(TraceType, "Creating {0} Receivers", numReceivers);

        addresses = std::make_shared<std::vector<std::wstring>>(numReceivers);
        receivers = std::make_shared<std::vector<ReceiverSPtr>>(numReceivers);

        for(std::size_t i = 0; i < numReceivers; i++)
        {
            (*addresses)[i] = Common::wformatString("MemoryTransport.Receiver#{0}", i);
            (*receivers)[i] = std::make_shared<Receiver>((*addresses)[i], i, verifyContent);
        }
    }

    MulticastSenderSPtr Utility::CreateMulticastSender(/* [in] */ std::shared_ptr<std::vector<std::wstring>> const & receiverAddresses)
    {
        Trace.WriteInfo(TraceType, "Creating a MulticastSender.");
        return std::make_shared<MulticastSender>(L"MemoryTransport/MulticastSender", receiverAddresses);
    }

    void Utility::VerifySent(int numExpected, MulticastSenderSPtr const & sender)
    {
        bool result = (sender->SentMessageCount == numExpected);
        Trace.WriteInfo(TraceType, "Verifying that {0} messages were sent: {1}", numExpected, result);
        expect(result) << fatal;
    }

    void Utility::VerifyReceived(
        MulticastSenderSPtr const & sender,
        std::shared_ptr<std::vector<ReceiverSPtr>> const & receivers,
        bool verifyBody,
        bool verifyHeaders)
    {
        std::vector<ReceiverSPtr>::iterator iter;

        for(iter = receivers->begin(); iter < receivers->end(); iter++)
        {
            Utility::VerifyReceivedMessages(sender, *iter, verifyBody, verifyHeaders);
        }
    }

    void Utility::VerifyReceivedMessages(
        MulticastSenderSPtr const & sender, 
        ReceiverSPtr const & receiver, 
        bool verifyBody,
        bool verifyHeaders)
    {
         bool result = receiver->ReceivedMessageCount == sender->SentMessageCount;

         Trace.WriteInfo(TraceType,
            "Verifying that receiver {0} received {1} messages: {2} ({3}/{1})",
            receiver->Address,
            sender->SentMessageCount,
            result,
            receiver->ReceivedMessageCount);

         expect(result) << fatal;

         if (verifyBody || verifyHeaders)
         {
             Trace.WriteInfo(TraceType, "\tVerifing the contents of the received messages.");

             for(auto iter = receiver->ReceivedMessages.begin(); iter < receiver->ReceivedMessages.end(); iter++)
             {
                 if (verifyBody)
                 {
                    VerifyReceivedBody(sender->TestBody, *iter);
                 }
                 if (verifyHeaders)
                 {
                    VerifyReceivedHeaders(sender->get_TestHeaders()[receiver->Index], *iter);
                 }
             }
         }
    }
   
    void Utility::VerifyReceivedBody(TestMessageBody const & expectedBody, MessageUPtr const & receivedMessage)
    {
        TestMessageBody receivedBody;
        receivedMessage->GetBody<TestMessageBody>(receivedBody);

        expect(expectedBody.Value() == receivedBody.Value()) << fatal;
    }

    void Utility::VerifyReceivedHeaders(MessageHeaders & expected, MessageUPtr const & receivedMessage)
    {
        // right now verify action and TestHeaders, later expand to be more generic
        expect(expected.Action == receivedMessage->Headers.Action) << fatal;

        TestHeader expectedTestHeader;
        if (expected.TryReadFirst(expectedTestHeader))
        {
            TestHeader receivedHeader;
            expect(receivedMessage->Headers.TryReadFirst(receivedHeader)) << fatal;
            expect(receivedHeader.Key() == expectedTestHeader.Key()) << fatal;
            expect(receivedHeader.Value() == expectedTestHeader.Value()) << fatal;
        }
    }

    void Tests::TestNoHeaders(std::size_t numReceivers, int numMessages, bool verifyContent)
    {
        Tests::Run(numReceivers, numMessages, false, verifyContent, false);
    }

    void Tests::TestWithHeaders(std::size_t numReceivers, int numMessages, bool verifyContent)
    {
        Tests::Run(numReceivers, numMessages, true, verifyContent, verifyContent);
    }

    void Tests::Run(std::size_t numReceivers, int numMessages, bool headers, bool verifyBody, bool verifyHeaders)
    {
        Trace.WriteInfo(TraceType, "Testing multicast one-way messages: NumReceivers {0}, NumMessages {1}", numReceivers, numMessages);

        std::shared_ptr<std::vector<std::wstring>> receiverAddresses;
        std::shared_ptr<std::vector<ReceiverSPtr>> receivers;

        // Create two receivers
        Utility::CreateReceivers(numReceivers, receiverAddresses, receivers, verifyBody || verifyHeaders);

        // Create multicast sender
        MulticastSenderSPtr sender = Utility::CreateMulticastSender(receiverAddresses);

        Trace.WriteInfo(TraceType, "Sending {0} messages to a multicast target of {1} receivers.", numMessages, numReceivers);
        // send a message
        for(int i = 0; i < numMessages; i++)
        {
            if (headers)
            {
                sender->SendMessage_Headers();
            }
            else
            {
                sender->SendMessage_NoHeaders();
            }
        }

        // verify that one message was sent by sender
        Utility::VerifySent(numMessages, sender);

        // wait for message to drain
        // TODO: do not use timeout - use request-response in the test.
        std::this_thread::sleep_for(std::chrono::seconds(1));

        // verify that one message was received by all receivers.
        Utility::VerifyReceived(sender, receivers, verifyBody, verifyHeaders);

        for (ReceiverSPtr const & receiver : *receivers)
        {
            receiver->Stop();
        }

        sender->Stop();
    }

    static void BasicScenarioTest()
    {
        Config config;
        // TestNoHeaders(size_t numReceivers, int numMessages, bool verifyContent = false);
        Tests::TestNoHeaders(2, 1, true);
        Tests::TestNoHeaders(16, 10);
        Tests::TestNoHeaders(64, 100);
        // LINUXTODO uncomment when thread pool is fixed
        //Tests::TestNoHeaders(128, 1000);

        // TestWithHeaders(size_t numReceivers, int numMessages, bool verifyContent = false);
        Tests::TestWithHeaders(2, 1, true);
        Tests::TestWithHeaders(16, 10);
        Tests::TestWithHeaders(64, 100);
        // LINUXTODO uncomment when thread pool is fixed
        //Tests::TestWithHeaders(128, 1000);
    }

    static const boost::ut::suite<"MulticastTransportTests"> tests = []
    {
        using boost::ut::operator""_test;
        "MulticastTransportTests/BasicScenarioTest"_test = BasicScenarioTest;
    };
    }
}
