// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include <cstdint>
#include "Common/ComImports.h"
#include "ComFabricTransportDummyHandler.h"
#include "ComFabricTransportDummyCallbackHandler.h"
#if !defined(PLATFORM_UNIX)
#include "Transport/TcpTransportUtility.h"
#endif
#include "ServiceCommunicationListenerFactory.h"
#include "Transport/Message.h"
#include "api/definitions/IServiceCommunicationMessageHandler.h"
#include "api/wrappers/FabricTransportMessageHeader.h"
#include "api/wrappers/ComFabricTransportMessage.h"
#include "api/wrappers/ComProxyFabricTransportMessageHandler.h"

import std;
import boost.ut;
import opensf.api.communication;
import opensf.common.tracing;
import opensf.communication.tcp.protocol;

using boost::ut::expect;
using boost::ut::fatal;

namespace Communication
{
    namespace TcpServiceCommunication
    {
        class ComDummyDisposer : public IFabricTransportMessageDisposer, private Common::ComUnknownBase
        {
            DENY_COPY(ComDummyDisposer);

            BEGIN_COM_INTERFACE_LIST(ComDummyDisposer)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricTransportMessageDisposer)
                COM_INTERFACE_ITEM(IID_IFabricTransportMessageDisposer,IFabricTransportMessageDisposer)
                END_COM_INTERFACE_LIST()

        public:
            ComDummyDisposer(){}

            void Dispose(
               ULONG,
                IFabricTransportMessage **
            )
            {
                //no-op
            }

        };
        using namespace Common;
        using namespace Transport;
        using namespace Api;
        const StringLiteral ComTestSource("ComFabricTransportTest.Test");

        class ComCallbackWaiter :
            public AutoResetEvent,
            public IFabricAsyncOperationCallback,
            public ComUnknownBase
        {
            COM_INTERFACE_LIST1(
                ComCallbackWaiter,
                IID_IFabricAsyncOperationCallback,
                IFabricAsyncOperationCallback);

        public:
            ComCallbackWaiter() : AutoResetEvent(false) {}

            void STDMETHODCALLTYPE Invoke(/* [in] */ IFabricAsyncOperationContext *) override
            {
                this->Set();
            }
        };

        class ComDumyFabricConnectionEventHandler : public IFabricTransportClientEventHandler,
            private Common::ComUnknownBase
        {
            DENY_COPY(ComDumyFabricConnectionEventHandler);

            BEGIN_COM_INTERFACE_LIST(ComDumyFabricConnectionEventHandler)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricTransportClientEventHandler)
                COM_INTERFACE_ITEM(IID_IFabricTransportClientEventHandler, IFabricTransportClientEventHandler)
                END_COM_INTERFACE_LIST()

        public:
            ComDumyFabricConnectionEventHandler() = default;
            virtual HRESULT STDMETHODCALLTYPE OnConnected(
                /* [in] */ LPCWSTR connectionAddress)
            {
                static_cast<void>(connectionAddress);

                connectEvent.Set();
                return S_OK;
            }

            virtual HRESULT STDMETHODCALLTYPE OnDisconnected(
                /* [in] */ LPCWSTR connectionAddress,
                /* [in] */ HRESULT error)
            {
                static_cast<void>(connectionAddress);
                static_cast<void>(error);

                disconnectEvent.Set();
                return S_OK;
            }

            bool WaitForConnectEvent(TimeSpan timeout)
            {
                return connectEvent.WaitOne(timeout);
            }

            bool WaitForDisconnectEvent(TimeSpan timeout)
            {
                return disconnectEvent.WaitOne(timeout);
            }
        private:
            ManualResetEvent connectEvent;
            ManualResetEvent disconnectEvent;

        };
        class ComDummyFabricTransportConectionHandler : public IFabricTransportConnectionHandler, private Common::ComUnknownBase
        {
            DENY_COPY(ComDummyFabricTransportConectionHandler);

            BEGIN_COM_INTERFACE_LIST(ComDummyFabricTransportConectionHandler)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricTransportConnectionHandler)
                COM_INTERFACE_ITEM(IID_IFabricTransportConnectionHandler, IFabricTransportConnectionHandler)
                END_COM_INTERFACE_LIST()

        public:
            ComDummyFabricTransportConectionHandler() {};

            virtual HRESULT STDMETHODCALLTYPE BeginProcessConnect(
                /* [in] */ IFabricTransportClientConnection *clientConnection,
                /* [in] */ DWORD timeoutMilliseconds,
                /* [in] */ IFabricAsyncOperationCallback *callback,
                /* [retval][out] */ IFabricAsyncOperationContext **context)
            {
                static_cast<void>(timeoutMilliseconds);

                ComPointer<ComCompletedAsyncOperationContext> operation = make_com<ComCompletedAsyncOperationContext>();
                HRESULT hr = operation->Initialize(ComponentRootSPtr(), callback);
                if (FAILED(hr))
                {
                    return hr;
                }
                ComAsyncOperationContextCPtr baseOperation;
                baseOperation.SetNoAddRef(operation.DetachNoRelease());
                hr = baseOperation->Start(baseOperation);
                if (FAILED(hr))
                {
                    return hr;
                }

                *context = baseOperation.DetachNoRelease();
                clientConnection->QueryInterface(IID_IFabricTransportClientConnection, clientConnection_.VoidInitializationAddress());
                return S_OK;
            }

            virtual HRESULT STDMETHODCALLTYPE EndProcessConnect(
                /* [in] */ IFabricAsyncOperationContext *context)
            {
                if (connectEvent.IsSet())
                {
                    return ComUtility::OnPublicApiReturn(E_POINTER);
                }
                connectEvent.Set();
                return ComCompletedAsyncOperationContext::End(context);
            }

            virtual HRESULT STDMETHODCALLTYPE BeginProcessDisconnect(
                /* [in] */ LPCWSTR clientId,
                /* [in] */ DWORD timeoutMilliseconds,
                /* [in] */ IFabricAsyncOperationCallback *callback,
                /* [retval][out] */ IFabricAsyncOperationContext **context)
            {
                static_cast<void>(clientId);
                static_cast<void>(timeoutMilliseconds);

                ComPointer<ComCompletedAsyncOperationContext> operation = make_com<ComCompletedAsyncOperationContext>();
                HRESULT hr = operation->Initialize(ComponentRootSPtr(), callback);
                if (FAILED(hr))
                {
                    return hr;
                }
                ComAsyncOperationContextCPtr baseOperation;
                baseOperation.SetNoAddRef(operation.DetachNoRelease());
                hr = baseOperation->Start(baseOperation);
                if (FAILED(hr))
                {
                    return hr;
                }

                *context = baseOperation.DetachNoRelease();

                return S_OK;
            }

            virtual HRESULT STDMETHODCALLTYPE EndProcessDisconnect(
                /* [in] */ IFabricAsyncOperationContext *context)
            {
                disconnectEvent.Set();
                return ComCompletedAsyncOperationContext::End(context);

            }
            ComPointer<IFabricTransportClientConnection> getClientConnection()
            {
                return clientConnection_;
            }

            bool WaitForConnectEvent(TimeSpan timeout)
            {
                return connectEvent.WaitOne(timeout);
            }

            bool WaitForDisconnectEvent(TimeSpan timeout)
            {
                return disconnectEvent.WaitOne(timeout);
            }

        private:
            ManualResetEvent connectEvent;
            ManualResetEvent disconnectEvent;
            ComPointer<IFabricTransportClientConnection> clientConnection_;
        };


        class ComFabricTransportTest
        {
        protected:
            FABRIC_TRANSPORT_SETTINGS  CreateSettings(FABRIC_SECURITY_CREDENTIALS * cred,
                int maxMessageSize);
            void CheckHRESULT(HRESULT hr, HRESULT expectedHr);
            FABRIC_X509_CREDENTIALS CreateSecurityCredential(LPCWSTR *);
            void CreateServiceCommunicationListener(FABRIC_TRANSPORT_SETTINGS const & settings,
                /* [out] */ IServiceCommunicationListenerPtr & result);
            ComPointer<IFabricTransportClient> CreateClient(std::wstring serverAddress,
                bool secure,
                IFabricTransportCallbackMessageHandler * notificationHandler,
                IFabricTransportClientEventHandler *connectionEventHandler,
                bool explicitConnect=true);

            ComPointer<IFabricStringResult> CreateAndRegisterServer(LPCWSTR path,
                LPCWSTR ipAddress,
                int port,
                bool secure,
                ComPointer<ComFabricTransportDummyHandler> dummyservice,
                IFabricTransportConnectionHandler* connectionHandler,
                ComPointer<IFabricTransportListener>  & listener
            );

            FABRIC_TRANSPORT_LISTEN_ADDRESS CreateListenerAddress(LPCWSTR path,
                LPCWSTR ipAddress,
                int port);
            ComPointer<IFabricTransportMessage> CreateSendMessage(int bodySize);
            ComPointer<IFabricTransportMessage> CreateReplyMessage(std::size_t & msgSize,ULONG headerSize=5);


        };

        namespace ComFabricTransportTestSuite
        {
        struct Cases : ComFabricTransportTest
        {
            void FragmentedHeaderAndSharedBodyLifetime();
            void ClientServiceUnSecuredCommunicationTest();
            void TestForHeaderLessThanDefaultBufferSize();
            void TestForHeaderLargerThanDefaultBufferSize();
            void ComCientConnectionEventHandlerTest();
            void ComServiceNotificationTest();
            void NonZeroPortListenAddressTest();
            void SimpleClientServiceCommunicationTest();
            void ClientCloseAsynOperationTest();
            void SendMessageBeforeExplicitConnectTest();
            void InvalidServiceAddressTest();
            void InvalidServicePathTest();
            void SettingsValidationFailedTest();
            void MessageTooLargeTest();
        };

        void Cases::FragmentedHeaderAndSharedBodyLifetime()
        {
            unsigned char first[] = {1, 2};
            unsigned char second[] = {3, 4, 5, 6};
            unsigned char third[] = {7, 8};
            std::vector<const_buffer> buffers{{first, sizeof(first)}, {second, sizeof(second)}, {third, sizeof(third)}};
            int released = 0;
            int disposed = 0;
            auto source = std::make_unique<Message>(
                buffers, [&released](std::vector<const_buffer> const &, void *) { ++released; }, nullptr);
            source->Headers.Add(FabricTransportMessageHeader{4});
            ComPointer<IFabricTransportMessage> wrapper;
            expect(ComFabricTransportMessage::Create(std::move(source), wrapper.InitializationAddress()) == S_OK) << fatal;
            auto original = wrapper.GetRawPointer();

            MessageUPtr native;
            expect((ComFabricTransportMessage::ToNativeTransportMessage(
                original, [&](ComPointer<IFabricTransportMessage> message)
                {
                    expect(message.GetRawPointer() == original);
                    ++disposed;
                }, native)) == S_OK) << fatal;
            wrapper.Release();
            auto clone = native->Clone();
            native.reset();
            expect(released == 0);
            expect(disposed == 0);

            ComPointer<IFabricTransportMessage> reply;
            expect(ComFabricTransportMessage::Create(std::move(clone), reply.InitializationAddress()) == S_OK) << fatal;
            FABRIC_TRANSPORT_MESSAGE_BUFFER const * header = nullptr;
            FABRIC_TRANSPORT_MESSAGE_BUFFER const * body = nullptr;
            ULONG count = 0;
            reply->GetHeaderAndBodyBuffer(&header, &count, &body);
            expect(header != nullptr) << fatal;
            expect(header->BufferSize == 4u) << fatal;
            unsigned char expected[] = {1, 2, 3, 4};
            expect(std::equal(header->Buffer, header->Buffer + 4, expected, expected + 4));
            expect(count == 2u) << fatal;
            expect(body[0].Buffer == second + 2);
            expect(body[0].BufferSize == 2u);
            expect(body[1].Buffer == third);
            expect(body[1].BufferSize == 2u);
            reply.Release();
            expect(disposed == 1);
            expect(released == 1);
        }

            void Cases::ClientServiceUnSecuredCommunicationTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);
            //Message to be send
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<IFabricTransportConnectionHandler> connectionHandler;
            auto serverAddress = CreateAndRegisterServer(partitionId.ToString().c_str(),
                L"127.0.0.1",
                0,
                false,
                dummyservice,
                nullptr,
                listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                false,
                nullptr,
                nullptr);
            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const * bodybuffers = NULL;
			ULONG bufferCount = 0;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const *buffer = NULL;
            reply->GetHeaderAndBodyBuffer(&buffer, &bufferCount, &bodybuffers);
            expect(buffer->BufferSize == 5) << fatal;
            
            auto totalsize = 0;
            for (ULONG i = 0; i < bufferCount; i++)
            {
                totalsize += bodybuffers[i].BufferSize;
            }
            expect(totalsize == replyMsgSize) << fatal;
            expect(SUCCEEDED(hr)) << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }
        void Cases::TestForHeaderLessThanDefaultBufferSize()
        {
            //Default Buffer size in Transport Config is 64KB
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);
            //Message to be send
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize, 2 * 1000);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<IFabricTransportConnectionHandler> connectionHandler;
            auto serverAddress = CreateAndRegisterServer(partitionId.ToString().c_str(),
                L"127.0.0.1",
                0,
                false,
                dummyservice,
                nullptr,
                listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                false,
                nullptr,
                nullptr);
            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const * bodybuffers = NULL;
			ULONG bufferCount = 0;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const *buffer = NULL;
			reply->GetHeaderAndBodyBuffer(&buffer, &bufferCount, &bodybuffers);
            expect(buffer->BufferSize == 2*1000) << fatal;
            auto totalsize = 0;
            for (ULONG i = 0; i < bufferCount; i++)
            {
                totalsize += bodybuffers[i].BufferSize;
            }
            expect(totalsize == replyMsgSize) << fatal;
            expect(SUCCEEDED(hr)) << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::TestForHeaderLargerThanDefaultBufferSize()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);
            //Message to be send
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize, 67 * 1024);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<IFabricTransportConnectionHandler> connectionHandler;
            auto serverAddress = CreateAndRegisterServer(partitionId.ToString().c_str(),
                L"127.0.0.1",
                0,
                false,
                dummyservice,
                nullptr,
                listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                false,
                nullptr,
                nullptr);
            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const * bodybuffers = NULL;
			ULONG bufferCount = 0;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const *buffer = NULL;
			reply->GetHeaderAndBodyBuffer(&buffer, &bufferCount, &bodybuffers);
            expect(buffer->BufferSize == 67 * 1024) << fatal;
          
            auto totalsize = 0;
            for (ULONG i = 0; i < bufferCount; i++)
            {
                totalsize += bodybuffers[i].BufferSize;
            }
            expect(totalsize == replyMsgSize) << fatal;
            expect(SUCCEEDED(hr)) << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }
#if !defined(PLATFORM_UNIX)
        void Cases::ComCientConnectionEventHandlerTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            //Message to be send
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Connection  handler
            ComPointer<ComDummyFabricTransportConectionHandler> connectionhandler = make_com<ComDummyFabricTransportConectionHandler>();
            //Server
            ComPointer<IFabricTransportListener> listener;
            auto serverAddress = CreateAndRegisterServer(partitionId.ToString().c_str(),
                L"Localhost",
                10012,
                true,
                dummyservice,
                connectionhandler.GetRawPointer(),
                listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();
            ComPointer<ComFabricTransportDummyCallbackHandler> callbackHandler = make_com<ComFabricTransportDummyCallbackHandler>();

            ComPointer<IFabricTransportMessage>  reply;
            //ConnectionEvent handler
            ComPointer<ComDumyFabricConnectionEventHandler> clientEventhandler = make_com<ComDumyFabricConnectionEventHandler>();

            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                true,
                callbackHandler.GetRawPointer(),
                clientEventhandler.GetRawPointer());
            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            expect(clientEventhandler->WaitForConnectEvent(TimeSpan::FromSeconds(15))) << "Client got Connected" << fatal;
            expect(SUCCEEDED(hr)) << fatal;
            auto callbackChannel = connectionhandler->getClientConnection();
            //Send Notification Message
            ComPointer<IFabricAsyncOperationContext> closecontext;
            waiter->Reset();
            //Close the Listener
            hr = listener->BeginClose(waiter.GetRawPointer(),
                closecontext.InitializationAddress());
            expect(waiter->WaitOne(10000)) << fatal;
            hr = listener->EndClose(closecontext.GetRawPointer());
            expect(SUCCEEDED(hr)) << "Listener got Closed" << fatal;
            //Send the msg from client to listener
            ComPointer<IFabricTransportMessage>  secondreply;

            ComPointer<IFabricAsyncOperationContext> sendcontext;
            waiter->Reset();
            hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                sendcontext.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(sendcontext.GetRawPointer(), secondreply.InitializationAddress());
            expect(!(SUCCEEDED(hr))) << fatal;
            expect(clientEventhandler->WaitForDisconnectEvent(TimeSpan::FromSeconds(2))) << "Client got Disonnected" << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);
        }

        void Cases::ComServiceNotificationTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            //Message to be send
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Connection  handler
            ComPointer<ComDummyFabricTransportConectionHandler> connectionhandler = make_com<ComDummyFabricTransportConectionHandler>();
            //Server
            ComPointer<IFabricTransportListener> listener;
            auto serverAddress = CreateAndRegisterServer(partitionId.ToString().c_str(),
                L"localhost",
                10013,
                true,
                dummyservice,
                connectionhandler.GetRawPointer(),
                listener);
            ManualResetEvent recievedEvent;
            ComPointer<ComFabricTransportDummyCallbackHandler>callbackHandler =
                    make_com<ComFabricTransportDummyCallbackHandler>();

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                true,
                callbackHandler.GetRawPointer(),
                nullptr);
            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            auto callbackConnection = connectionhandler->getClientConnection();
            //Send Notification Message
            ComPointer<IFabricAsyncOperationContext> notificationcontext;
            callbackConnection->Send(
                message.GetRawPointer());

            expect(callbackHandler->IsMessageRecieved(TimeSpan::FromSeconds(100))) << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }
#endif
        void Cases::NonZeroPortListenAddressTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            std::wstring pathWithDelimiter = Common::wformatString("{0}{1}{2}{3}", L"3298479847", Constants::ListenAddressPathDelimiter, "454546", Constants::ListenAddressPathDelimiter);
            std::uint16_t port;
            TestPortHelper::GetPorts(1, port);

            //Message to be send
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<IFabricTransportConnectionHandler> connectionHandler;
            auto serverAddress = CreateAndRegisterServer(pathWithDelimiter.c_str(),
                L"127.0.0.1",
                port,
                false,
                dummyservice, nullptr, listener);

            std::wstring address = serverAddress->get_String();
            std::wstring shouldbeAddress = Common::wformatString("127.0.0.1:{0}+{1}", port, pathWithDelimiter);
            expect(StringUtility::AreEqualCaseInsensitive(address, shouldbeAddress)) << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }

#if !defined(PLATFORM_UNIX)
        void Cases::SimpleClientServiceCommunicationTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            std::wstring pathWithDelimiter = Common::wformatString("{0}{1}{2}{3}", L"3298479847", Constants::ListenAddressPathDelimiter, "454546", Constants::ListenAddressPathDelimiter);

            //Message to be send
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            Endpoint endpoint;
            auto error = TcpTransportUtility::GetFirstLocalAddress(endpoint, ResolveOptions::Enum::IPv6);
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<IFabricTransportConnectionHandler> connectionHandler;
            auto serverAddress = CreateAndRegisterServer(pathWithDelimiter.c_str(),
                endpoint.GetIpString2().c_str(),
                0,
                true,
                dummyservice, nullptr, listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                true,
                nullptr,
                nullptr);
            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            auto errorCode = ErrorCode::FromHResult(hr);
            expect(SUCCEEDED(hr)) << "Client got reply" << fatal;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const * bodybuffers = NULL;
			ULONG bufferCount = 0;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const *buffer = NULL;
			reply->GetHeaderAndBodyBuffer(&buffer, &bufferCount, &bodybuffers);
            expect(buffer->BufferSize == 5) << fatal;
            auto totalsize = 0;
            for (ULONG i = 0; i < bufferCount; i++)
            {
                totalsize += bodybuffers[i].BufferSize;
            }
            expect(totalsize == replyMsgSize) << fatal;
            expect(SUCCEEDED(hr)) << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }
#endif


#if !defined(PLATFORM_UNIX)
        void Cases::ClientCloseAsynOperationTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            std::wstring pathWithDelimiter = Common::wformatString("{0}{1}{2}{3}", L"3298479847", Constants::ListenAddressPathDelimiter, "454546", Constants::ListenAddressPathDelimiter);

            //Message to be send
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            Endpoint endpoint;
            auto error = TcpTransportUtility::GetFirstLocalAddress(endpoint, ResolveOptions::Enum::IPv6);
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<IFabricTransportConnectionHandler> connectionHandler;
            auto serverAddress = CreateAndRegisterServer(pathWithDelimiter.c_str(),
                endpoint.GetIpString2().c_str(),
                0,
                true,
                dummyservice, nullptr, listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                true,
                nullptr,
                nullptr);
            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            auto errorCode = ErrorCode::FromHResult(hr);
            expect(SUCCEEDED(hr)) << "Client got reply" << fatal;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const * bodybuffers = NULL;
			ULONG bufferCount = 0;
			FABRIC_TRANSPORT_MESSAGE_BUFFER  const *buffer = NULL;
			reply->GetHeaderAndBodyBuffer(&buffer, &bufferCount, &bodybuffers);
            expect(buffer->BufferSize == 5) << fatal;
            auto totalsize = 0;
            for (ULONG i = 0; i < bufferCount; i++)
            {
                totalsize += bodybuffers[i].BufferSize;
            }
            expect(totalsize == replyMsgSize) << fatal;
            expect(SUCCEEDED(hr)) << fatal;

            //Close Client
            ComPointer<IFabricAsyncOperationContext> context1;
            waiter->Reset();
             hr = client->BeginClose(
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context1.InitializationAddress());

            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndClose(context1.GetRawPointer());
            expect(SUCCEEDED(hr)) << fatal;

            //Send Rquest Again
            ComPointer<IFabricAsyncOperationContext> context2;
            ComPointer<IFabricTransportMessage>  reply1;
            waiter->Reset();
             hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context2.InitializationAddress());

            
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context2.GetRawPointer(), reply1.InitializationAddress());
            expect(hr==FABRIC_E_CANNOT_CONNECT) << "Client got Error" << fatal;

            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }
#endif


#if !defined(PLATFORM_UNIX)
        void Cases::SendMessageBeforeExplicitConnectTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            std::wstring pathWithDelimiter = Common::wformatString("{0}{1}{2}{3}", L"3298479847", Constants::ListenAddressPathDelimiter, "454546", Constants::ListenAddressPathDelimiter);

            //Message to be send
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            Endpoint endpoint;
            auto error = TcpTransportUtility::GetFirstLocalAddress(endpoint, ResolveOptions::Enum::IPv6);
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<ComDummyFabricTransportConectionHandler> connectionHandler =
                make_com<ComDummyFabricTransportConectionHandler>();
            auto serverAddress = CreateAndRegisterServer(pathWithDelimiter.c_str(),
                endpoint.GetIpString2().c_str(),
                0,
                true,
                dummyservice, connectionHandler.GetRawPointer(), listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                true,
                nullptr,
                nullptr,
                false);
            expect(!(connectionHandler->WaitForConnectEvent(TimeSpan::FromSeconds(10)))) << fatal;

            auto message = CreateSendMessage(2);
            DWORD timeoutMilliseconds = 5000;
      
            ComPointer<IFabricAsyncOperationContext> context1;
            waiter->Reset();

            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context1.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context1.GetRawPointer(), reply.InitializationAddress());
            auto errorCode = ErrorCode::FromHResult(hr);
            expect(hr==FABRIC_E_CANNOT_CONNECT) << "Client got Cannot Connect Error" << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }
#endif
        void Cases::InvalidServiceAddressTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricTransportListener> listener;
            auto &ListenerFactory = Communication::TcpServiceCommunication::ServiceCommunicationListenerFactory::GetServiceCommunicationListenerFactory();

            Api::ComFabricTransportListenerFactory comFactory(ListenerFactory);
            FABRIC_TRANSPORT_SETTINGS settings = CreateSettings(nullptr, 32444);
            auto address = CreateListenerAddress(partitionId.ToString().c_str(), nullptr, 17);
            ComPointer<ComDummyDisposer> dummyDisposer = make_com<ComDummyDisposer>();
            HRESULT hr = comFactory.CreateFabricTransportListener(IID_IFabricTransportListener, &settings,
                &address,
                nullptr,
                nullptr,
                dummyDisposer.GetRawPointer(),
                listener.InitializationAddress());
            expect(!(hr == S_OK)) << fatal;
            auto errorCode = ErrorCode::FromHResult(hr);
            expect(errorCode.IsError(ErrorCodeValue::ArgumentNull)) << fatal;
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::InvalidServicePathTest()
        {
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricTransportListener> listener;
            auto &ListenerFactory = Communication::TcpServiceCommunication::ServiceCommunicationListenerFactory::GetServiceCommunicationListenerFactory();

            Api::ComFabricTransportListenerFactory comFactory(ListenerFactory);
            FABRIC_TRANSPORT_SETTINGS settings = CreateSettings(nullptr, 32444);
            auto address = CreateListenerAddress(L"", L"localhost", 16);
            ComPointer<ComDummyDisposer> dummyDisposer = make_com<ComDummyDisposer>();

            HRESULT hr = comFactory.CreateFabricTransportListener(IID_IFabricTransportListener, &settings,
                &address,
                nullptr,
                nullptr,
                dummyDisposer.GetRawPointer(),
                listener.InitializationAddress());
            expect(!(hr == S_OK)) << fatal;
            auto errorCode = ErrorCode::FromHResult(hr);
            expect(errorCode.IsError(ErrorCodeValue::InvalidArgument)) << fatal;
        }

        void Cases::SettingsValidationFailedTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricTransportListener> listener;
            auto &ListenerFactory = Communication::TcpServiceCommunication::ServiceCommunicationListenerFactory::GetServiceCommunicationListenerFactory();

            Api::ComFabricTransportListenerFactory comFactory(ListenerFactory);
            FABRIC_TRANSPORT_SETTINGS settings = CreateSettings(nullptr, 0);
            auto address = CreateListenerAddress(L"", L"localhost", 15);
            ComPointer<ComDummyDisposer> dummyDisposer = make_com<ComDummyDisposer>();

            HRESULT hr = comFactory.CreateFabricTransportListener(IID_IFabricTransportListener, &settings,
                &address,
                nullptr,
                nullptr,
                dummyDisposer.GetRawPointer(),
                listener.InitializationAddress());
            expect(!(hr == S_OK)) << fatal;
            auto errorCode = ErrorCode::FromHResult(hr);
            expect(errorCode.IsError(ErrorCodeValue::InvalidArgument)) << fatal;
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);
        }
#if !defined(PLATFORM_UNIX)
        void Cases::MessageTooLargeTest()
        {
            Trace.WriteInfo(ComTestSource, "Entering {0}", __FUNCTION__);

            //Message to be send
            auto partitionId = Guid::NewGuid();
            ComPointer<IFabricAsyncOperationContext> context;
            //Reply Message
            std::size_t replyMsgSize;
            ComPointer<IFabricTransportMessage>  replymessage = CreateReplyMessage(replyMsgSize);
            // Dummy Service
            ComPointer<ComFabricTransportDummyHandler> dummyservice = make_com<ComFabricTransportDummyHandler>(replymessage);
            //Server
            ComPointer<IFabricTransportListener> listener;
            ComPointer<IFabricTransportConnectionHandler> connectionHandler;
            auto ip = L"localhost";
            auto serverAddress = CreateAndRegisterServer(partitionId.ToString().c_str(),
                ip,
                10016,
                true,
                dummyservice,
                nullptr,
                listener);

            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();

            ComPointer<IFabricTransportMessage>  reply;
            std::wstring address = serverAddress->get_String();
            auto client = CreateClient(address,
                true,
                nullptr,
                nullptr);
            auto message = CreateSendMessage(35465657);
            DWORD timeoutMilliseconds = 5000;
            //Send Messages
            auto hr = client->BeginRequest(
                message.GetRawPointer(),
                /* [in] */  timeoutMilliseconds,
                /* [in] */ waiter.GetRawPointer(),
                context.InitializationAddress());
            expect(SUCCEEDED(hr)) << fatal;
            expect(waiter->WaitOne(15000)) << fatal;
            hr = client->EndRequest(context.GetRawPointer(), reply.InitializationAddress());
            auto errorCode = ErrorCode::FromHResult(hr);
            expect(errorCode.IsError(ErrorCodeValue::MessageTooLarge)) << "Message Too Large" << fatal;
            listener->Abort();
            Trace.WriteInfo(ComTestSource, "Leaving {0}", __FUNCTION__);
        }
#endif
        static const boost::ut::suite<"ComFabricTransportTestSuite"> tests = []
        {
            using boost::ut::operator""_test;
            "ComFabricTransportTestSuite/FragmentedHeaderAndSharedBodyLifetime"_test = [] { Cases().FragmentedHeaderAndSharedBodyLifetime(); };
            "ComFabricTransportTestSuite/ClientServiceUnSecuredCommunicationTest"_test = [] { Cases().ClientServiceUnSecuredCommunicationTest(); };
            "ComFabricTransportTestSuite/TestForHeaderLessThanDefaultBufferSize"_test = [] { Cases().TestForHeaderLessThanDefaultBufferSize(); };
            "ComFabricTransportTestSuite/TestForHeaderLargerThanDefaultBufferSize"_test = [] { Cases().TestForHeaderLargerThanDefaultBufferSize(); };
#if !defined(PLATFORM_UNIX)
            "ComFabricTransportTestSuite/ComCientConnectionEventHandlerTest"_test = [] { Cases().ComCientConnectionEventHandlerTest(); };
            "ComFabricTransportTestSuite/ComServiceNotificationTest"_test = [] { Cases().ComServiceNotificationTest(); };
#endif
            "ComFabricTransportTestSuite/NonZeroPortListenAddressTest"_test = [] { Cases().NonZeroPortListenAddressTest(); };
#if !defined(PLATFORM_UNIX)
            "ComFabricTransportTestSuite/SimpleClientServiceCommunicationTest"_test = [] { Cases().SimpleClientServiceCommunicationTest(); };
            "ComFabricTransportTestSuite/ClientCloseAsynOperationTest"_test = [] { Cases().ClientCloseAsynOperationTest(); };
            "ComFabricTransportTestSuite/SendMessageBeforeExplicitConnectTest"_test = [] { Cases().SendMessageBeforeExplicitConnectTest(); };
#endif
            "ComFabricTransportTestSuite/InvalidServiceAddressTest"_test = [] { Cases().InvalidServiceAddressTest(); };
            "ComFabricTransportTestSuite/InvalidServicePathTest"_test = [] { Cases().InvalidServicePathTest(); };
            "ComFabricTransportTestSuite/SettingsValidationFailedTest"_test = [] { Cases().SettingsValidationFailedTest(); };
#if !defined(PLATFORM_UNIX)
            "ComFabricTransportTestSuite/MessageTooLargeTest"_test = [] { Cases().MessageTooLargeTest(); };
#endif
        };
        }

            ComPointer<IFabricTransportMessage> ComFabricTransportTest::CreateSendMessage(int bodySize)
        {
            void * state = nullptr;
            std::byte * bodyByteBlock = new std::byte[bodySize];
            std::byte * headerByteBlock = new std::byte[10];
            const_buffer bodyBuffer(bodyByteBlock, bodySize);
            FabricTransportMessageHeader headers{ 10 };
            std::vector<Common::const_buffer> buffers;
            const_buffer headerBuffer(headerByteBlock, 10);
            buffers.push_back(headerBuffer);
            buffers.push_back(bodyBuffer);
            auto sendmessgae = std::make_unique<Message>(
                buffers, [](std::vector<Common::const_buffer> const &, void *) {}, state);
            sendmessgae->Headers.Add(headers);
            ComPointer<IFabricTransportMessage> message;
            expect(ComFabricTransportMessage::Create(std::move(sendmessgae), message.InitializationAddress()) == S_OK) << fatal;
            return message;
        }

        ComPointer<IFabricTransportMessage> ComFabricTransportTest::CreateReplyMessage(std::size_t & replyMsgSize,
            ULONG headerSize)
        {
            std::byte * replybodyByteBlock1 = new std::byte[2];
            std::byte * replybodyByteBlock2 = new std::byte[9];

            std::byte * replyheaderByteBlock = new std::byte[headerSize];
            FabricTransportMessageHeader replyheaders{ headerSize };
            const_buffer headerBuffer1(replyheaderByteBlock, headerSize);
            const_buffer bodyBuffer1(replybodyByteBlock1, 2);
            const_buffer bodyBuffer2(replybodyByteBlock2, 9);
            replyMsgSize = bodyBuffer1.size() + bodyBuffer2.size();
            std::vector<Common::const_buffer> replybuffers;
            replybuffers.push_back(headerBuffer1);
            replybuffers.push_back(bodyBuffer1);
            replybuffers.push_back(bodyBuffer2);
            auto replymsg = std::make_unique<Message>(
                replybuffers, [](std::vector<Common::const_buffer> const &, void *) {}, nullptr);
            replymsg->Headers.Add(replyheaders);

            ComPointer<IFabricTransportMessage> replymessage;
            expect(ComFabricTransportMessage::Create(std::move(replymsg), replymessage.InitializationAddress()) == S_OK) << fatal;
            return replymessage;
        }

        FABRIC_TRANSPORT_SETTINGS ComFabricTransportTest::CreateSettings(FABRIC_SECURITY_CREDENTIALS * securityCredentials,
            int maxMessageSize)
        {
            FABRIC_TRANSPORT_SETTINGS settings = {};
            settings.MaxMessageSize = maxMessageSize;
            settings.SecurityCredentials = securityCredentials;
            settings.OperationTimeoutInSeconds = 60;
            settings.KeepAliveTimeoutInSeconds = 1200;
            settings.MaxConcurrentCalls = 10;
            settings.MaxQueueSize = 100;
            return settings;
        }




        FABRIC_X509_CREDENTIALS ComFabricTransportTest::CreateSecurityCredential(LPCWSTR * names)
        {
            FABRIC_X509_CREDENTIALS x509Credentials = {};
            x509Credentials.FindType = FABRIC_X509_FIND_TYPE_FINDBYSUBJECTNAME;
            x509Credentials.FindValue = (void*)L"CN=WinFabric-Test-SAN1-Alice";
            x509Credentials.StoreName = X509Default::StoreName().c_str();
            x509Credentials.ProtectionLevel = FABRIC_PROTECTION_LEVEL_ENCRYPTANDSIGN;
            x509Credentials.StoreLocation = FABRIC_X509_STORE_LOCATION_LOCALMACHINE;
            x509Credentials.AllowedCommonNameCount = 1;
            x509Credentials.AllowedCommonNames = names;
            return x509Credentials;
        }

        void ComFabricTransportTest::CheckHRESULT(
            HRESULT hr,
            HRESULT expectedHr)
        {
            expect(hr == expectedHr) << Common::formatString("{0}", wformatString("CheckHRESULT: Expected {0}, got {1}",
                    ErrorCode::FromHResult(expectedHr).ErrorCodeValueToString(),
                    ErrorCode::FromHResult(hr).ErrorCodeValueToString().c_str()).c_str()) << fatal;
        }


        ComPointer<IFabricTransportClient>  ComFabricTransportTest::CreateClient(std::wstring serverAddress,
            bool secure,
            IFabricTransportCallbackMessageHandler * notificationHandler,
            IFabricTransportClientEventHandler *connectionEventHandler,
            bool explicitConnect)

        {
            std::wstring const remoteName0 = L"WinFabric-Test-SAN1-Alice";
            FABRIC_TRANSPORT_SETTINGS setting;
            FABRIC_X509_CREDENTIALS x509Credentials;
            FABRIC_SECURITY_CREDENTIALS securityCredential;
            LPCWSTR * remoteNames = nullptr;
            if (secure)
            {
                remoteNames = new LPCWSTR[1];
                remoteNames[0] = remoteName0.c_str();
                x509Credentials = CreateSecurityCredential(remoteNames);
                securityCredential = { FABRIC_SECURITY_CREDENTIAL_KIND_X509, &x509Credentials };
                setting = CreateSettings(&securityCredential, 32444);
            }
            else {
                setting = CreateSettings(nullptr, 32444);
            }
            ComPointer<ComDummyDisposer> dummyDisposer = make_com<ComDummyDisposer>();

            auto &comFactory = Api::ComFabricTransportClientFactory::GetComFabricTransportClientFactory(dummyDisposer.GetRawPointer());
            ComPointer<IFabricTransportClient> client;

            HRESULT hr = comFactory.CreateFabricTransportClient(IID_IFabricTransportClient, serverAddress.c_str(),
                &setting,
                notificationHandler,
                connectionEventHandler,
                client.InitializationAddress());

            if (SUCCEEDED(hr)) {
                expect(hr == S_OK) << fatal;
                CheckHRESULT(hr, S_OK);
            }
            ComPointer<IFabricTransportClient> client3;
            client->QueryInterface(IID_IFabricTransportClient,
                client3.VoidInitializationAddress());
            if (explicitConnect)
            {
                ComPointer<IFabricAsyncOperationContext> context;
                ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();
                DWORD timeoutMilliseconds = 5000;

                hr = client3->BeginOpen(
                    /* [in] */  timeoutMilliseconds,
                    /* [in] */ waiter.GetRawPointer(),
                    context.InitializationAddress());

                expect(waiter->WaitOne(15000)) << fatal;

                hr = client3->EndOpen(context.GetRawPointer());

                expect(SUCCEEDED(hr)) << fatal;
            }
            return client3;
        }

        ComPointer<IFabricStringResult> ComFabricTransportTest::CreateAndRegisterServer(LPCWSTR path,
            LPCWSTR ipAddress,
            int port,
            bool secure,
            ComPointer<ComFabricTransportDummyHandler> dummyservice,
            IFabricTransportConnectionHandler*  connectionHandler,
            ComPointer<IFabricTransportListener>  & listener
        )
        {

            auto &ListenerFactory = Communication::TcpServiceCommunication::ServiceCommunicationListenerFactory::GetServiceCommunicationListenerFactory();
            std::wstring const remoteName0 = L"WinFabric-Test-SAN1-Alice";
            ComPointer<ComCallbackWaiter> waiter = make_com<ComCallbackWaiter>();
            FABRIC_X509_CREDENTIALS x509Credentials;
            FABRIC_SECURITY_CREDENTIALS securityCredential;
            FABRIC_TRANSPORT_SETTINGS settings;
            LPCWSTR * remoteNames = nullptr;
            if (secure)
            {
                remoteNames = new LPCWSTR[1];
                remoteNames[0] = remoteName0.c_str();
                x509Credentials = CreateSecurityCredential(remoteNames);
                securityCredential = { FABRIC_SECURITY_CREDENTIAL_KIND_X509, &x509Credentials };
                settings = CreateSettings(&securityCredential, 32444);
            }
            else
            {
                settings = CreateSettings(nullptr, 32444);
            }
            auto address = CreateListenerAddress(path, ipAddress, port);
            Api::ComFabricTransportListenerFactory comFactory(ListenerFactory);

            ComPointer<ComDummyDisposer> dummyDisposer = make_com<ComDummyDisposer>();

            HRESULT hr = comFactory.CreateFabricTransportListener(IID_IFabricTransportListener, &settings,
                &address, 
                dummyservice.GetRawPointer(),
                connectionHandler,
                dummyDisposer.GetRawPointer(),
                listener.InitializationAddress());
            expect(hr == S_OK) << Common::formatString("{0}", wformatString("Create Listener Resullt {0}", hr).c_str()) << fatal;

            ComPointer<IFabricStringResult> reply;
            ComPointer<IFabricAsyncOperationContext> context;

            hr = listener->BeginOpen(waiter.GetRawPointer(),
                context.InitializationAddress());
            hr = listener->EndOpen(context.GetRawPointer(), reply.InitializationAddress());
            if (remoteNames != nullptr)
            {
                delete[] remoteNames;
            }
            expect(hr == S_OK) << fatal;
            return reply;
        }

        FABRIC_TRANSPORT_LISTEN_ADDRESS ComFabricTransportTest::CreateListenerAddress(LPCWSTR path, LPCWSTR ipAdddress, int port)
        {
            FABRIC_TRANSPORT_LISTEN_ADDRESS listenerAddress;
            listenerAddress.IPAddressOrFQDN = ipAdddress;
            listenerAddress.Port = port;
            listenerAddress.Path = path;
            return listenerAddress;
        }

    }
}

