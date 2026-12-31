// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/Stopwatch.h"
#include "Transport/Message.h"
#include "Transport/RequestTable.h"
#include "Transport/RequestAsyncOperation.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace TransportUnitTest
{
    using namespace Common;
    using namespace Transport;

    class TestClient : public std::enable_shared_from_this<TestClient>
    {
        DENY_COPY(TestClient)

    public:

        TestClient()
        {
        }

        std::shared_ptr<AsyncOperation> BeginSendRequest(
            MessageUPtr && message,
            std::wstring const &,
            TimeSpan const & timeout,
            AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent)
        {
            MessageId id = message->MessageId;

            auto operation = std::make_shared<RequestAsyncOperation>(
                this->table_,
                id,
                timeout,
                callback,
                parent);
            operation->Start(operation);

            auto error = this->table_.TryInsertEntry(id, operation);
            if (error.IsSuccess())
            {
                if (operation->IsCompleted)
                {
                    // If there was a racing and we added to the table after OnComplete ran,
                    // we must remove it again since it will not itself.
                    this->table_.TryRemoveEntry(id, operation);
                }
            }
            else
            {
                operation->TryComplete(operation, error);
            }

            return operation;
        }

        ErrorCode EndSendRequest(std::shared_ptr<AsyncOperation> const & operation, MessageUPtr & message)
        {
            return RequestAsyncOperation::End(operation, message);
        }

        void CompleteRequest(MessageId const & messageId)
        {
            RequestAsyncOperationSPtr operation;
            if (this->table_.TryRemoveEntry(messageId, operation))
            {
                // we removed it from the table so complete with a reply message
                expect(operation) << fatal;

                operation->SetReply(std::make_unique<Message>());
                operation->TryComplete(operation, ErrorCode());
            }
            else
            {
                expect(!operation) << fatal;
            }
        }

        void Close()
        {
            this->table_.Close();
        }

    private:
        RequestTable table_;
    };

    Common::StringLiteral const TraceType("RequestTableTests");
    namespace RequestTableTests
    {

    static void BasicTest()
    {
        TestClient siteNode;
        std::vector<MessageId> messageIds;

        for (int i = 0; i < 10; ++i)
        {
            auto request = std::make_unique<Message>();
            request->Headers.Add(MessageIdHeader());

            messageIds.push_back(request->MessageId);

            auto result = siteNode.BeginSendRequest(std::move(request), L"localhost", TimeSpan::FromSeconds(5), 
                [&siteNode](AsyncOperationSPtr contextSPtr) -> void
                {
                    MessageUPtr resultSPtr;
                    ErrorCode error = siteNode.EndSendRequest(contextSPtr, resultSPtr);

                    Trace.WriteInfo(TraceType, "Success = {0}", error.IsSuccess());
                    Trace.WriteInfo(TraceType, "result = '{0}'", (resultSPtr ? "no message" : "message"));
                },
                AsyncOperationSPtr());
        }

        for(MessageId const & id : messageIds)
        {
            siteNode.CompleteRequest(id);
        }
    }

    static void BasicTest2()
    {
        auto siteNode = std::make_shared<TestClient>();
        auto request = std::make_unique<Message>();

        // create a message
        request->Headers.Add(MessageIdHeader());

        auto result = siteNode->BeginSendRequest(std::move(request), L"localhost", TimeSpan::FromSeconds(5),
            [](AsyncOperationSPtr contextSPtr) -> void
            {
                auto callbackSiteNode = AsyncOperationRoot<std::shared_ptr<TestClient> >::Get(contextSPtr->Parent);

                MessageUPtr resultSPtr;
                ErrorCode error = callbackSiteNode->EndSendRequest(contextSPtr, resultSPtr);

                Trace.WriteInfo(TraceType, "Success = {0}", error.IsSuccess());
                Trace.WriteInfo(TraceType, "result = '{0}'", (resultSPtr ? "no message" : "message"));
            }, 
            AsyncOperationRoot<std::shared_ptr<TestClient> >::Create(siteNode)
            );

        siteNode->CompleteRequest(request->MessageId);
    }

    static void BasicAsyncTest()
    {
        TestClient siteNode;
        auto request = std::make_unique<Message>();

        // create a message
        request->Headers.Add(MessageIdHeader());
        auto id = request->MessageId;

        ManualResetEvent callbackFired(false);

        auto result = siteNode.BeginSendRequest(std::move(request), L"localhost", TimeSpan::FromSeconds(5), 
            [&siteNode, &callbackFired](AsyncOperationSPtr contextSPtr) -> void
            {
                MessageUPtr resultSPtr;
                ErrorCode error = siteNode.EndSendRequest(contextSPtr, resultSPtr);

                Trace.WriteInfo(TraceType, "Success = {0}", error.IsSuccess());
                Trace.WriteInfo(TraceType, "result = '{0}'", (resultSPtr ? "no message" : "message"));

                callbackFired.Set();
            }, AsyncOperationSPtr());

        Threadpool::Post(
            [&siteNode, id]() -> void
            {
                siteNode.CompleteRequest(id);
            });

        expect(callbackFired.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
    }

    static void TimeoutTest()
    {
        TestClient siteNode;
        auto request = std::make_unique<Message>();

        // create a message
        request->Headers.Add(MessageIdHeader());

        ManualResetEvent callbackFired(false);
        Stopwatch timer;
        timer.Start();

        auto result = siteNode.BeginSendRequest(std::move(request), L"localhost", TimeSpan::FromSeconds(2),
            [&siteNode, &callbackFired](AsyncOperationSPtr contextSPtr) -> void
            {
                MessageUPtr resultSPtr;
                ErrorCode error = siteNode.EndSendRequest(contextSPtr, resultSPtr);

                expect(error.ReadValue() == ErrorCodeValue::Timeout) << fatal;
                Trace.WriteInfo(TraceType, "result = '{0}'", (resultSPtr ? "no message" : "message"));

                callbackFired.Set();
            }, AsyncOperationSPtr());

        expect(callbackFired.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
        timer.Stop();

        Trace.WriteInfo(TraceType, "Elapesed: {0}", timer.Elapsed.TotalMilliseconds());
        expect(timer.Elapsed > TimeSpan::FromSeconds(1.5)) << fatal;
    }

    static void CloseTest()
    {
        TestClient siteNode;
        auto request = std::make_unique<Message>();

        // create a message
        request->Headers.Add(MessageIdHeader());

        ManualResetEvent callbackFired(false);

        siteNode.Close();

        auto result = siteNode.BeginSendRequest(std::move(request), L"localhost", TimeSpan::FromSeconds(2),
            [&siteNode, &callbackFired](AsyncOperationSPtr contextSPtr) -> void
            {
                MessageUPtr resultSPtr;
                ErrorCode error = siteNode.EndSendRequest(contextSPtr, resultSPtr);

                expect(error.ReadValue() == ErrorCodeValue::ObjectClosed) << fatal;
                Trace.WriteInfo(TraceType, "result = '{0}'", (resultSPtr ? "no message" : "message"));

                callbackFired.Set();
            }, AsyncOperationSPtr());

        expect(callbackFired.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
    }

    static const boost::ut::suite<"RequestTableTests"> tests = []
    {
        using boost::ut::operator""_test;
        "RequestTableTests/BasicTest"_test = BasicTest;
        "RequestTableTests/BasicTest2"_test = BasicTest2;
        "RequestTableTests/BasicAsyncTest"_test = BasicAsyncTest;
        "RequestTableTests/TimeoutTest"_test = TimeoutTest;
        "RequestTableTests/CloseTest"_test = CloseTest;
    };
    }
}
