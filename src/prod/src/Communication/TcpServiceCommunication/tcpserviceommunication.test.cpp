// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include <cstdint>
#include "ServiceCommunicationTransport.h"

#include "ServiceCommunicationClient.h"
#include "ServiceCommunicationClientFactory.h"
#include "ServiceCommunicationListener.h"
#include "ServiceCommunicationListenerFactory.h"
#include "ServiceCommunicationTransportSettings.h"
#include "Transport/Message.h"
#include "Transport/TransportSecurity.h"
#include "api/definitions/IClientConnection.h"
#include "api/definitions/IServiceCommunicationClient.h"
#include "api/definitions/IServiceConnectionEventHandler.h"
#include "api/definitions/IServiceConnectionHandler.h"
#include "dummyservice.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.communication.tcp.protocol;

using boost::ut::expect;
using boost::ut::fatal;

namespace Communication
{
    namespace TcpServiceCommunication
    {

        using namespace Common;
        using namespace Transport;
        using namespace Api;

        const StringLiteral TestSource("TcpServiceCommunication.Test");

        class DummyServiceConenctionHandler :public  Api::IServiceConnectionHandler, public Common::ComponentRoot
        {
        public:
            DummyServiceConenctionHandler(bool shouldConnect)
                :shouldConnect_(shouldConnect)
            {

            }
            virtual   Common::AsyncOperationSPtr BeginProcessConnect(
                Api::IClientConnectionPtr clientConnection,
                Common::TimeSpan const &,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent)
            {
                clientConnection_ = clientConnection;
                return AsyncOperation::CreateAndStart<Common::CompletedAsyncOperation>(Common::ErrorCodeValue::Success, callback, parent);

            }

            virtual Common::ErrorCode EndProcessConnect(
                Common::AsyncOperationSPtr const &)
            {
                connectEvent.Set();
                if (shouldConnect_)
                {
                    return ErrorCodeValue::Success;
                }
                else
                {
                    return ErrorCodeValue::CannotConnect;
                }

            }

            virtual Common::AsyncOperationSPtr BeginProcessDisconnect(
                std::wstring const &,
                Common::TimeSpan const &,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent)
            {
                return AsyncOperation::CreateAndStart<Common::CompletedAsyncOperation>(Common::ErrorCodeValue::Success, callback, parent);
            }

            virtual Common::ErrorCode EndProcessDisconnect(
                Common::AsyncOperationSPtr const &)
            {
                disconnectEvent.Set();
                return ErrorCodeValue::Success;

            }

            IClientConnectionPtr getClientConnection()
            {
                return clientConnection_;
            }

            bool WaitForConnectEvent(TimeSpan timeout)
            {
                return connectEvent.WaitOne(timeout);
            }

            void ResetConnectEvent()
            {
                connectEvent.Reset();
            }

            bool WaitForDisconnectEvent(TimeSpan timeout)
            {
                return disconnectEvent.WaitOne(timeout);
            }

            ~DummyServiceConenctionHandler()
            {

            }
        private:
            bool shouldConnect_;
            AutoResetEvent connectEvent;
            AutoResetEvent disconnectEvent;
            IClientConnectionPtr clientConnection_;
        };

        class DummyClientConnectionEventHandler :public  Api::IServiceConnectionEventHandler, public Common::ComponentRoot
        {
        public:
            virtual void OnConnected(std::wstring const &)
            {
                connectEvent.Set();
            }

            virtual void OnDisconnected(
                std::wstring const &,
                Common::ErrorCode const &)
            {
                disconnectEvent.Set();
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
            AutoResetEvent connectEvent;
            AutoResetEvent disconnectEvent;
        };
        class TcpServiceCommunicationTests
        {
        protected:
            TcpServiceCommunicationTests()
            {
                std::uint16_t port;
                TestPortHelper::GetPorts(1, port);
                address_ = wformatString("localhost:{0}", port);
            }

            std::wstring address_;

            SecuritySettings tlsSettings_;
            bool useSscTls_ = false;

            void CheckSecurity(IServiceCommunicationListenerPtr const & listener, IServiceCommunicationClientPtr const & client)
            {
                auto server = dynamic_cast<ServiceCommunicationListener *>(listener.get());
                auto caller = dynamic_cast<ServiceCommunicationClient *>(client.get());
                expect(server && caller) << fatal;
                auto transport = std::dynamic_pointer_cast<ServiceCommunicationTransport>(server->transport_);
                expect(transport != nullptr) << fatal;
                for (auto const & endpoint : {transport->transport_, caller->transport_})
                {
                    expect(endpoint->Security()->UsesSscTls() == useSscTls_);
                    expect(endpoint->Security()->SscHandshakeCount() == (useSscTls_ ? 1u : 0u));
                }
            }

            std::wstring CreateAndOpen(std::wstring path,
                bool secureMode,
                TimeSpan timeout,
                Api::IServiceCommunicationMessageHandlerPtr const &  service,
                Api::IServiceConnectionHandlerPtr const & connectionHandler,
                IServiceCommunicationListenerPtr  & server,
                Common::ErrorCode expectedErrorCode = ErrorCodeValue::Success);

            Common::ErrorCode CreateAndOpenListenerWithNoFactory(std::wstring path,
                Api::IServiceCommunicationTransportSPtr const & transport,
                Api::IServiceCommunicationMessageHandlerPtr &  service,
                Api::IServiceConnectionHandlerPtr & connectionHandler);

            IServiceCommunicationClientPtr CreateClient(bool secureMode,
                TimeSpan timeout,
                std::wstring const & serverAddress,
                IServiceCommunicationMessageHandlerPtr messageHandler,
                IServiceConnectionEventHandlerPtr eventhandler);

        };


        namespace TcpServiceCommunicationTestsSuite
        {
        struct Cases : TcpServiceCommunicationTests
        {
            void ProtocolHeadersRoundTrip();
            void OpenListenerWithSamePort();
            void OpenListenerWithSamePortUsingFactory();
            void SimpleTcpTest();
            void OpeningDifferentListenerWithSamePathTest();
            void OpeningSameListenerAgainTest();
            void AbortAfterClosingListenerTest();
            void AbortListenerTest();
            void TransportSecuredSettingsTest(bool useSscTls = false, bool useNames = false);
            void SimpleNotificationTest();
            void SimpleOneWayNotificationTest();
            void ClientConnectionEventHandlerTest();
            void ServiceFailsConnectionTest();
            void ServiceConnectionHandlerTest();
            void ConnectCallOnceForSameClientTest();
            void ServerDisconnectTest();
        };

        void Cases::ProtocolHeadersRoundTrip()
        {
            Message message;
            std::wstring clientId = L"legacy-target";
            expect(!Protocol::TryReadClientId(message.Headers, clientId)) << fatal;
            expect(clientId == L"legacy-target");
            expect(!Protocol::IsAsyncOperation(message.Headers));

            auto stream = KtlFabricSerializer::CreateSerializableStream();
            expect(Protocol::SerializeServiceLocation(*stream, L"service,Connect") >= 0) << fatal;
            expect(Protocol::SerializeClientId(*stream, L"worker") >= 0) << fatal;
            expect(message.Headers.Add(*stream, false) >= 0) << fatal;
            expect(Protocol::AddAsyncOperation(message.Headers, true) >= 0) << fatal;
            expect(Protocol::AddError(message.Headers, ErrorCodeValue::ServiceTooBusy) >= 0) << fatal;

            expect(message.Headers.Contains(MessageHeaderId::ServiceLocationActor)) << fatal;
            expect(message.Headers.Contains(MessageHeaderId::TcpClientIdHeader)) << fatal;
            expect(message.Headers.Contains(MessageHeaderId::IsAsyncOperationHeader)) << fatal;
            expect(message.Headers.Contains(MessageHeaderId::ServiceCommunicationError)) << fatal;
            std::wstring location;
            expect(Protocol::TryReadServiceLocation(message.Headers, location)) << fatal;
            expect(location == L"service,Connect");
            expect(Protocol::TryReadClientId(message.Headers, clientId)) << fatal;
            expect(clientId == L"worker");
            expect(Protocol::IsAsyncOperation(message.Headers));
            ErrorCode error;
            expect(Protocol::TryReadError(message.Headers, error)) << fatal;
            expect(error.IsError(ErrorCodeValue::ServiceTooBusy));
        }

        void Cases::OpenListenerWithSamePort()
        {
            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent openEvent(false);

            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(
                servicePtr.get(),
                servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto settings = std::make_unique<ServiceCommunicationTransportSettings>();
            IServiceCommunicationTransportSPtr transportSPtr;
            ErrorCode error = ServiceCommunicationTransport::Create(std::move(settings),
                address_,
                transportSPtr);
            expect(error.IsSuccess()) << fatal;
            expect(transportSPtr->Open().IsSuccess()) << fatal;
            //Open Another Transport with same port.

            IServiceCommunicationTransportSPtr transportSPtr2;
            auto settings2 = std::make_unique<ServiceCommunicationTransportSettings>();

            ErrorCode error1 = ServiceCommunicationTransport::Create(std::move(settings2),
                address_,
                transportSPtr2);
            expect(error1.IsSuccess()) << fatal;


            auto errorcode = CreateAndOpenListenerWithNoFactory(partitionId.ToString(),
                transportSPtr2,
                service,
                handler);

            expect(errorcode.IsError(ErrorCodeValue::AddressAlreadyInUse)) << fatal;

            //open another listener with same transport

            auto errorcode1 = CreateAndOpenListenerWithNoFactory(partitionId.ToString(),
                transportSPtr2,
                service,
                handler);
            expect(errorcode1.IsError(ErrorCodeValue::ObjectClosed)) << fatal;
            expect(transportSPtr->Close().IsSuccess()) << fatal;

        }

        void Cases::OpenListenerWithSamePortUsingFactory()
        {
            auto partitionId = Guid::NewGuid();
            auto servicePtr = std::make_shared<DummyService>();
            IServiceCommunicationTransportSPtr transportSPtr;
            auto settings = std::make_unique<ServiceCommunicationTransportSettings>();
            //Open Transport 
            ErrorCode error = ServiceCommunicationTransport::Create(std::move(settings),
                address_,
                transportSPtr);
            expect(error.IsSuccess()) << fatal;
            expect(transportSPtr->Open().IsSuccess()) << fatal;
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            ErrorCode alreadyExist = ErrorCodeValue::AddressAlreadyInUse;
            auto settings2 = std::make_unique<ServiceCommunicationTransportSettings>();
            Api::IServiceConnectionHandlerPtr handler;
            Api::IServiceCommunicationListenerPtr server;
            //try to Create Listener on same port as last transport and got error as AddressAlreadyInUse
            auto endpointAddress = CreateAndOpen(
                partitionId.ToString(),
                false,
                TimeSpan::FromSeconds(0),
                service,
                handler,
                server,
                alreadyExist);

            //transport close
            transportSPtr->Close();
            Api::IServiceCommunicationListenerPtr server2;
            auto settings3 = std::make_unique<ServiceCommunicationTransportSettings>();
            ErrorCode success = ErrorCodeValue::Success;
            //try to create listener on same port after transport is closed. This should succeed
            auto endpointAddress2 = CreateAndOpen(
                partitionId.ToString(),
                false,
                TimeSpan::FromSeconds(0),
                service,
                handler,
                server2,
                success);
        }


        void Cases::SimpleTcpTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();

            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent closeEvent(false);

            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto const path = L"service+" + partitionId.ToString();
            auto endpointAddress = CreateAndOpen(path, false, TimeSpan::FromSeconds(0), service, handler, server);
            expect(endpointAddress == address_ + L"+" + path) << fatal;

            //Checking endpointAddress is Compatible with Uri
            Uri uri;
            bool uriParsingSucceded = Uri::TryParse(endpointAddress, uri);
            expect(uriParsingSucceded) << fatal;

            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress, IServiceCommunicationMessageHandlerPtr(), IServiceConnectionEventHandlerPtr());

            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(5),
                [&](AsyncOperationSPtr const &)
            {
                isMessageHandled.Set();
            },
                client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            MessageUPtr reply = std::make_unique<Message>();
            ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
            expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;

            auto closeoperation = server->BeginClose(
                [&](AsyncOperationSPtr const & closeoperation)
            {
                ErrorCode endRequestErrorCode = server->EndClose(closeoperation);
                expect(endRequestErrorCode.IsSuccess()) << "Closing The Connection" << fatal;
                closeEvent.Set();
            }, Common::AsyncOperationSPtr());
            expect(closeEvent.WaitOne(TimeSpan::FromSeconds(3))) << fatal;
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::OpeningDifferentListenerWithSamePathTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();

            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent openEvent(false);

            IServiceCommunicationListenerPtr server1;
            IServiceCommunicationListenerPtr server2;

            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler1;
            auto endpointAddress1 = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, handler1, server1);
            Api::IServiceConnectionHandlerPtr handler2;
            ErrorCode alreadyexist = ErrorCodeValue::AlreadyExists;

            auto endpointAddress2 = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, handler2, server2, alreadyexist);

            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress1, IServiceCommunicationMessageHandlerPtr(), IServiceConnectionEventHandlerPtr());

            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(10),
                [&](AsyncOperationSPtr const &)
            {
                isMessageHandled.Set();
            },
                client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(15))) << fatal;
            MessageUPtr reply;
            ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
            expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
            server1->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::OpeningSameListenerAgainTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();

            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent openEvent(false);

            IServiceCommunicationListenerPtr server;

            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto endpointAddress1 = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, handler, server);

            auto operation = server->BeginOpen(
                [&](AsyncOperationSPtr const &)
            {
                openEvent.Set();
            },
                Common::AsyncOperationSPtr());

            expect(openEvent.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
            std::wstring endopintAddress2;

            auto errorcode = server->EndOpen(operation, endopintAddress2);
            expect(!(errorcode.IsSuccess())) << "Opening Listener Second Time Failed" << fatal;

            //  Send request from client to server
            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress1, IServiceCommunicationMessageHandlerPtr(), IServiceConnectionEventHandlerPtr());
            auto sendoperation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(5),
                [&](AsyncOperationSPtr const &)
            {
                isMessageHandled.Set();
            },
                client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            MessageUPtr reply;
            ErrorCode endRequestErrorCode = client->EndRequest(sendoperation, reply);
            expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::AbortAfterClosingListenerTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent closeEvent(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, handler, server);

            auto closeoperation = server->BeginClose(
                [&](AsyncOperationSPtr const & closeoperation)
            {
                ErrorCode endRequestErrorCode = server->EndClose(closeoperation);
                expect(endRequestErrorCode.IsSuccess()) << "Closing The Connection" << fatal;
                closeEvent.Set();
            }, Common::AsyncOperationSPtr());

            expect(closeEvent.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }


        void Cases::AbortListenerTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent closeEvent(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, handler, server);
            //Abort the listener
            server->AbortListener();
            //Try to create transport on same port to verify if abort cleanup happens
            auto settings = std::make_unique<ServiceCommunicationTransportSettings>();
            IServiceCommunicationTransportSPtr transportSPtr;
            ServiceCommunicationTransport::Create(std::move(settings),
                address_,
                transportSPtr);
            auto error = transportSPtr->Open();
            expect(error.IsSuccess()) << fatal;
            transportSPtr->Close();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::TransportSecuredSettingsTest(bool useSscTls, bool useNames)
        {
            useSscTls_ = useSscTls;
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);
#ifdef PLATFORM_UNIX
            InstallTestCertInScope cert;
            auto thumbprint = cert.Thumbprint()->PrimaryToString();
            SecurityConfig::X509NameMap names;
            std::wstring previous;
            if (useNames)
            {
                names.Add(cert.SubjectName().substr(3));
                Environment::GetEnvironmentVariable(L"SSL_CERT_FILE", previous, L"");
                expect(Environment::SetEnvironmentVariable(L"SSL_CERT_FILE",
                    StringUtility::Utf8ToUtf16(cert.X509ContextRef().FilePath()))) << fatal;
            }
            auto restore = OnScopeExit([&]
            {
                if (useNames) expect(Environment::SetEnvironmentVariable(L"SSL_CERT_FILE", previous));
            });
            auto error = SecuritySettings::FromConfiguration(
                L"X509", cert.StoreName(), wformatString(cert.StoreLocation()),
                wformatString(X509FindType::FindByThumbprint), thumbprint, L"",
                wformatString(ProtectionLevel::EncryptAndSign), useNames ? L"" : thumbprint,
                names, SecurityConfig::IssuerStoreKeyValueMap(),
                L"", L"", L"", L"", tlsSettings_);
            expect(error.IsSuccess()) << fatal;
            if (useNames)
            {
                auto unsupported = tlsSettings_;
                X509IdentitySet keys;
                keys.AddPublicKey(cert.CertContext());
                expect(unsupported.SetRemoteCertIssuerPublicKeys(keys).IsSuccess()) << fatal;
                expect(!TransportSecurity::SupportsSscTls(unsupported));
            }
            else if (useSscTls_)
            {
                expect(tlsSettings_.EnableAdminRole(thumbprint, {}, L"").IsSuccess()) << fatal;
            }
#endif
            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent closeEvent(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto endpointAddress = CreateAndOpen(partitionId.ToString(), true, TimeSpan::FromSeconds(0), service, handler, server);
            if (useSscTls_)
            {
                auto checkConflict = [&](SecuritySettings const & security, bool useSsc)
                {
                    auto settings = std::make_unique<ServiceCommunicationTransportSettings>(
                        10, 0, 5, security, TimeSpan::Zero, TimeSpan::Zero, TimeSpan::Zero, useSsc);
                    IServiceCommunicationListenerPtr other;
                    auto & factory = ServiceCommunicationListenerFactory::GetServiceCommunicationListenerFactory();
                    auto conflict = factory.CreateServiceCommunicationListener(std::move(settings), address_,
                        Guid::NewGuid().ToString(), service, handler, other);
                    expect(conflict.IsError(ErrorCodeValue::AddressAlreadyInUse)) << fatal;
                };
                checkConflict(tlsSettings_, false);
                auto peerMode = tlsSettings_;
                peerMode.EnablePeerToPeerMode();
                checkConflict(peerMode, true);
                auto strict = tlsSettings_;
                if (useNames)
                {
                    X509IdentitySet issuers;
                    expect(issuers.AddThumbprint(strict.X509FindValue()->PrimaryToString()).IsSuccess()) << fatal;
                    expect(strict.SetRemoteCertIssuerPublicKeys(issuers).IsSuccess()) << fatal;
                }
                else
                {
                    auto pin = strict.RemoteCertThumbprints().Value().begin()->PrimaryToString();
                    expect(strict.SetRemoteCertThumbprints(pin + L"?true").IsSuccess()) << fatal;
                    auto roles = tlsSettings_;
                    expect(roles.EnableAdminRole(L"", {}, L"").IsSuccess()) << fatal;
                    checkConflict(roles, true);
                    expect(roles.EnableAdminRole(pin + L"?true", {}, L"").IsSuccess()) << fatal;
                    checkConflict(roles, true);
                }
                checkConflict(strict, true);
                auto unsupported = tlsSettings_;
                unsupported.SetX509CertChainFlagCallback([] { return 0x40000000u; });
                checkConflict(unsupported, true);
            }
            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(true, TimeSpan::FromSeconds(3), endpointAddress, IServiceCommunicationMessageHandlerPtr(), IServiceConnectionEventHandlerPtr());
            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(10),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
                isMessageHandled.Set();
            }, client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(20))) << fatal;

            CheckSecurity(server, client);
            auto closeoperation = server->BeginClose(
                [&](AsyncOperationSPtr const & closeoperation)
            {
                ErrorCode endRequestErrorCode = server->EndClose(closeoperation);
                expect(endRequestErrorCode.IsSuccess()) << "Closing The Connection" << fatal;
                closeEvent.Set();
            }, Common::AsyncOperationSPtr());

            expect(closeEvent.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);
        }

        void Cases::SimpleNotificationTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent isNotificationHandled(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            auto connectionHandler = std::make_shared<DummyServiceConenctionHandler>(true);
            auto connectionHandlerPtr = RootedObjectPointer<IServiceConnectionHandler>(connectionHandler.get(), connectionHandler->CreateComponentRoot());
            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, connectionHandlerPtr, server);
            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress, service, IServiceConnectionEventHandlerPtr());
            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(5),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
                isMessageHandled.Set();
            }, client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            auto callbackChannel = connectionHandler->getClientConnection();
            MessageUPtr   notificationmsg = std::make_unique<Message>();
            auto sendnotificationoperation = callbackChannel->BeginRequest(
                std::move(notificationmsg), TimeSpan::FromSeconds(3),
                [&](AsyncOperationSPtr const & sendnotificationoperation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = callbackChannel->EndRequest(sendnotificationoperation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Service got reply " << fatal;
                isNotificationHandled.Set();
            }, callbackChannel.get_Root()->CreateAsyncOperationRoot());

            expect(isNotificationHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::SimpleOneWayNotificationTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent isNotificationHandled(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            auto messageHandlerPtr = std::make_shared<DummyService>();
            auto messageHandler = RootedObjectPointer<IServiceCommunicationMessageHandler>(messageHandlerPtr.get(), messageHandlerPtr->CreateComponentRoot());
            auto connectionHandler = std::make_shared<DummyServiceConenctionHandler>(true);
            auto connectionHandlerPtr = RootedObjectPointer<IServiceConnectionHandler>(connectionHandler.get(), connectionHandler->CreateComponentRoot());
            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, connectionHandlerPtr, server);
            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress, messageHandler, IServiceConnectionEventHandlerPtr());
            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(5),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
                isMessageHandled.Set();
            }, client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            auto callbackChannel = connectionHandler->getClientConnection();
            MessageUPtr   notificationmsg = std::make_unique<Message>();
            auto errorCode = callbackChannel->SendOneWay(std::move(notificationmsg));
            expect(errorCode.IsSuccess()) << fatal;
            expect(messageHandlerPtr->WaitForNotificationRecieved(TimeSpan::FromSeconds(10))) << "Notification Recieved" << fatal;
            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::ClientConnectionEventHandlerTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();

            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent closeEvent(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, handler, server);
            MessageUPtr   msg = std::make_unique<Message>();
            auto connectionHandler = std::make_shared<DummyClientConnectionEventHandler>();
            auto connectionHandlerPtr = RootedObjectPointer<IServiceConnectionEventHandler>(connectionHandler.get(), connectionHandler->CreateComponentRoot());
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress, IServiceCommunicationMessageHandlerPtr(), connectionHandlerPtr);
            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(3),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
                //Connect Event Fired
                expect(connectionHandler->WaitForConnectEvent(TimeSpan::FromSeconds(3))) << fatal;
                isMessageHandled.Set();
            }, client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            auto closeoperation = server->BeginClose(
                [&](AsyncOperationSPtr const & closeoperation)
            {
                ErrorCode endRequestErrorCode = server->EndClose(closeoperation);
                expect(endRequestErrorCode.IsSuccess()) << "Closing The Connection" << fatal;
                closeEvent.Set();
            }, Common::AsyncOperationSPtr());


            expect(closeEvent.WaitOne(TimeSpan::FromSeconds(3))) << fatal;
            //Sending Message After CLosing Listener
            isMessageHandled.Reset();
            msg = std::make_unique<Message>();
            auto sendoperation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(3),
                [&](AsyncOperationSPtr const & sendoperation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(sendoperation, reply);
                //Disconnect Event Fired
                expect(connectionHandler->WaitForDisconnectEvent(TimeSpan::FromSeconds(2))) << "Disconnect Event Fired" << fatal;
                isMessageHandled.Set();

            }, client.get_Root()->CreateAsyncOperationRoot());

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(15))) << fatal;
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::ServiceFailsConnectionTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);
            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            AutoResetEvent isNotificationHandled(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            auto clientConnectionHandler = std::make_shared<DummyClientConnectionEventHandler>();
            auto clientConnectionHandlerPtr = RootedObjectPointer<IServiceConnectionEventHandler>(clientConnectionHandler.get(), clientConnectionHandler->CreateComponentRoot());
            //error while connecting
            auto connectionHandler = std::make_shared<DummyServiceConenctionHandler>(false);
            auto connectionHandlerPtr = RootedObjectPointer<IServiceConnectionHandler>(connectionHandler.get(), connectionHandler->CreateComponentRoot());

            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, connectionHandlerPtr, server);

            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress, service, clientConnectionHandlerPtr);

            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(10),
                [&](AsyncOperationSPtr const & operation)
            {
                expect(connectionHandler->WaitForConnectEvent(TimeSpan::FromSeconds(2))) << "Service Connect Even Fired" << fatal;
                expect(!(clientConnectionHandler->WaitForConnectEvent(TimeSpan::FromSeconds(2)))) << "Client Connect Even not Fired" << fatal;
                expect(!(connectionHandler->WaitForDisconnectEvent(TimeSpan::FromSeconds(2)))) << "Disconnect Event Not Fired as Service was not connected" << fatal;
                expect(!(clientConnectionHandler->WaitForDisconnectEvent(TimeSpan::FromSeconds(2)))) << "Disconnect Event not Fired as Client was connected" << fatal;
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                Trace.WriteInfo(TestSource, "endRequestErrorCode: {0}", endRequestErrorCode);
                expect(endRequestErrorCode.IsError(ErrorCodeValue::ServiceCommunicationCannotConnect)) << fatal;
                isMessageHandled.Set();
            },
                client.get_Root()->CreateAsyncOperationRoot());


            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(20))) << fatal;

            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::ServiceConnectionHandlerTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            AutoResetEvent isNotificationHandled(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());

            auto connectionHandler = std::make_shared<DummyServiceConenctionHandler>(true);
            auto connectionHandlerPtr = RootedObjectPointer<IServiceConnectionHandler>(connectionHandler.get(), connectionHandler->CreateComponentRoot());

            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, connectionHandlerPtr, server);

            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress, service, IServiceConnectionEventHandlerPtr());

            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(5),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
                isMessageHandled.Set();
            }, client.get_Root()->CreateAsyncOperationRoot());

            expect(connectionHandler->WaitForConnectEvent(TimeSpan::FromSeconds(10))) << fatal;

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(15))) << fatal;

            //Closing the client 
            client->AbortClient();
            //Service Sending Notification to close client
            auto callbackChannel = connectionHandler->getClientConnection();
            MessageUPtr   notificationmsg = std::make_unique<Message>();
            auto sendnotificationoperation = callbackChannel->BeginRequest(
                std::move(notificationmsg), TimeSpan::FromSeconds(3),
                [&](AsyncOperationSPtr const & sendnotificationoperation)
            {
                expect(connectionHandler->WaitForDisconnectEvent(TimeSpan::FromSeconds(3))) << fatal;
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = callbackChannel->EndRequest(sendnotificationoperation, reply);
                expect(!(endRequestErrorCode.IsSuccess())) << fatal;
                isNotificationHandled.Set();
            }, server.get_Root()->CreateAsyncOperationRoot());

            expect(isNotificationHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        void Cases::ConnectCallOnceForSameClientTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            AutoResetEvent isNotificationHandled(false);
            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());

            auto connectionHandler = std::make_shared<DummyServiceConenctionHandler>(true);
            auto connectionHandlerPtr = RootedObjectPointer<IServiceConnectionHandler>(connectionHandler.get(), connectionHandler->CreateComponentRoot());

            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, connectionHandlerPtr, server);

            MessageUPtr   msg = std::make_unique<Message>();
            auto client = CreateClient(false, TimeSpan::FromSeconds(0), endpointAddress, service, IServiceConnectionEventHandlerPtr());

            //  Send request from client to listener
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(5),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
                isMessageHandled.Set();
            }, Common::AsyncOperationSPtr());

            expect(connectionHandler->WaitForConnectEvent(TimeSpan::FromSeconds(10))) << fatal;

            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(15))) << fatal;

            //Reset Events
            isMessageHandled.Reset();
            connectionHandler->ResetConnectEvent();
            msg = std::make_unique<Message>();
            //  Sending Second request from same client to same listener

            operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(5),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsSuccess()) << "Client got reply " << fatal;
                isMessageHandled.Set();
            }, client.get_Root()->CreateAsyncOperationRoot());


            expect(!(connectionHandler->WaitForConnectEvent(TimeSpan::FromSeconds(10)))) << fatal;
            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(15))) << fatal;

            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }
        void Cases::ServerDisconnectTest()
        {
            Trace.WriteInfo(TestSource, "Entering {0}", __FUNCTION__);

            auto partitionId = Guid::NewGuid();
            Common::AutoResetEvent isMessageHandled(false);
            Common::AutoResetEvent closeEvent(false);

            IServiceCommunicationListenerPtr server;
            auto servicePtr = std::make_shared<DummyService>();
            auto service = RootedObjectPointer<IServiceCommunicationMessageHandler>(servicePtr.get(), servicePtr->CreateComponentRoot());
            Api::IServiceConnectionHandlerPtr handler;
            auto endpointAddress = CreateAndOpen(partitionId.ToString(), false, TimeSpan::FromSeconds(0), service, handler, server);

            MessageUPtr   msg = std::make_unique<Message>();

            auto client = CreateClient(false, TimeSpan::FromSeconds(3), endpointAddress, IServiceCommunicationMessageHandlerPtr(), IServiceConnectionEventHandlerPtr());
            //Close the Listener
            auto closeoperation = server->BeginClose(
                [&](AsyncOperationSPtr const & closeoperation)
            {

                ErrorCode endRequestErrorCode = server->EndClose(closeoperation);
                expect(endRequestErrorCode.IsSuccess()) << "Closing The Connection" << fatal;

                closeEvent.Set();

            }, Common::AsyncOperationSPtr());

            expect(closeEvent.WaitOne(TimeSpan::FromSeconds(5))) << fatal;

            //  Send request from client to server
            auto operation = client->BeginRequest(
                std::move(msg), TimeSpan::FromSeconds(3),
                [&](AsyncOperationSPtr const & operation)
            {
                MessageUPtr reply = std::make_unique<Message>();
                ErrorCode endRequestErrorCode = client->EndRequest(operation, reply);
                expect(endRequestErrorCode.IsError(ErrorCodeValue::ServiceCommunicationCannotConnect)) << "Cannot Connect  :" << fatal;
                isMessageHandled.Set();
            },
                client.get_Root()->CreateAsyncOperationRoot());


            expect(isMessageHandled.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            client->AbortClient();
            server->AbortListener();
            Trace.WriteInfo(TestSource, "Leaving {0}", __FUNCTION__);

        }

        static const boost::ut::suite<"TcpServiceCommunicationTestsSuite"> tests = []
        {
            using boost::ut::operator""_test;
            "TcpServiceCommunicationTestsSuite/ProtocolHeadersRoundTrip"_test = [] { Cases().ProtocolHeadersRoundTrip(); };
            "TcpServiceCommunicationTestsSuite/OpenListenerWithSamePort"_test = [] { Cases().OpenListenerWithSamePort(); };
            "TcpServiceCommunicationTestsSuite/OpenListenerWithSamePortUsingFactory"_test = [] { Cases().OpenListenerWithSamePortUsingFactory(); };
            "TcpServiceCommunicationTestsSuite/SimpleTcpTest"_test = [] { Cases().SimpleTcpTest(); };
            "TcpServiceCommunicationTestsSuite/OpeningDifferentListenerWithSamePathTest"_test = [] { Cases().OpeningDifferentListenerWithSamePathTest(); };
            "TcpServiceCommunicationTestsSuite/OpeningSameListenerAgainTest"_test = [] { Cases().OpeningSameListenerAgainTest(); };
            "TcpServiceCommunicationTestsSuite/AbortAfterClosingListenerTest"_test = [] { Cases().AbortAfterClosingListenerTest(); };
            "TcpServiceCommunicationTestsSuite/AbortListenerTest"_test = [] { Cases().AbortListenerTest(); };
            "TcpServiceCommunicationTestsSuite/TransportSecuredSettingsTest"_test = [] { Cases().TransportSecuredSettingsTest(); };
#ifdef PLATFORM_UNIX
            "TcpServiceCommunicationTestsSuite/SscTransportSecuredSettingsTest"_test = [] { Cases().TransportSecuredSettingsTest(true); };
            "TcpServiceCommunicationTestsSuite/SscNamedPeerSettingsTest"_test = [] { Cases().TransportSecuredSettingsTest(true, true); };
#endif
            "TcpServiceCommunicationTestsSuite/SimpleNotificationTest"_test = [] { Cases().SimpleNotificationTest(); };
            "TcpServiceCommunicationTestsSuite/SimpleOneWayNotificationTest"_test = [] { Cases().SimpleOneWayNotificationTest(); };
            "TcpServiceCommunicationTestsSuite/ClientConnectionEventHandlerTest"_test = [] { Cases().ClientConnectionEventHandlerTest(); };
            "TcpServiceCommunicationTestsSuite/ServiceFailsConnectionTest"_test = [] { Cases().ServiceFailsConnectionTest(); };
            "TcpServiceCommunicationTestsSuite/ServiceConnectionHandlerTest"_test = [] { Cases().ServiceConnectionHandlerTest(); };
            "TcpServiceCommunicationTestsSuite/ConnectCallOnceForSameClientTest"_test = [] { Cases().ConnectCallOnceForSameClientTest(); };
            "TcpServiceCommunicationTestsSuite/ServerDisconnectTest"_test = [] { Cases().ServerDisconnectTest(); };
        };
        }


            IServiceCommunicationClientPtr TcpServiceCommunicationTests::CreateClient(bool secureMode, TimeSpan defaultTimeout, std::wstring const &  serverAddress, IServiceCommunicationMessageHandlerPtr messageHandler, IServiceConnectionEventHandlerPtr eventhandler)
        {
            auto factory = ServiceCommunicationClientFactory::Create();
            ErrorCode error;
            AutoResetEvent openEvent;
            IServiceCommunicationClientPtr client;

            if (secureMode) {
#ifdef PLATFORM_UNIX
                auto const & securitySettings = tlsSettings_;
#else
                SecuritySettings securitySettings;
                error = SecuritySettings::CreateNegotiateClient(
                    TransportSecurity().LocalWindowsIdentity(),
                    securitySettings);
                expect(error.IsSuccess()) << fatal;
#endif

                auto settings = std::make_unique<ServiceCommunicationTransportSettings>(
                    433354, 0, 5, securitySettings, defaultTimeout, defaultTimeout, defaultTimeout, useSscTls_);
                error = factory->CreateServiceCommunicationClient(serverAddress,
                    settings,
                    messageHandler,
                    eventhandler,
                    client);
                expect(error.IsSuccess()) << fatal;
            }
            else
            {
                auto settings = std::make_unique<ServiceCommunicationTransportSettings>();
                error = factory->CreateServiceCommunicationClient(serverAddress,
                    settings,
                    messageHandler,
                    eventhandler,
                    client);
                expect(error.IsSuccess()) << fatal;
            }

            return client;
        }

        std::wstring TcpServiceCommunicationTests::CreateAndOpen(std::wstring path,
            bool secureMode,
            TimeSpan defaultTimeout,
            Api::IServiceCommunicationMessageHandlerPtr const & service,
            Api::IServiceConnectionHandlerPtr const & connectionHandler,
            IServiceCommunicationListenerPtr & server,
            Common::ErrorCode expectedErrorCode)
        {

            auto& factory = ServiceCommunicationListenerFactory::GetServiceCommunicationListenerFactory();

            ErrorCode error;
            AutoResetEvent openEvent;
            if (secureMode)
            {
#ifdef PLATFORM_UNIX
                auto const & securitySettings = tlsSettings_;
#else
                SecuritySettings securitySettings;
                error = SecuritySettings::CreateNegotiateServer(L"", securitySettings);
                expect(error.IsSuccess()) << fatal;
#endif

                auto settings = std::make_unique<ServiceCommunicationTransportSettings>(
                    10, 0, 5, securitySettings, defaultTimeout, defaultTimeout, defaultTimeout, useSscTls_);
                error = factory.CreateServiceCommunicationListener(std::move(settings),
                    address_,
                    path,
                    service,
                    connectionHandler,
                    server);
                expect(error.IsSuccess()) << fatal;
            }
            else
            {
                auto settings = std::make_unique<ServiceCommunicationTransportSettings>();
                error = factory.CreateServiceCommunicationListener(std::move(settings),
                    address_,
                    path,
                    service,
                    connectionHandler,
                    server);
                expect(error.IsSuccess()) << fatal;
            }

            auto operation = server->BeginOpen(
                [&](AsyncOperationSPtr const &)
                {
                    openEvent.Set();
                },
                Common::AsyncOperationSPtr());
            expect(openEvent.WaitOne(TimeSpan::FromSeconds(3))) << fatal;
            std::wstring endopintAddress;
            auto errorcode = server->EndOpen(operation, endopintAddress);
            expect(errorcode.IsError(expectedErrorCode.ReadValue())) << fatal;
            return endopintAddress;
        }


        Common::ErrorCode TcpServiceCommunicationTests::CreateAndOpenListenerWithNoFactory(std::wstring path,
            Api::IServiceCommunicationTransportSPtr const & transport,
            Api::IServiceCommunicationMessageHandlerPtr &  service,
            Api::IServiceConnectionHandlerPtr & connectionHandler)
        {
            ServiceCommunicationListenerSPtr listenerSPtr = std::make_shared<ServiceCommunicationListener>(transport);

            IServiceConnectionHandlerPtr connectionHandlerPtr;
            Common::AutoResetEvent openEvent(false);

            listenerSPtr->CreateAndSetDispatcher(service,
                connectionHandler,
                path);

            auto operation = listenerSPtr->BeginOpen([&](AsyncOperationSPtr const &)
            {
                openEvent.Set();
            },
                Common::AsyncOperationSPtr());

            expect(openEvent.WaitOne(TimeSpan::FromSeconds(3))) << fatal;
            std::wstring endopintAddress;
            return listenerSPtr->EndOpen(operation, endopintAddress);


        }
    }
}
