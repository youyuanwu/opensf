// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentConfig.h"
#include "Common/FileChangeMonitor.h"
#include "Transport/Message.h"
#include "Transport/UnreliableTransportSpecification.h"
#include "Transport/UnreliableTransportConfig.h"
#include "TestCommon.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using std::shared_ptr;
using std::weak_ptr;

using namespace std;
using namespace std::placeholders;
using namespace Transport;
using namespace Common;

namespace TransportUnitTest
{

    class MessageReceiver
    {
    public:
        __declspec(property(get=get_MessageCount)) unsigned int MessageCount;

        explicit MessageReceiver(shared_ptr<IDatagramTransport> const & receiver) : receiver_(receiver), messageCount_(0)
        {
            ASSERT_IF(!this->receiver_, "invalid pointer");
        }

        Common::ErrorCode Start()
        {
            auto errorCode = this->receiver_->Start();

            if (errorCode.IsSuccess())
            {
                this->receiver_->SetMessageHandler(std::bind(&MessageReceiver::OnMessage, this, _1, _2));
            }

            return errorCode;
        }

        void OnMessage(MessageUPtr &, ISendTarget::SPtr const &)
        {
            ++messageCount_;
        }

        unsigned int get_MessageCount() const { return this->messageCount_.load(); }

    private:
        shared_ptr<IDatagramTransport> receiver_;
        Common::atomic_long messageCount_;
    };

    struct TestRoot: public ComponentRoot
    {
        IDatagramTransportSPtr sender;
    };

    class UnreliableTransportTest
    {
    protected:
        StringCollection InitializeTransportParams(
            wstring source = L"", 
            wstring destination = L"", 
            wstring action = L"", 
            wstring priority = L"", 
            wstring probability = L"", 
            wstring delay = L"", 
            wstring delaySpan = L"")
        {
            StringCollection params;
            if (source == L"")
            {
                return params;
            }
            params.push_back(source);
            if (destination == L"")
            {
                return params;
            }
            params.push_back(destination);
            if (action == L"")
            {
                return params;
            }
            params.push_back(action);
            if (priority == L"")
            {
                return params;
            }
            params.push_back(priority);
            if (probability == L"")
            {
                return params;
            }
            params.push_back(probability);
            if (delay == L"")
            {
                return params;
            }
            params.push_back(delay);
            if (source == L"")
            {
                return params;
            }
            params.push_back(delaySpan);
            return params;
        }
    };

    Common::StringLiteral const TraceType("UnreliableTransportTestSuite");
    namespace UnreliableTransportTestSuite
    {
    struct Cases : UnreliableTransportTest
    {
        void DestinationTest();
    };

#ifndef PLATFORM_UNIX //LINUXTODO
    void Cases::DestinationTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        wstring one(L"one");
        wstring two(L"two");
        wstring three(L"three");

        const int TotalMessageCount = 50;
        shared_ptr<TestRoot> root = make_shared<TestRoot>();
        root->sender = DatagramTransportFactory::CreateUnreliable(*root, DatagramTransportFactory::CreateMem(L"sender"));
        expect(root->sender->Start().IsSuccess()) << fatal;
        
        MessageReceiver receiverOne(DatagramTransportFactory::CreateMem(one));
        expect(receiverOne.Start().IsSuccess()) << fatal;
        MessageReceiver receiverTwo(DatagramTransportFactory::CreateMem(two));
        expect(receiverTwo.Start().IsSuccess()) << fatal;
        MessageReceiver receiverThree(DatagramTransportFactory::CreateMem(three));
        expect(receiverThree.Start().IsSuccess()) << fatal;

        expect(UnreliableTransportConfig::GetConfig().AddSpecification(L"Test1", L"sender one * 0.5 10")) << fatal;
        
        expect(UnreliableTransportConfig::GetConfig().AddSpecification(L"Test2", L"sender two * 1.0 20")) << fatal;

        ISendTarget::SPtr targetOne = root->sender->ResolveTarget(one);
        ISendTarget::SPtr targetTwo = root->sender->ResolveTarget(two);
        ISendTarget::SPtr targetThree = root->sender->ResolveTarget(three);

        for (int i = 0; i < TotalMessageCount; ++i)
        {
            root->sender->SendOneWay(targetOne, make_unique<Message>());
            root->sender->SendOneWay(targetTwo, make_unique<Message>());
            root->sender->SendOneWay(targetThree, make_unique<Message>());
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));

        // two shouldn't have anything yet
        expect(receiverTwo.MessageCount == 0) << fatal;

        std::this_thread::sleep_for(std::chrono::seconds(2));

        // one should have half
        expect(receiverOne.MessageCount > 5 && receiverOne.MessageCount < 45) << fatal;

        // three should have everything
        expect(receiverThree.MessageCount == TotalMessageCount) << fatal;

        std::this_thread::sleep_for(std::chrono::seconds(10));

        // one should have received everything
        expect(receiverOne.MessageCount == TotalMessageCount) << fatal;
            
        // two still has nothing
        expect(receiverTwo.MessageCount == 0) << fatal;

        std::this_thread::sleep_for(std::chrono::seconds(10));

        // now two has everything
        expect(receiverTwo.MessageCount == TotalMessageCount) << fatal;

        root->sender->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }
#endif

    static const boost::ut::suite<"UnreliableTransportTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
#ifndef PLATFORM_UNIX //LINUXTODO
        "UnreliableTransportTestSuite/DestinationTest"_test = [] { Cases().DestinationTest(); };
#endif
    };
    }
}
