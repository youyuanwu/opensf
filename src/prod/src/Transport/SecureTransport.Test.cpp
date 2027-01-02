// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include "Transport/ComponentImports.h"
#include "Common/Stopwatch.h"
#include "Transport/ConnectionTypes.h"
#include "Transport/Demuxer.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/SecurityContextDeclarations.h"
#include "Transport/TransportSecurity.h"
#include "Transport/OpenSsl.h"
#include "Transport/SecurityCredentials.h"
#include "Transport/SecurityContextSsl.h"
#include "Transport/SecurityUtil.h"
#include "Transport/TcpSendTarget.h"
#include "Transport/LTBufferFactory.h"
#include "TestCommon.h"
#include "Common/CryptoTest.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.win32.errors;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

namespace Transport
{
    class SecureTransportTests
    {
    protected:
        void X509Test_SelfSigned(
            std::wstring const & senderAddress,
            std::wstring const & receiverAddress);

        void X509ManyMessage_SelfSigned(
            std::wstring const & senderAddress,
            std::wstring const & receiverAddress);

        void X509ManySmallMessage_SelfSigned(
            std::wstring const & senderAddress,
            std::wstring const & receiverAddress);

        void BasicTestWin(
            SecurityProvider::Enum provider,
            std::wstring const & senderAddress,
            std::wstring const & receiverAddress,
            ProtectionLevel::Enum protectionLevel);

        void SecurityTest(
            std::wstring const & senderAddress,
            SecuritySettings const & senderSecSettings,
            std::wstring const & receiverAddress,
            SecuritySettings const & receiverSecSettings,
            bool failureExpected = false);

        void ManyMessageTest(
            std::wstring const & senderAddress,
            SecuritySettings const & senderSecSettings,
            std::wstring const & receiverAddress,
            SecuritySettings const & receiverSecSettings);

        void SignTestWithDeletedHeaders(std::size_t outgoingHeaderChunkSize, bool deleteHeader = true);
        // Added for SQL Server: Defect 1169842: Transport security: 
        // signature only protection is broken when there are deleted message headers

        void ManySmallMessageTest(
            std::wstring const & senderAddress,
            SecuritySettings const & senderSecSettings,
            std::wstring const & receiverAddress,
            SecuritySettings const & receiverSecSettings);

        void EncryptionTestX509(std::uint32_t outgoingHeaderChunkSize);

        void ClientServerMessageSizeLimitTest_WithoutClientRole(
            bool disableIncomingMessageSizeLimitOnClient,
            bool setOutgoingMessageSizeLimitOnServer);

        void NegotiationTimeoutTest(SecurityProvider::Enum securityProvider);

        void AdminRoleTest(SecuritySettings & securitySettings, bool enable, bool enableCorrectClientId);

        static void ClaimAuthTestClientSend(
            std::wstring const & receiverAddress,
            std::wstring const & clientClaims,
            bool expectFailure = false,
            bool clientIsAdmin = false,
            std::wstring const clientCertFindValue = L"",
            Common::SecurityConfig::IssuerStoreKeyValueMap clientIssuerStore = Common::SecurityConfig::IssuerStoreKeyValueMap());

        static void ClaimAuthTestClientSend2(
            std::wstring const & receiverAddress,
            std::wstring const & svrCertThumbprint,
            std::wstring const & clientClaims,
            bool expectFailure = false,
            bool clientIsAdmin = false,
            std::wstring const clientCertFindValue = L"");

        static void X509CertIssuerMatchTest(std::wstring const & issuers, bool shouldPass);

        void FramingProtectionEnabled_Negotiate_ByConfig(ProtectionLevel::Enum protectionLevel);

        SecurityTestSetup securityTestSetup_;
    };

    struct DummyServerResponse : public Serialization::FabricSerializable
    {
        DummyServerResponse()
        {
        }

        DummyServerResponse(std::wstring const &response) : response_(response)
        {
        }

        FABRIC_FIELDS_01(response_);

        std::wstring response_;
    };

    struct ClientIsAdmin: public Serialization::FabricSerializable
    {
        ClientIsAdmin() : IsAdmin(false)
        {
        }

        ClientIsAdmin(bool isAdmin) : IsAdmin(isAdmin)
        {
        }

        FABRIC_FIELDS_01(IsAdmin);

        bool IsAdmin;
    };

    Common::StringLiteral const TraceType("SecSuite");
    namespace SecSuite
    {
    struct Cases : SecureTransportTests
    {
        void X509Test_SelfSigned_Ipv4();
        void X509Test_SelfSigned_Ipv6();
        void X509Test_SelfSigned_ChainValidation1();
        void X509Test_SelfSigned_ChainValidation2();
        void X509Test_Expired();
        void X509Test_CertRefresh_LoadByName();
        void ClaimsAuthWithServerThumbprint();
        void ClaimsAuthWithServerThumbprint2();
        void ClaimsTokenErrorTest();
        void ClaimsTokenExpirationTest();
        void X509_ImplicitPeerTrust_Enabled();
        void X509_ImplicitPeerTrust_Disabled();
        void X509_ImplicitPeerTrust_Disabled2();
        void LeaseTransportMode();
        void X509ManyMessage_SelfSignedTest();
        void ClaimsAuthTestsWithClientRoles();
        void ClaimsAuthTestsWithClientRolesAndIssuerStores();
        void X509Test_CertRefresh_IssuerStore();
        void X509TestCASignedCerts_ClientCert();
        void FramingProtectionEnabledByConfig();
        void FramingProtectionEnabled_OneSided1();
        void FramingProtectionEnabled_OneSided2();
        void FramingProtectionEnabledByConfig_ManyMessages();
        void FramingProtectionEnabledByConfig_ManySmallMessages();
        void FramingProtectionEnabled_Negotiate_ByConfig_EncryptAndSign();
        void FramingProtectionEnabled_Negotiate_ByConfig_Sign();
        void FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_1();
        void FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_2();
        void FramingProtectionEnabled_Negotiate_OneSided_Sign_1();
        void FramingProtectionEnabled_Negotiate_OneSided_Sign_2();
        void FramingProtectionEnabled_Negotiate_ManyMessages_EncryptAndSign();
        void FramingProtectionEnabled_Negotiate_ManySmallMessages_EncryptAndSign();
        void FramingProtectionEnabled_Negotiate_ManyMessages_Sign();
        void FramingProtectionEnabled_Negotiate_ManySmallMessages_Sign();
        void NonX509SenderWithX509ReceiverTest();
        void ConnectionDeniedTest();
        void SecureMessageSendCallBackTest();
        void ClientServerMessageSizeLimitTest_X509_WithoutClientRole1();
        void ClientServerMessageSizeLimitTest_X509_WithoutClientRole2();
        void ClientServerMessageSizeLimitTest_X509_WithoutClientRole3();
        void ClientServerMessageSizeLimitTest_X509_WithoutClientRole4();
        void ClientServerMessageSizeLimitTest_X509_ClientRoleEnabled();
        void ReplyBeyondClientLimit();
        void ReplyBeyondServerSideLimit();
        void EncryptionTestsX509();
        void AdminRoleTestX509_ClientRoleDisabled();
        void AdminRoleTestX509_IncorrectId();
        void NegotiationTimeoutTestSsl();
        void AdminRoleTestX509_CorrectId();
        void TcpIPv4NegotiateSspiIntegrityTest();
        void TcpIPv6NegotiateSspiIntegrityTest();
        void TcpIPv4NegotiateSspiEncryptionTest();
        void TcpIPv6NegotiateSspiEncryptionTest();
        void TcpIPv4KerberosSspiIntegrityTest();
        void TcpIPv6KerberosSspiIntegrityTest();
        void TcpIPv4KerberosSspiEncryptionTest();
        void TcpIPv6KerberosSspiEncryptionTest();
        void SignTestsWithDeletedHeaders();
        void AdminRoleTestKerberos_ClientRoleDisabled();
        void AdminRoleTestKerberos_CorrectId();
        void AdminRoleTestKerberos_IncorrectId();
        void NegotiationTimeoutTestKerb();
        void X509CertIssuerMatchTest1();
        void X509CertIssuerMatchTest2();
        void X509CertIssuerMatchTest3();
        void X509CertIssuerMatchTest_UntrustedRoot();
        void SecurityProviderMismatchTest();
        void X509_LoadByThumbprint_DoubleLoad();
        void X509_LoadByTwoCommonNames();
        void X509_LoadByTwoCommonNames2();
        void X509_LoadByTwoCommonNames3();
        void X509_LoadByTwoCommonNames4();
        void X509_LoadByTwoCommonNames5();
        void X509_LoadByTwoThumbprints();
        void X509_LoadByTwoThumbprints2();
        void X509_LoadByTwoThumbprints3();
        void X509_LoadByTwoThumbprints4();
        void X509_LoadByTwoThumbprints5();
    };

    void Cases::X509Test_SelfSigned_Ipv4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        X509Test_SelfSigned(L"127.0.0.1:0", L"127.0.0.1:0");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509Test_SelfSigned_Ipv6()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        X509Test_SelfSigned(L"[::1]:0", L"[0:0:0:0:0:0:0:1]:0");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509Test_SelfSigned_ChainValidation1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test with self-signed certs, with chain validation enabled, failure expected" << std::endl;

        std::wstring server = L"server"+Guid::NewGuid().ToString();
        InstallTestCertInScope serverCert(L"CN="+server); 
        auto serverCertThumbprint = serverCert.Thumbprint()->PrimaryToString(); 
        std::wstring client = L"client"+Guid::NewGuid().ToString();
        InstallTestCertInScope clientCert(L"CN="+client); 
        auto clientCertThumbprint = clientCert.Thumbprint()->PrimaryToString(); 

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCertThumbprint,
            L"", 
            serverCertThumbprint+L"?true",
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCertThumbprint,
            L"",
            clientCertThumbprint+L"?true",
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509Test_SelfSigned_ChainValidation2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test with self-signed certs, chain validation required, failure expected" << std::endl;

        std::wstring server = L"server"+Guid::NewGuid().ToString();
        InstallTestCertInScope serverCert(L"CN="+server); 
        std::wstring client = L"client"+Guid::NewGuid().ToString();
        InstallTestCertInScope clientCert(L"CN="+client); 

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            client,
            L"", 
            server,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            server,
            L"",
            client,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509Test_Expired()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test with expired certs, failure expected" << std::endl;

        auto saved = SecurityConfig::GetConfig().SkipX509CredentialExpirationChecking;
        SecurityConfig::GetConfig().SkipX509CredentialExpirationChecking = true;
        auto restore = Common::OnScopeExit([&] { SecurityConfig::GetConfig().SkipX509CredentialExpirationChecking = saved; });

        InstallTestCertInScope serverCert(L"CN=server.TestWithExpiredSelfSignedCert", nullptr, TimeSpan::Zero);
        auto serverCertThumbprint = serverCert.Thumbprint()->PrimaryToString(); 
        InstallTestCertInScope clientCert(L"CN=client@TestWithExpiredSelfSignedCert", nullptr, TimeSpan::Zero);
        auto clientCertThumbprint = clientCert.Thumbprint()->PrimaryToString(); 

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCertThumbprint,
            L"", 
            serverCertThumbprint,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCertThumbprint,
            L"",
            clientCertThumbprint,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509Test_CertRefresh_LoadByName()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto savedRefreshInterval = SecurityConfig::GetConfig().CertificateMonitorInterval;
        SecurityConfig::GetConfig().CertificateMonitorInterval = TimeSpan::FromSeconds(3);
        auto restore = Common::OnScopeExit([&] { SecurityConfig::GetConfig().CertificateMonitorInterval = savedRefreshInterval; });

        auto cn = wformatString("CertRefresh.{0}", Guid::NewGuid());
        auto sn = wformatString("CN={0}", cn);
        InstallTestCertInScope c1(sn);

        // Create SecuritySettings with:
        // 1. loading by name
        // 2. auth by certificate thumbprint
        // In practice, if loading is done by name, auth will most probably be done by name too. In this test, auth is done
        // by certificate thumbprint matching to avoid the complexity of also installing the certificate to trusted root.
        auto secSettings = TTestUtil::CreateX509Settings_LoadByName_AuthByThumbprint(cn, c1.Thumbprint()->PrimaryToString());

        auto sender = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");
        auto receiver = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");

        expect(sender->SetSecurity(secSettings).IsSuccess()) << fatal;
        expect(receiver->SetSecurity(secSettings).IsSuccess()) << fatal;

        expect(sender->Start().IsSuccess()) << fatal;

        auto testAction = TTestUtil::GetGuidAction();


        AutoResetEvent messageReceived;
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&messageReceived, testAction](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "receiver got a message {0} from {1}", message->TraceId(), st->Address());
                messageReceived.Set();
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        std::wstring localListenerIdentity = TransportSecurity().LocalWindowsIdentity();
        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress(), L"", localListenerIdentity);
        expect(target) << fatal;

        auto oneway = std::make_unique<Message>();
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending message ...");
        sender->SendOneWay(target, std::move(oneway));

        auto waitTime = TimeSpan::FromSeconds(30);
        Trace.WriteInfo(TraceType, "wait for receiver to get the first message");
        expect(messageReceived.WaitOne(waitTime) == true) << fatal;

        InstallTestCertInScope c2(sn, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));

        Trace.WriteInfo(TraceType, "wait for new c2 to be loaded");
        ManualResetEvent().WaitOne(SecurityConfig::GetConfig().CertificateMonitorInterval + TimeSpan::FromSeconds(3));

        Trace.WriteInfo(TraceType, "close existing connection");
        target->Reset();

        oneway = std::make_unique<Message>();
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending a second message ...");
        sender->SendOneWay(target, std::move(oneway));

        waitTime = TimeSpan::FromSeconds(0.3);
        Trace.WriteInfo(TraceType, "the second message should not arrive as c2 has a different thumbprint");
        expect(messageReceived.WaitOne(waitTime) == false) << fatal;

        Trace.WriteInfo(TraceType, "add new certificate thumbprint to white list");
        auto secSettings2 = TTestUtil::CreateX509Settings_LoadByName_AuthByThumbprint(cn, c2.Thumbprint()->PrimaryToString());
        expect(sender->SetSecurity(secSettings2).IsSuccess()) << fatal;
        expect(receiver->SetSecurity(secSettings2).IsSuccess()) << fatal;

        oneway = std::make_unique<Message>();
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending a third message ...");
        sender->SendOneWay(target, std::move(oneway));

        waitTime = TimeSpan::FromSeconds(30);
        Trace.WriteInfo(TraceType, "the third message should arrive as new SecuritySettings has c2 in allow list");
        expect(messageReceived.WaitOne(waitTime) == true) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClaimsAuthWithServerThumbprint()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope serverCert;
        auto serverCertThumbprint = *(serverCert.Thumbprint());

        auto serverSecurity = TTestUtil::CreateSvrX509Settings_ClaimsTest(serverCertThumbprint.PrimaryToString());
        auto error = serverSecurity.EnableClaimBasedAuthOnClients(L"t1=v1 && t2=v2 || t3=v3", L"t4=v4 && t5=v5");
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "server security settings = {0}", serverSecurity);

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        auto testAction = TTestUtil::GetGuidAction();
        AutoResetEvent receiverGotMessage(false);
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&receiverGotMessage](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", message->TraceId(), st->Address());
                receiverGotMessage.Set();
            });

        expect(receiver->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        receiver->SetClaimsHandler(
            [](std::wstring const & claims, SecurityContextSPtr const & context)
        {
            SecuritySettings::RoleClaims clientClaims;
            auto error = SecuritySettings::StringToRoleClaims(claims, clientClaims);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "completing client auth with '{0}'", clientClaims);
            context->CompleteClientAuth(error, clientClaims, TimeSpan::MaxValue);
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        SecuritySettings clientSecurity;
        error = SecuritySettings::CreateClaimTokenClient(L"t3 = v3", serverCertThumbprint.PrimaryToString(), L"", L"", wformatString(ProtectionLevel::EncryptAndSign), clientSecurity);
        expect(error.IsSuccess()) << fatal;

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->SetSecurity(clientSecurity).IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        auto request(std::make_unique<Message>());
        request->Headers.Add(MessageIdHeader());
        request->Headers.Add(ActionHeader(testAction));
        expect(sender->SendOneWay(target, std::move(request)).IsSuccess()) << fatal;
        expect(receiverGotMessage.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        // Set an incorrect server certificate thumbprint
        std::byte* hashBuffer = (std::byte*)(serverCertThumbprint.Hash());
        hashBuffer[0] ^= std::byte{1};
        error = clientSecurity.SetRemoteCertThumbprints(serverCertThumbprint.PrimaryToString());
        expect(error.IsSuccess()) << fatal;
        target->Reset();
        expect(sender->SetSecurity(clientSecurity).IsSuccess()) << fatal;

        request = std::make_unique<Message>();
        request->Headers.Add(MessageIdHeader());
        request->Headers.Add(ActionHeader(testAction));
        sender->SendOneWay(target, std::move(request));
        expect(!(receiverGotMessage.WaitOne(TimeSpan::FromSeconds(1)))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClaimsAuthWithServerThumbprint2() // Test with expired server certificate
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope serverCert(L"CN=ClaimAuthWithServerThumbprint2.TestWithExpiredSelfSignedCert", nullptr, TimeSpan::Zero);
        auto serverCertThumbprint = *(serverCert.Thumbprint());

        std::this_thread::sleep_for(std::chrono::milliseconds(10)); //sleep to make sure certificate expired

        auto saved = SecurityConfig::GetConfig().SkipX509CredentialExpirationChecking;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().SkipX509CredentialExpirationChecking = saved; });
        SecurityConfig::GetConfig().SkipX509CredentialExpirationChecking = true;

        auto serverSecurity = TTestUtil::CreateSvrX509Settings_ClaimsTest(serverCertThumbprint.PrimaryToString());
        auto error = serverSecurity.EnableClaimBasedAuthOnClients(L"t1=v1 && t2=v2 || t3=v3", L"t4=v4 && t5=v5");
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "server security settings = {0}", serverSecurity);

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        auto testAction = TTestUtil::GetGuidAction();
        AutoResetEvent receiverGotMessage(false);
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&receiverGotMessage](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", message->TraceId(), st->Address());
            receiverGotMessage.Set();
        });

        expect(receiver->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        receiver->SetClaimsHandler(
            [](std::wstring const & claims, SecurityContextSPtr const & context)
            {
                SecuritySettings::RoleClaims clientClaims;
                auto error = SecuritySettings::StringToRoleClaims(claims, clientClaims);
                expect(error.IsSuccess()) << fatal;

                Trace.WriteInfo(TraceType, "completing client auth with '{0}'", clientClaims);
                context->CompleteClientAuth(error, clientClaims, TimeSpan::MaxValue);
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        SecuritySettings clientSecurity;
        error = SecuritySettings::CreateClaimTokenClient(L"t3 = v3", serverCertThumbprint.PrimaryToString()+L"?true", L"", L"", wformatString(ProtectionLevel::EncryptAndSign), clientSecurity);
        expect(error.IsSuccess()) << fatal;

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->SetSecurity(clientSecurity).IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        auto request(std::make_unique<Message>());
        request->Headers.Add(MessageIdHeader());
        request->Headers.Add(ActionHeader(testAction));
        sender->SendOneWay(target, std::move(request));
        expect(!(receiverGotMessage.WaitOne(TimeSpan::FromSeconds(1)))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClaimsTokenErrorTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope serverCert;
        auto serverCertThumbprint = *(serverCert.Thumbprint());
        auto serverSecurity = TTestUtil::CreateSvrX509Settings_ClaimsTest(serverCertThumbprint.PrimaryToString());

        auto error = serverSecurity.EnableClaimBasedAuthOnClients(L"ClaimType1=ClaimValue1", L"ClaimType2=ClaimValue2");
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "server security settings = {0}", serverSecurity);

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        expect(receiver->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        receiver->SetClaimsHandler(
            [](std::wstring const & claims, SecurityContextSPtr const & context)
        {
            Trace.WriteInfo(TraceType, "fail client auth '{0}'", claims);
            context->CompleteClientAuth(ErrorCodeValue::InvalidCredentials, SecuritySettings::RoleClaims(), TimeSpan::MaxValue);
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        SecuritySettings clientSecurity;
        error = SecuritySettings::CreateClaimTokenClient(L"ClaimType1=ClaimValue1", serverCertThumbprint.PrimaryToString(), L"", L"", wformatString(ProtectionLevel::EncryptAndSign), clientSecurity);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "client security settings = {0}", clientSecurity);

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->SetSecurity(clientSecurity).IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        AutoResetEvent connectionFaultReported(false);
        sender->SetConnectionFaultHandler([&target, &connectionFaultReported](ISendTarget const & st, ErrorCode status)
        {
            Trace.WriteInfo(TraceType, "ConnectionFaultHandler: target {0} at {1}, error ={2}", TextTracePtr(&st), st.Address(), status);
            expect(target.get() == &st) << fatal;
            expect(status.IsError(ErrorCodeValue::InvalidCredentials)) << fatal;
            connectionFaultReported.Set();
        });

        auto request(std::make_unique<Message>());
        request->Headers.Add(MessageIdHeader());

        sender->SendOneWay(target, std::move(request));

        expect(connectionFaultReported.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        sender->RemoveConnectionFaultHandler();
        sender->Stop();
        receiver->RemoveClaimsHandler();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClaimsTokenExpirationTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecurityConfig & securityConfig = SecurityConfig::GetConfig();
        auto savedSessionExpiration = securityConfig.SessionExpiration;
        securityConfig.SessionExpiration = TimeSpan::FromSeconds(5);
        auto saved2 = securityConfig.SessionRefreshRetryDelay;
        securityConfig.SessionRefreshRetryDelay = TimeSpan::Zero;
        auto saved3 = securityConfig.SessionExpirationCloseDelay;
        securityConfig.SessionExpirationCloseDelay = TimeSpan::Zero;
        auto restore = Common::OnScopeExit([&]
        {
            securityConfig.SessionExpiration = savedSessionExpiration;
            securityConfig.SessionRefreshRetryDelay = saved2;
            securityConfig.SessionExpirationCloseDelay = saved3;
        });

#ifdef PLATFORM_UNIX
        InstallTestCertInScope serverCert;
        auto serverCertThumbprint = *(serverCert.Thumbprint());
        auto serverSecurity = TTestUtil::CreateSvrX509Settings_ClaimsTest(serverCertThumbprint.PrimaryToString());
#else
        auto serverSecurity = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"WinFabric-Test-SAN1-Bob");
#endif

        auto error = serverSecurity.EnableClaimBasedAuthOnClients(L"ClaimType1=ClaimValue1", L"ClaimType2=ClaimValue2");
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "server security settings = {0}", serverSecurity);

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        expect(receiver->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        receiver->SetClaimsHandler(
        [](std::wstring const & claims, SecurityContextSPtr const & context)
        {
            static bool firstCall = true;
            if (firstCall)
            {
                firstCall = false;
                Trace.WriteInfo(TraceType, "complete initial client auth '{0}' with success", claims);
                SecuritySettings::RoleClaims clientClaims;
                expect(clientClaims.AddClaim(claims)) << fatal;
                context->CompleteClientAuth(ErrorCodeValue::Success, clientClaims, TimeSpan::MaxValue);
                return;
            }

            Trace.WriteInfo(TraceType, "fail later client auth '{0}'", claims);
            context->CompleteClientAuth(ErrorCodeValue::InvalidCredentials, SecuritySettings::RoleClaims(), TimeSpan::MaxValue);
        });

        std::wstring testAction = TTestUtil::GetGuidAction();
        AutoResetEvent receiverReceivedMessage(false);
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&receiverReceivedMessage](MessageUPtr & message, ISendTarget::SPtr const & target) -> void
            {
                Trace.WriteInfo(TraceType, "recevier got message {0} from {1}", message->TraceId(), target->Address());
                receiverReceivedMessage.Set();
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        SecuritySettings clientSecurity;
#ifdef PLATFORM_UNIX
        error = SecuritySettings::CreateClaimTokenClient(L"ClaimType1=ClaimValue1", serverCertThumbprint.PrimaryToString(), L"", L"", wformatString(ProtectionLevel::EncryptAndSign), clientSecurity);
#else
        error = SecuritySettings::CreateClaimTokenClient(L"ClaimType1=ClaimValue1", L"", L"WinFabric-Test-SAN1-Alice", L"", wformatString(ProtectionLevel::EncryptAndSign), clientSecurity);
#endif

        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "client security settings = {0}", clientSecurity);

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->SetSecurity(clientSecurity).IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        AutoResetEvent sessionExpired(false);
        AutoResetEvent faultedWithInvalidCredential(false);
        sender->SetConnectionFaultHandler([&](ISendTarget const & st, ErrorCode fault)
        {
            Trace.WriteInfo(TraceType, "ConnectionFaultHandler: target {0} at {1}, error ={2}", TextTracePtr(&st), st.Address(), fault);
            expect(target.get() == &st) << fatal;
            if (fault.IsError(SESSION_EXPIRATION_FAULT))
            {
                sessionExpired.Set();
                return;
            }

            if (fault.IsError(ErrorCodeValue::InvalidCredentials))
            {
                faultedWithInvalidCredential.Set();
                return;
            }

            expect(false) << fatal;
        });

        auto request(std::make_unique<Message>());
        request->Headers.Add(ActionHeader(testAction));
        request->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending message to trigger connection fault");
        expect(sender->SendOneWay(target, std::move(request)).IsSuccess()) << fatal;
        expect(receiverReceivedMessage.WaitOne(TimeSpan::FromSeconds(20))) << fatal;

        // Wait for session expiration
        expect(sessionExpired.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        Trace.WriteInfo(TraceType, "waiting for connection cleanup to complete");
        expect(TTestUtil::WaitUntil([&] { return target->ConnectionCount() == 0; }, TimeSpan::FromSeconds(30))) << fatal;
        Trace.WriteInfo(TraceType, "connection cleanup completed");

        auto request2(std::make_unique<Message>());
        request2->Headers.Add(ActionHeader(testAction));
        request2->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending another message to trigger reconnect");
        sender->SendOneWay(target, std::move(request2));

        // Wait for connection fault caused by invalid token
        expect(faultedWithInvalidCredential.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        sender->RemoveConnectionFaultHandler();
        sender->Stop();
        receiver->RemoveClaimsHandler();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_ImplicitPeerTrust_Enabled()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().ImplicitPeerTrustEnabled;
        SecurityConfig::GetConfig().ImplicitPeerTrustEnabled = true;
        auto restore = Common::OnScopeExit([=] {SecurityConfig::GetConfig().ImplicitPeerTrustEnabled = saved; });

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509Settings(
            testCert.SubjectName(),
            SecurityConfig::X509NameMap() /* empty whitelist to test implicit peer trust: remote is trusted if its X509 cert is the same as the local one*/);

        securitySettings.EnablePeerToPeerMode();

        auto node1 = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress(), L"", L"node1");
        expect(node1->SetSecurity(securitySettings).IsSuccess()) << fatal;
        expect(node1->Start().IsSuccess()) << fatal;

        auto node2 = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress(), L"", L"node2");
        expect(node2->SetSecurity(securitySettings).IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            node2,
            testAction,
            [&node2, &node1, &messageReceived](MessageUPtr &, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "node2 got a message from {0}, node1 listen address = {1}", st->Address(), node1->ListenAddress());
                messageReceived.Set();
            });

        expect(node2->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = node1->ResolveTarget(node2->ListenAddress());
        expect(target) << fatal;

        auto message1 = std::make_unique<Message>();
        message1->Headers.Add(ActionHeader(testAction));
        message1->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending first message");
        node1->SendOneWay(target, std::move(message1));
        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        node1->Stop();
        node2->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_ImplicitPeerTrust_Disabled()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().ImplicitPeerTrustEnabled;
        SecurityConfig::GetConfig().ImplicitPeerTrustEnabled = false;
        auto restore = Common::OnScopeExit([=] {SecurityConfig::GetConfig().ImplicitPeerTrustEnabled = saved; });

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509Settings(
            testCert.SubjectName(),
            SecurityConfig::X509NameMap() /* empty whitelist to test implicit peer trust: remote is trusted if its X509 cert is the same as the local one*/);

        securitySettings.EnablePeerToPeerMode();

        auto node1 = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress(), L"", L"node1");
        expect(node1->SetSecurity(securitySettings).IsSuccess()) << fatal;
        expect(node1->Start().IsSuccess()) << fatal;

        auto node2 = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress(), L"", L"node2");
        expect(node2->SetSecurity(securitySettings).IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            node2,
            testAction,
            [&node2, &node1, &messageReceived](MessageUPtr &, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "node2 got a message from {0}, node1 listen address = {1}", st->Address(), node1->ListenAddress());
            messageReceived.Set();
        });

        expect(node2->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = node1->ResolveTarget(node2->ListenAddress());
        expect(target) << fatal;

        auto message1 = std::make_unique<Message>();
        message1->Headers.Add(ActionHeader(testAction));
        message1->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending first message");
        node1->SendOneWay(target, std::move(message1));
        expect(!(messageReceived.WaitOne(TimeSpan::FromMilliseconds(300)))) << fatal;

        node1->Stop();
        node2->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_ImplicitPeerTrust_Disabled2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509Settings(
            testCert.SubjectName(),
            SecurityConfig::X509NameMap());

        auto node1 = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress(), L"", L"node1");
        expect(node1->SetSecurity(securitySettings).IsSuccess()) << fatal;
        expect(node1->Start().IsSuccess()) << fatal;

        auto node2 = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress(), L"", L"node2");
        expect(node2->SetSecurity(securitySettings).IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            node2,
            testAction,
            [&node2, &node1, &messageReceived](MessageUPtr &, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "node2 got a message from {0}, node1 listen address = {1}", st->Address(), node1->ListenAddress());
            messageReceived.Set();
        });

        expect(node2->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = node1->ResolveTarget(node2->ListenAddress());
        expect(target) << fatal;

        auto message1 = std::make_unique<Message>();
        message1->Headers.Add(ActionHeader(testAction));
        message1->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending first message");
        node1->SendOneWay(target, std::move(message1));

        Trace.WriteInfo(TraceType, "SecuritySettings::EnablePeerToPeerMode was not called, communication is supposed to fail");
        expect(!(messageReceived.WaitOne(TimeSpan::FromMilliseconds(300)))) << fatal;

        node1->Stop();
        node2->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }



#ifdef PLATFORM_UNIX

    void Cases::LeaseTransportMode()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring server = L"server"+Guid::NewGuid().ToString();
        InstallTestCertInScope serverCert(L"CN="+server); 
        auto serverCertThumbprint = serverCert.Thumbprint()->PrimaryToString(); 
        std::wstring client = L"client"+Guid::NewGuid().ToString();
        InstallTestCertInScope clientCert(L"CN="+client); 
        auto clientCertThumbprint = clientCert.Thumbprint()->PrimaryToString(); 

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCertThumbprint,
            L"", 
            serverCertThumbprint,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCertThumbprint,
            L"",
            clientCertThumbprint,
            L"");

        auto sender = TcpDatagramTransport::Create(L"127.0.0.1:0");
        sender->DisableListenInstanceMessage();
        sender->SetBufferFactory(std::make_unique<LTBufferFactory>());
        auto receiver = TcpDatagramTransport::Create(L"127.0.0.1:0");
        receiver->DisableListenInstanceMessage();
        receiver->SetBufferFactory(std::make_unique<LTBufferFactory>());

        expect(sender->SetSecurity(senderSecSettings).ReadValue() == ErrorCodeValue::Success) << fatal;
        expect(receiver->SetSecurity(receiverSecSettings).ReadValue() == ErrorCodeValue::Success) << fatal;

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

    void Cases::ClaimsAuthTestsWithClientRoles()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope serverCert;
        auto serverCertThumbprint = serverCert.Thumbprint()->PrimaryToString();

        InstallTestCertInScope clientCert;
        InstallTestCertInScope adminClientCert;
        InstallTestCertInScope nonClientCert;

        auto serverSecurity = TTestUtil::CreateSvrX509Settings_ClaimsTest(
            serverCertThumbprint,
            clientCert.Thumbprint()->PrimaryToString());

        serverSecurity.EnableAdminRole(adminClientCert.Thumbprint()->PrimaryToString(), SecurityConfig::X509NameMap(), L"");
        auto error = serverSecurity.EnableClaimBasedAuthOnClients(L"t1=v1 && t2=v2 || t3=v3", L"t4=v4 && t5=v5");
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "server security settings = {0}", serverSecurity);

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        receiver->SetMessageHandler([receiver](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", message->TraceId(), st->Address());

            // reply with client role information so that test client can verify
            auto reply(std::make_unique<Message>(ClientIsAdmin(message->IsInRole(RoleMask::Admin))));
            reply->Headers.Add(RelatesToHeader(message->MessageId));
            expect(receiver->SendOneWay(st, std::move(reply)).IsSuccess()) << fatal;
        });

        expect(receiver->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        receiver->SetClaimsHandler(
            [] (std::wstring const & claims, SecurityContextSPtr const & context)
            {
                SecuritySettings::RoleClaims clientClaims;
                auto error = SecuritySettings::StringToRoleClaims(claims, clientClaims);
                expect(error.IsSuccess()) << fatal;

                Trace.WriteInfo(TraceType, "completing client auth with '{0}'", clientClaims);
                context->CompleteClientAuth(error, clientClaims, TimeSpan::MaxValue);
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        // test with client claims
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"t1=v1 && t2=v2");
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"t3 = v3");
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"T4=v4 && t5 = V5", false, true);
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"t1=v1", true);
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"t5=v5", true);

        // test with client certificates
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"", false, false, clientCert.Thumbprint()->PrimaryToString()); 
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"", false, true, adminClientCert.Thumbprint()->PrimaryToString()); 
        ClaimAuthTestClientSend2(receiver->ListenAddress(), serverCertThumbprint, L"", true, false, nonClientCert.Thumbprint()->PrimaryToString()); 

        receiver->RemoveClaimsHandler();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509ManyMessage_SelfSignedTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        X509ManyMessage_SelfSigned(L"127.0.0.1:0", L"127.0.0.1:0");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#else

    void Cases::ClaimsAuthTestsWithClientRoles()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings serverSecurity = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"WinFabric-Test-SAN1-Bob");

        serverSecurity.EnableAdminRole(L"", SecurityConfig::X509NameMap(), L"WinFabric-Test-SAN3-Oscar");
        auto error = serverSecurity.EnableClaimBasedAuthOnClients(L"t1=v1 && t2=v2 || t3=v3", L"t4=v4 && t5=v5");
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "server security settings = {0}", serverSecurity);

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        receiver->SetMessageHandler([receiver](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", message->TraceId(), st->Address());

            // reply with client role information so that test client can verify
            auto reply(std::make_unique<Message>(ClientIsAdmin(message->IsInRole(RoleMask::Admin))));
            reply->Headers.Add(RelatesToHeader(message->MessageId));
            expect(receiver->SendOneWay(st, std::move(reply)).IsSuccess()) << fatal;
        });

        expect(receiver->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        receiver->SetClaimsHandler(
            [] (std::wstring const & claims, SecurityContextSPtr const & context)
            {
                SecuritySettings::RoleClaims clientClaims;
                auto error = SecuritySettings::StringToRoleClaims(claims, clientClaims);
                expect(error.IsSuccess()) << fatal;

                Trace.WriteInfo(TraceType, "completing client auth with '{0}'", clientClaims);
                context->CompleteClientAuth(error, clientClaims, TimeSpan::MaxValue);
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        // test with client claims
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"t1=v1 && t2=v2");
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"t3 = v3");
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"T4=v4 && t5 = V5", false, true);
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"t1=v1", true);
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"t5=v5", true);

        // test with client certificates
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"", false, false, L"CN=WinFabric-Test-SAN1-Bob");
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"", false, true, L"CN=WinFabric-Test-SAN3-Oscar");
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"", true, false, L"CN=WinFabric-Test-SAN2-Charlie");

        receiver->RemoveClaimsHandler();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClaimsAuthTestsWithClientRolesAndIssuerStores()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring certIssuerName = L"WinFabric-Test-TA-CA";
        SecurityConfig::IssuerStoreKeyValueMap issuerMap;
        issuerMap.Add(certIssuerName, L"Root");

        SecuritySettings serverSecurity = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"WinFabric-Test-SAN1-Bob",
            issuerMap);

        serverSecurity.EnableAdminRole(L"", SecurityConfig::X509NameMap(), L"WinFabric-Test-SAN3-Oscar");
        Trace.WriteInfo(TraceType, "server security settings = {0}", serverSecurity);

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        receiver->SetMessageHandler([receiver](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", message->TraceId(), st->Address());

            // reply with client role information so that test client can verify
            auto reply(std::make_unique<Message>(ClientIsAdmin(message->IsInRole(RoleMask::Admin))));
            reply->Headers.Add(RelatesToHeader(message->MessageId));
            expect(receiver->SendOneWay(st, std::move(reply)).IsSuccess()) << fatal;
        });

        expect(receiver->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        // test with client certificates
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"", false, false, L"CN=WinFabric-Test-SAN1-Bob", issuerMap);
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"", false, true, L"CN=WinFabric-Test-SAN3-Oscar", issuerMap);
        ClaimAuthTestClientSend(receiver->ListenAddress(), L"", true, false, L"CN=WinFabric-Test-SAN2-Charlie", issuerMap);

        receiver->Stop();
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509Test_CertRefresh_IssuerStore()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto savedRefreshInterval = SecurityConfig::GetConfig().CertificateMonitorInterval;
        SecurityConfig::GetConfig().CertificateMonitorInterval = TimeSpan::FromSeconds(3);
        KFinally([&] { SecurityConfig::GetConfig().CertificateMonitorInterval = savedRefreshInterval; });

        auto cn = wformatString("CertRefresh.{0}", Guid::NewGuid());
        auto sn = wformatString("CN={0}", cn);

        InstallTestCertInScope c1(sn, nullptr, TimeSpan::FromMinutes(60 * 24 * 7 * 20), L"Root", L"", X509Default::StoreLocation());
        SecurityConfig::X509NameMap remoteNames;
        remoteNames.Add(cn, L"");
        SecurityConfig::IssuerStoreKeyValueMap issuerMap;
        issuerMap.Add(cn, L"Root");

        SecuritySettings secSettings = TTestUtil::CreateX509Settings_CertRefresh_IssuerStore(cn, remoteNames, issuerMap);

        auto sender = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");
        auto receiver = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");

        expect(sender->SetSecurity(secSettings).IsSuccess()) << fatal;
        expect(receiver->SetSecurity(secSettings).IsSuccess()) << fatal;

        expect(sender->Start().IsSuccess()) << fatal;

        auto testAction = TTestUtil::GetGuidAction();


        AutoResetEvent messageReceived;
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&messageReceived, testAction](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "receiver got a message {0} from {1}", message->TraceId(), st->Address());
            messageReceived.Set();
        });

        expect(receiver->Start().IsSuccess()) << fatal;

        std::wstring localListenerIdentity = TransportSecurity().LocalWindowsIdentity();
        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress(), L"", localListenerIdentity);
        expect(target) << fatal;

        auto oneway = std::make_unique<Message>();
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending message ...");
        sender->SendOneWay(target, std::move(oneway));

        auto waitTime = TimeSpan::FromSeconds(30);
        Trace.WriteInfo(TraceType, "wait for receiver to get the first message");
        expect(messageReceived.WaitOne(waitTime) == true) << fatal;

        InstallTestCertInScope c2(sn, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48), L"Root", L"", X509Default::StoreLocation());

        Trace.WriteInfo(TraceType, "wait for new c2 to be loaded");
        ManualResetEvent().WaitOne(SecurityConfig::GetConfig().CertificateMonitorInterval + TimeSpan::FromSeconds(3));

        Trace.WriteInfo(TraceType, "close existing connection");
        target->Reset();

        oneway = std::make_unique<Message>();
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());

        Trace.WriteInfo(TraceType, "sending a second message ...");
        sender->SendOneWay(target, std::move(oneway));

        waitTime = TimeSpan::FromSeconds(30);
        Trace.WriteInfo(TraceType, "the second message should arrive as new SecuritySettings has c2 in allow list");
        expect(messageReceived.WaitOne(waitTime) == true) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts_ClientCert()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring server = L"WinFabric-Test-SAN1-Alice";
        std::wstring client= L"WinFabric-Test-User@microsoft.com";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            client,
            L"", 
            server,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            server,
            L"",
            client,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabledByConfig()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecurityConfig & securityConfig = SecurityConfig::GetConfig();
        auto saved = securityConfig.FramingProtectionEnabled;
        securityConfig.FramingProtectionEnabled = true;
        KFinally([&]
        {
            securityConfig.FramingProtectionEnabled = saved;
        });

        X509Test_SelfSigned(L"127.0.0.1:0", L"127.0.0.1:0");

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_OneSided1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const std::wstring senderCn = L"sender.test.com";
        const std::wstring receiverCn = L"receiver.test.com";
        InstallTestCertInScope senderCert(L"CN=" + senderCn);
        InstallTestCertInScope receiverCert(L"CN=" + receiverCn);

        auto senderSecSettings = TTestUtil::CreateX509SettingsTp(
            senderCert.Thumbprint()->PrimaryToString(),
            L"",
            receiverCert.Thumbprint()->PrimaryToString(),
            L"");

        auto receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            receiverCert.Thumbprint()->PrimaryToString(),
            L"",
            senderCert.Thumbprint()->PrimaryToString(),
            L"");

        receiverSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_OneSided2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const std::wstring senderCn = L"sender.test.com";
        const std::wstring receiverCn = L"receiver.test.com";
        InstallTestCertInScope senderCert(L"CN=" + senderCn);
        InstallTestCertInScope receiverCert(L"CN=" + receiverCn);

        auto senderSecSettings = TTestUtil::CreateX509SettingsTp(
            senderCert.Thumbprint()->PrimaryToString(),
            L"",
            receiverCert.Thumbprint()->PrimaryToString(),
            L"");

        senderSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            receiverCert.Thumbprint()->PrimaryToString(),
            L"",
            senderCert.Thumbprint()->PrimaryToString(),
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabledByConfig_ManyMessages()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecurityConfig & securityConfig = SecurityConfig::GetConfig();
        auto saved = securityConfig.FramingProtectionEnabled;
        securityConfig.FramingProtectionEnabled = true;
        KFinally([&]
        {
            securityConfig.FramingProtectionEnabled = saved;
        });

        X509ManyMessage_SelfSigned(L"127.0.0.1:0", L"127.0.0.1:0");

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabledByConfig_ManySmallMessages()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecurityConfig & securityConfig = SecurityConfig::GetConfig();
        auto saved = securityConfig.FramingProtectionEnabled;
        securityConfig.FramingProtectionEnabled = true;
        KFinally([&]
        {
            securityConfig.FramingProtectionEnabled = saved;
        });

        X509ManySmallMessage_SelfSigned(L"127.0.0.1:0", L"127.0.0.1:0");

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_ByConfig_EncryptAndSign()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        FramingProtectionEnabled_Negotiate_ByConfig(ProtectionLevel::EncryptAndSign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_ByConfig_Sign()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        FramingProtectionEnabled_Negotiate_ByConfig(ProtectionLevel::Sign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);
        receiverSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);
        senderSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_OneSided_Sign_1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);
        receiverSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_OneSided_Sign_2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);
        senderSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_ManyMessages_EncryptAndSign()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);
        senderSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);

        ManyMessageTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_ManySmallMessages_EncryptAndSign()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);
        senderSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::EncryptAndSign);

        ManySmallMessageTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_ManyMessages_Sign()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);
        senderSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);

        ManyMessageTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FramingProtectionEnabled_Negotiate_ManySmallMessages_Sign()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings senderSecSettings;
        senderSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);
        senderSecSettings.SetFramingProtectionEnabledCallback([] { return true; });

        SecuritySettings receiverSecSettings;
        receiverSecSettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);

        ManySmallMessageTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    void Cases::NonX509SenderWithX509ReceiverTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->Start().IsSuccess()) << fatal;

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509SettingsTp(
            testCert.Thumbprint()->PrimaryToString(),
            L"", 
            testCert.Thumbprint()->PrimaryToString(),
            L"");

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        expect(receiver->SetSecurity(securitySettings).IsSuccess()) << fatal;

        AutoResetEvent messageReceived(false);
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&receiver, &sender, &messageReceived](MessageUPtr &, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message from {0}, sender listen address = {1}", st->Address(), sender->ListenAddress());
                messageReceived.Set();
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        for (int i = 0; i < 10; ++ i)
        {
            auto message = std::make_unique<Message>();
            message->Headers.Add(ActionHeader(testAction));
            message->Headers.Add(MessageIdHeader());

            sender->SendOneWay(target, std::move(message));
        }

        expect(!(messageReceived.WaitOne(TimeSpan::FromSeconds(3)))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ConnectionDeniedTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const std::wstring senderCn = L"sender.test.com";
        const std::wstring receiverCn = L"receiver.test.com";
        InstallTestCertInScope senderCert(L"CN=" + senderCn);
        InstallTestCertInScope receiverCert(L"CN=" + receiverCn);

        SecuritySettings noOneIsAllowedSecuritySettings = TTestUtil::CreateX509SettingsTp(
            receiverCert.Thumbprint()->PrimaryToString(),
            L"",
            L"0000000000000000000000000000000000000000", //Assuming this will match any certificate thumbprints
            L"");

        auto receiver = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");

        expect(receiver->SetSecurity(noOneIsAllowedSecuritySettings).IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        auto sender = DatagramTransportFactory::CreateTcpClient();
        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            senderCert.Thumbprint()->PrimaryToString(),
            L"", 
            receiverCert.Thumbprint()->PrimaryToString(),
            L"");

        expect(sender->SetSecurity(senderSecSettings).IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        AutoResetEvent connectionFaulted(false);
        sender->SetConnectionFaultHandler([&connectionFaulted, &target](ISendTarget const & faultedTarget, ErrorCode fault)
        {
            Trace.WriteInfo(TraceType, "connection to {0} faulted: {1}", faultedTarget.Address(), fault);
            expect(target.get() == &faultedTarget) << fatal;
            expect(fault.IsError(ErrorCodeValue::ConnectionDenied)) << fatal;
            connectionFaulted.Set();
        });

        auto msg = std::make_unique<Message>();
        msg->Headers.Add(MessageIdHeader());

        AutoResetEvent sendFailed(false);
        msg->SetSendStatusCallback([&sendFailed](ErrorCode const & error, MessageUPtr&&)
        {
            Trace.WriteInfo(TraceType, "send failed: {0}", error);
            expect(error.IsError(ErrorCodeValue::ConnectionDenied)) << fatal;
            sendFailed.Set();
        });

        Trace.WriteInfo(TraceType, "sending test message {0}", msg->TraceId());
        auto error = sender->SendOneWay(target, std::move(msg));
        expect(error.IsSuccess()) << fatal;

        expect(sendFailed.WaitOne(TimeSpan::FromSeconds(15))) << fatal;
        expect(connectionFaulted.WaitOne(TimeSpan::FromSeconds(15))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SecureMessageSendCallBackTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto receiver = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509SettingsTp(
            testCert.Thumbprint()->PrimaryToString(),
            L"",
            testCert.Thumbprint()->PrimaryToString(),
            L"");

        expect(receiver->SetSecurity(securitySettings).IsSuccess()) << fatal;
   
   
        expect(receiver->Start().IsSuccess()) << fatal;

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->SetSecurity(securitySettings).IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        AutoResetEvent connectionFaulted(false);
    

        auto msg = std::make_unique<Message>();
        msg->Headers.Add(MessageIdHeader());

        AutoResetEvent sendFailed(false);
        msg->SetSendStatusCallback([&sendFailed](ErrorCode const & error, MessageUPtr&&)
        {
            Trace.WriteInfo(TraceType, "Send Completed : {0}", error);
            expect(error.IsSuccess()) << fatal;
            sendFailed.Set();
        });

        Trace.WriteInfo(TraceType, "sending test message {0}", msg->TraceId());
        auto error = sender->SendOneWay(target, std::move(msg));
        expect(error.IsSuccess()) << fatal;

        expect(sendFailed.WaitOne(TimeSpan::FromSeconds(15))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClientServerMessageSizeLimitTest_X509_WithoutClientRole1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ClientServerMessageSizeLimitTest_WithoutClientRole(true, true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClientServerMessageSizeLimitTest_X509_WithoutClientRole2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ClientServerMessageSizeLimitTest_WithoutClientRole(true, false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClientServerMessageSizeLimitTest_X509_WithoutClientRole3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ClientServerMessageSizeLimitTest_WithoutClientRole(false, true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClientServerMessageSizeLimitTest_X509_WithoutClientRole4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        ClientServerMessageSizeLimitTest_WithoutClientRole(false, false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClientServerMessageSizeLimitTest_X509_ClientRoleEnabled()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        Assert::DisableTestAssertInThisScope disableTestAssertInThisScope;

        const std::wstring clientCn = L"client.test.com";
        const std::wstring adminClinetCn = L"adminclient.test.com";
        const std::wstring serverCn = L"server.test.com";
        InstallTestCertInScope clientCert(L"CN=" + clientCn);
        InstallTestCertInScope adminClientCert(L"CN=" + adminClinetCn);
        InstallTestCertInScope serverCert(L"CN=" + serverCn);

        auto clientSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCert.Thumbprint()->PrimaryToString(),
            L"", 
            serverCert.Thumbprint()->PrimaryToString(),
            L"");

        auto adminClientSecSettings = TTestUtil::CreateX509SettingsTp(
            adminClientCert.Thumbprint()->PrimaryToString(),
            L"",
            serverCert.Thumbprint()->PrimaryToString(),
            L"");

        auto serverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCert.Thumbprint()->PrimaryToString(),
            L"",
            clientCert.Thumbprint()->PrimaryToString(),
            L"");

        serverSecSettings.EnableAdminRole(
            adminClientCert.Thumbprint()->PrimaryToString(),
            SecurityConfig::X509NameMap(),
            std::wstring());

        auto client = DatagramTransportFactory::CreateTcpClient();
        auto adminClient = DatagramTransportFactory::CreateTcpClient();
        auto server = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());

        expect(client->SetSecurity(clientSecSettings).IsSuccess()) << fatal;
        expect(adminClient->SetSecurity(adminClientSecSettings).IsSuccess()) << fatal;
        expect(server->SetSecurity(serverSecSettings).IsSuccess()) << fatal;

        std::uint32_t lowMessageSizeLimit = 1024;
        client->SetMaxOutgoingFrameSize(lowMessageSizeLimit);
        adminClient->SetMaxOutgoingFrameSize(lowMessageSizeLimit);
        server->SetMaxIncomingFrameSize(lowMessageSizeLimit);

        // Make sure message size is over the limit
        std::wstring requestBodyString;
        while (requestBodyString.size() * sizeof(wchar_t) < TransportSecurity::Test_GetInternalMaxFrameSize(lowMessageSizeLimit))
        {
            requestBodyString += L"Message ";
        }
        requestBodyString += L"oh yeah";

        TcpTestMessage requestBody(requestBodyString);

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        ISendTarget::SPtr clientTargetOnServer;
        TTestUtil::SetMessageHandler(
            server,
            testAction,
            [&messageReceived, requestBody, &clientTargetOnServer, server](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "server got a message from {0}", st->Address());
                clientTargetOnServer = st;

                if (message->Actor == Actor::GenericTestActor)
                {
                    //ping from clients
                    Trace.WriteInfo(TraceType, "server replies to ping {0}", message->TraceId());
                    server->SendOneWay(st, std::move(message));
                }
                else
                {
                    TcpTestMessage body;
                    expect(message->GetBody(body)) << fatal;
                    expect(requestBody.message_ == body.message_) << fatal;
                }

                messageReceived.Set();
            });

        auto maxFrameSize = server->Security()->MaxIncomingFrameSize();
        expect(maxFrameSize > lowMessageSizeLimit) << fatal; // Due to safety margin added inside transport
        expect(maxFrameSize == server->Security()->MaxIncomingFrameSize()) << fatal; // Verification for RDBug 3130417

        expect(server->Start().IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "test with admin client");
        {
            AutoResetEvent adminClientReceivedMsg(false);
            TTestUtil::SetMessageHandler(
                adminClient,
                testAction,
                [&adminClientReceivedMsg, &requestBody](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
                {
                    Trace.WriteInfo(TraceType, "admin client got a message from {0}", st->Address());

                    if (message->Actor != Actor::GenericTestActor)
                    {
                        TcpTestMessage body;
                        expect(message->GetBody(body)) << fatal;
                        expect(requestBody.message_ == body.message_) << fatal;
                        adminClientReceivedMsg.Set();
                    }
                    else
                    {
                        Trace.WriteInfo(TraceType, "admin client ignores ping reply");
                    }
                });

            expect(adminClient->Start().IsSuccess()) << fatal;

            ISendTarget::SPtr target = adminClient->ResolveTarget(server->ListenAddress(), L"");
            expect(target) << fatal;

            auto ping = std::make_unique<Message>();
            ping->Headers.Add(ActionHeader(testAction));
            ping->Headers.Add(ActorHeader(Actor::GenericTestActor));
            ping->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "ping with {0} from admin client", ping->TraceId());
            auto error = adminClient->SendOneWay(target, std::move(ping));
            expect(error.IsSuccess()) << fatal;
            expect(messageReceived.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            //no need to wait for ping reply to be recevied by admin clients. unlike non-admin clients,
            //oversized outgoing messages from admin clients should not be dropped either before or after
            //the connection is confirmed

            auto oversizedFromAdminClient = std::make_unique<Message>(requestBody);
            oversizedFromAdminClient->Headers.Add(ActionHeader(testAction));
            oversizedFromAdminClient->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "sending oversized message {0} from admin client", oversizedFromAdminClient->TraceId());
            error = adminClient->SendOneWay(target, std::move(oversizedFromAdminClient));
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "Oversized message from admin client should not be dropped");
            expect(messageReceived.WaitOne(TimeSpan::FromSeconds(10))) << fatal;

            auto largeMessageFromServerToAdminClient = std::make_unique<Message>(requestBody);
            largeMessageFromServerToAdminClient->Headers.Add(ActionHeader(testAction));
            largeMessageFromServerToAdminClient->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "server sending oversized message {0} to adminClient", largeMessageFromServerToAdminClient->TraceId());
            error = server->SendOneWay(clientTargetOnServer, std::move(largeMessageFromServerToAdminClient));
            Trace.WriteInfo(TraceType, "server send returned {0}, server should be able to send oversized message to client", error);
            expect(error.IsSuccess()) << fatal;
            expect(adminClientReceivedMsg.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
        }

        Trace.WriteInfo(TraceType, "Testing with non-admin client");
        {
            AutoResetEvent clientReceivedMsg(false);
            TTestUtil::SetMessageHandler(
                client,
                testAction,
                [&clientReceivedMsg, &requestBody](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
                {
                    Trace.WriteInfo(TraceType, "client got a message from {0}", st->Address());

                    if (message->Actor != Actor::GenericTestActor)
                    {
                        TcpTestMessage body;
                        expect(message->GetBody(body)) << fatal;
                        expect(requestBody.message_ == body.message_) << fatal;
                    }

                    clientReceivedMsg.Set();
                });

            expect(client->Start().IsSuccess()) << fatal;

            ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress(), L"");
            expect(target) << fatal;

            auto ping = std::make_unique<Message>();
            ping->Headers.Add(ActionHeader(testAction));
            ping->Headers.Add(ActorHeader(Actor::GenericTestActor));
            ping->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(
                TraceType,
                "sending ping {0} to trigger security negotiaion, dropping on sending side is only enabled after security negotiation is completed",
                ping->TraceId());
            auto error = client->SendOneWay(target, std::move(ping));
            expect(error.IsSuccess()) << fatal;
            Trace.WriteInfo(TraceType, "server waiting for message from client");
            expect(messageReceived.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            Trace.WriteInfo(TraceType, "client waiting for ping reply to make sure security negotiation is completed on client side");
            expect(clientReceivedMsg.WaitOne(TimeSpan::FromSeconds(10))) << fatal;

            auto oneway = std::make_unique<Message>(requestBody);
            oneway->Headers.Add(ActionHeader(testAction));
            oneway->Headers.Add(MessageIdHeader());
            std::size_t messageSize = oneway->SerializedSize();

            error = client->SendOneWay(target, std::move(oneway));
            Trace.WriteInfo(TraceType, "Message should be dropped due to size limit on the sender");
            expect(error.IsError(ErrorCodeValue::MessageTooLarge)) << fatal;
            expect(!(messageReceived.WaitOne(TimeSpan::FromMilliseconds(100)))) << fatal;

            auto largeMessageFromServerToClient = std::make_unique<Message>(requestBody);
            largeMessageFromServerToClient->Headers.Add(ActionHeader(testAction));
            largeMessageFromServerToClient->Headers.Add(MessageIdHeader());
            error = server->SendOneWay(clientTargetOnServer, std::move(largeMessageFromServerToClient));
            Trace.WriteInfo(TraceType, "server send returned {0}, server should be able to send oversized message to client", error);
            expect(error.IsSuccess()) << fatal;
            expect(clientReceivedMsg.WaitOne(TimeSpan::FromSeconds(10))) << fatal;

            Trace.WriteInfo(TraceType, "Increase message size limit on sender: {0} -> {1}", lowMessageSizeLimit, messageSize);
            client->SetMaxOutgoingFrameSize(static_cast<std::uint32_t>(messageSize));

            auto oneway1 = std::make_unique<Message>(requestBody);
            oneway1->Headers.Add(ActionHeader(testAction));
            oneway1->Headers.Add(MessageIdHeader());
            error = client->SendOneWay(target, std::move(oneway1));
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "Message should be dropped due to size limit on the receiver");
            expect(!(messageReceived.WaitOne(TimeSpan::FromSeconds(0.1)))) << "Message should be dropped due to size limit on the receiver" << fatal;

            Trace.WriteInfo(TraceType, "Increase message size limit on receiver: {0} -> {1}", lowMessageSizeLimit, messageSize);
            server->SetMaxIncomingFrameSize(static_cast<std::uint32_t>(messageSize));

            Trace.WriteInfo(TraceType, "wait for old connection cleanup to complete so that new messages will not be dropped due to cleanup");
            TTestUtil::WaitUntil([&] { return target->ConnectionCount() == 0; }, TimeSpan::FromSeconds(3));

            auto oneway2 = std::make_unique<Message>(requestBody);
            oneway2->Headers.Add(ActionHeader(testAction));
            oneway2->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "sending after fixing size limits");
            error = client->SendOneWay(target, std::move(oneway2));
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "Message should be received since both limits have been raised");
            expect(messageReceived.WaitOne(TimeSpan::FromSeconds(10))) << "Message should be received since both limits have been raised" << fatal;

            Trace.WriteInfo(TraceType, "Reduce message size limit on receiver: {0} -> {1}", messageSize, lowMessageSizeLimit);
            server->SetMaxIncomingFrameSize(lowMessageSizeLimit);

            auto oneway3 = std::make_unique<Message>(requestBody);
            oneway3->Headers.Add(ActionHeader(testAction));
            oneway3->Headers.Add(MessageIdHeader());
            error = client->SendOneWay(target, std::move(oneway3));
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "Message should be dropped due to incoming message size limit on the server");
            expect(!(messageReceived.WaitOne(TimeSpan::FromSeconds(0.1)))) << "Message should be dropped due to size limit on the receiver" << fatal;

            Trace.WriteInfo(TraceType, "wait for old connection cleanup to complete so that new messages will not be dropped due to cleanup");
            TTestUtil::WaitUntil([&] { return target->ConnectionCount() == 0; }, TimeSpan::FromSeconds(3));

            Trace.WriteInfo(TraceType, "Reduce message size limit on sender: {0} -> {1}", messageSize, lowMessageSizeLimit);
            client->SetMaxOutgoingFrameSize(lowMessageSizeLimit);

            ping = std::make_unique<Message>();
            ping->Headers.Add(ActionHeader(testAction));
            ping->Headers.Add(ActorHeader(Actor::GenericTestActor));
            ping->Headers.Add(MessageIdHeader());
            Trace.WriteInfo(TraceType, "ping again with {0} as connection was closed by server due to oversized incoming message above", ping->TraceId());
            error = client->SendOneWay(target, std::move(ping));
            Trace.WriteInfo(TraceType, "client send returned {0}", error);
            expect(error.IsSuccess()) << fatal;
            Trace.WriteInfo(TraceType, "server waiting for message from client");
            expect(messageReceived.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
            Trace.WriteInfo(TraceType, "client waiting for ping reply to make sure security negotiation is completed on client side");
            expect(clientReceivedMsg.WaitOne(TimeSpan::FromSeconds(10))) << fatal;

            auto oneway4 = std::make_unique<Message>(requestBody);
            oneway4->Headers.Add(ActionHeader(testAction));
            oneway4->Headers.Add(MessageIdHeader());
            error = client->SendOneWay(target, std::move(oneway4));
            Trace.WriteInfo(TraceType, "client send returned {0}, message should be dropped due to size limit on the sender", error);
            expect(error.IsError(ErrorCodeValue::MessageTooLarge)) << fatal;
            expect(!(messageReceived.WaitOne(TimeSpan::FromMilliseconds(100)))) << fatal;
        }

        client->Stop();
        adminClient->Stop();
        server->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ReplyBeyondClientLimit()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Assert::DisableTestAssertInThisScope disableTestAssertInThisScope;

        const std::wstring clientCn = L"client.test.com";
        const std::wstring serverCn = L"server.test.com";
        InstallTestCertInScope clientCert(L"CN=" + clientCn);
        InstallTestCertInScope serverCert(L"CN=" + serverCn);

        auto clientSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCert.Thumbprint()->PrimaryToString(),
            L"",
            serverCert.Thumbprint()->PrimaryToString(),
            L"");

        auto serverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCert.Thumbprint()->PrimaryToString(),
            L"",
            clientCert.Thumbprint()->PrimaryToString(),
            L"");

        auto clientRootSPtr = std::make_shared<ComponentRoot>();

        auto client = TcpDatagramTransport::CreateClient();
        expect(client->SetSecurity(clientSecSettings).IsSuccess()) << fatal;
        auto size = 10000;
        client->SetMaxIncomingFrameSize(static_cast<std::uint32_t>(size));

        auto clientDemuxer = std::make_shared<Demuxer>(*clientRootSPtr, client);

        auto rrw = RequestReplyWrapper::Create(client);
        auto requestReply = rrw->InitRequestReply();

        clientDemuxer->SetReplyHandler(*requestReply);

        expect(clientDemuxer->Open().IsSuccess()) << fatal;
        expect(client->Start().IsSuccess()) << fatal;

        auto serverRoot = std::make_shared<ComponentRoot>();

        auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        expect(server->SetSecurity(serverSecSettings).IsSuccess()) << fatal;
        auto serverDemuxer = std::make_shared<Demuxer>(*serverRoot, server);

        serverDemuxer->RegisterMessageHandler(
            Actor::GenericTestActor,
            [&](MessageUPtr &, ReceiverContextUPtr & receiverContext)
            {
                auto reply = (std::make_unique<Message>(TestMessageBody(size * 100)));
                auto replyError = receiverContext->Reply(std::move(reply));
                Trace.WriteInfo(TraceType, "replyError : {0}", replyError);
                expect(replyError.IsError(ErrorCodeValue::MessageTooLarge)) << fatal;
            }, false);
        expect(serverDemuxer->Open().IsSuccess()) << fatal;

        expect(server->Start().IsSuccess()) << fatal;
        auto address = client->ResolveTarget(server->ListenAddress());
        expect(address != nullptr) << fatal;
        ManualResetEvent requestCompleted(false);
        TimeSpan timeout = TimeSpan::FromSeconds(20);

        auto request = (std::make_unique<Message>(TestMessageBody()));
        request->Headers.Add(ActorHeader(Actor::GenericTestActor));
        request->Headers.Add(MessageIdHeader());

        ErrorCode error;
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
        Trace.WriteInfo(TraceType, "request&reply error: {0}", error);
        expect(error.IsError(ErrorCodeValue::MessageTooLarge)) << fatal;

        client->Stop();
        clientDemuxer->Close();
        requestReply->Close();
        server->Stop();
        serverDemuxer->Close();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ReplyBeyondServerSideLimit()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Assert::DisableTestAssertInThisScope disableTestAssertInThisScope;

        const std::wstring clientCn = L"client.test.com";
        const std::wstring serverCn = L"server.test.com";
        InstallTestCertInScope clientCert(L"CN=" + clientCn);
        InstallTestCertInScope serverCert(L"CN=" + serverCn);

        auto clientSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCert.Thumbprint()->PrimaryToString(),
            L"",
            serverCert.Thumbprint()->PrimaryToString(),
            L"");

        auto serverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCert.Thumbprint()->PrimaryToString(),
            L"",
            clientCert.Thumbprint()->PrimaryToString(),
            L"");

        auto clientRootSPtr = std::make_shared<ComponentRoot>();

        auto client = TcpDatagramTransport::CreateClient();
        expect(client->SetSecurity(clientSecSettings).IsSuccess()) << fatal;

        auto clientDemuxer = std::make_shared<Demuxer>(*clientRootSPtr, client);

        auto rrw = RequestReplyWrapper::Create(client);
        auto requestReply = rrw->InitRequestReply();

        clientDemuxer->SetReplyHandler(*requestReply);

        expect(clientDemuxer->Open().IsSuccess()) << fatal;
        expect(client->Start().IsSuccess()) << fatal;

        auto serverRoot = std::make_shared<ComponentRoot>();

        auto server = TcpDatagramTransport::Create(TTestUtil::GetListenAddress());
        expect(server->SetSecurity(serverSecSettings).IsSuccess()) << fatal;
        std::uint32_t serverOutgoingLimit = 10000;
        server->SetMaxOutgoingFrameSize(serverOutgoingLimit);

        auto serverDemuxer = std::make_shared<Demuxer>(*serverRoot, server);

        serverDemuxer->RegisterMessageHandler(
            Actor::GenericTestActor,
            [&](MessageUPtr &, ReceiverContextUPtr & receiverContext)
            {
                auto reply = (std::make_unique<Message>(TestMessageBody(serverOutgoingLimit * 100)));
                expect(receiverContext->ReplyTarget->MaxOutgoingMessageSize() > TransportSecurity::Test_GetInternalMaxFrameSize(serverOutgoingLimit)) << fatal;
                auto replyError = receiverContext->Reply(std::move(reply));
                Trace.WriteInfo(TraceType, "reply error: {0}", replyError);
                expect(replyError.IsSuccess()) << fatal;
            },
            false);
        expect(serverDemuxer->Open().IsSuccess()) << fatal;

        expect(server->Start().IsSuccess()) << fatal;
        auto address = client->ResolveTarget(server->ListenAddress());
        expect(address != nullptr) << fatal;
        ManualResetEvent requestCompleted(false);
        TimeSpan timeout = TimeSpan::FromSeconds(3);

        auto request = (std::make_unique<Message>(TestMessageBody()));
        request->Headers.Add(ActorHeader(Actor::GenericTestActor));
        request->Headers.Add(MessageIdHeader());

        ErrorCode error;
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
        Trace.WriteInfo(TraceType, "request&reply error: {0}", error);
        expect(error.IsSuccess()) << fatal;

        client->Stop();
        clientDemuxer->Close();
        requestReply->Close();
        server->Stop();
        serverDemuxer->Close();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::EncryptionTestsX509()
    {
        // Test with different outgoing chunk sizes, some of them are larger than SSL record size
        EncryptionTestX509(3);
        EncryptionTestX509(8);
        EncryptionTestX509(23);
        EncryptionTestX509(512);
        EncryptionTestX509(1024);
        EncryptionTestX509(4095);
        EncryptionTestX509(1023 * 13);
        EncryptionTestX509(1024 * 17);
        EncryptionTestX509(1024 * 32);
    }

    void Cases::AdminRoleTestX509_ClientRoleDisabled()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509SettingsTp(
            testCert.Thumbprint()->PrimaryToString(),
            L"", 
            testCert.Thumbprint()->PrimaryToString(),
            L"");

        AdminRoleTest(securitySettings, false, false);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::AdminRoleTestX509_IncorrectId()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509SettingsTp(
            testCert.Thumbprint()->PrimaryToString(),
            L"", 
            testCert.Thumbprint()->PrimaryToString(),
            L"");

        AdminRoleTest(securitySettings, true, false);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::NegotiationTimeoutTestSsl()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        NegotiationTimeoutTest(SecurityProvider::Ssl);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifndef PLATFORM_UNIX

    void Cases::AdminRoleTestX509_CorrectId()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings securitySettings = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Bob",
            L"WinFabricRing.Rings.WinFabricTestDomain.com");

        // test with client cert thumbprint and common name
        AdminRoleTest(securitySettings, true, true);
        AdminRoleTest(securitySettings, true, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv4NegotiateSspiIntegrityTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Negotiate,
            L"127.0.0.1:0",
            L"127.0.0.1:0",
            ProtectionLevel::Sign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv6NegotiateSspiIntegrityTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Negotiate,
            L"[::1]:0",
            L"[0:0:0:0:0:0:0:1]:0",
            ProtectionLevel::Sign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv4NegotiateSspiEncryptionTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Negotiate,
            L"127.0.0.1:0",
            L"127.0.0.1:0",
            ProtectionLevel::EncryptAndSign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv6NegotiateSspiEncryptionTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Negotiate,
            L"[::1]:0",
            L"[0:0:0:0:0:0:0:1]:0",
            ProtectionLevel::EncryptAndSign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv4KerberosSspiIntegrityTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Kerberos,
            L"127.0.0.1:0",
            L"127.0.0.1:0",
            ProtectionLevel::Sign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv6KerberosSspiIntegrityTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Kerberos,
            L"[::1]:0",
            L"[0:0:0:0:0:0:0:1]:0",
            ProtectionLevel::Sign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv4KerberosSspiEncryptionTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Kerberos,
            L"127.0.0.1:0",
            L"127.0.0.1:0",
            ProtectionLevel::EncryptAndSign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::TcpIPv6KerberosSspiEncryptionTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTestWin(
            SecurityProvider::Kerberos,
            L"[::1]:0",
            L"[0:0:0:0:0:0:0:1]:0",
            ProtectionLevel::EncryptAndSign);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SignTestsWithDeletedHeaders()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        bool deleteHeaderFlags[] = {true, false};
        for (int f = 0; f < 2; ++ f)
        {
            Trace.WriteInfo(TraceType, "delete header = {0}", deleteHeaderFlags[f]);

            for (std::size_t i = 1; i < 100; ++ i)
            {
                SignTestWithDeletedHeaders(i, deleteHeaderFlags[f]);
            }

            SignTestWithDeletedHeaders(127, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(128, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(129, deleteHeaderFlags[f]);

            SignTestWithDeletedHeaders(255, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(256, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(257, deleteHeaderFlags[f]);

            SignTestWithDeletedHeaders(511, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(512, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(513, deleteHeaderFlags[f]);

            SignTestWithDeletedHeaders(1023, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(1024, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(1025, deleteHeaderFlags[f]);

            SignTestWithDeletedHeaders(2047, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(2048, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(2049, deleteHeaderFlags[f]);

            SignTestWithDeletedHeaders(4095, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(4096, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(4097, deleteHeaderFlags[f]);

            SignTestWithDeletedHeaders(8 * 1024, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(16 * 1024, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(32 * 1024, deleteHeaderFlags[f]);
            SignTestWithDeletedHeaders(64 * 1024, deleteHeaderFlags[f]);
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::AdminRoleTestKerberos_ClientRoleDisabled()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SecuritySettings secSet = TTestUtil::CreateKerbSettings();
        AdminRoleTest(secSet, false, false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::AdminRoleTestKerberos_CorrectId()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SecuritySettings secSet = TTestUtil::CreateKerbSettings();        
        AdminRoleTest(secSet, true, true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::AdminRoleTestKerberos_IncorrectId()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        SecuritySettings secSet = TTestUtil::CreateKerbSettings();        
        AdminRoleTest(secSet, true, false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::NegotiationTimeoutTestKerb()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        NegotiationTimeoutTest(SecurityProvider::Kerberos);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509CertIssuerMatchTest1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        X509CertIssuerMatchTest(L"b3 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62", true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509CertIssuerMatchTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        X509CertIssuerMatchTest(L"bc 21 ae 9f 0b 88 cf 6e a9 b4 d6 23 3f 97 2a 60 63 b2 25 a9", false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509CertIssuerMatchTest3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        X509CertIssuerMatchTest(L"bc 21 ae 9f 0b 88 cf 6e a9 b4 d6 23 3f 97 2a 60 63 b2 25 a9,b3 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62", true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }


    void Cases::X509CertIssuerMatchTest_UntrustedRoot()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test with certs validated by subject + issuer, chained to untrusted root, success expected" << std::endl;

        auto subjectName = L"untrusted-root.cert-issuer-match.test.servicefabric";
        auto subject = wformatString("CN={0}", subjectName);
        auto certKeyContainer = L"sf.transport.security.test";

        Common::StringMap subjectIssuerMap;

        // generate a self-signed certificate
        InstallTestCertInScope cert(
            true,                                           // do install
            subject,
            nullptr,                                        // no SANs
            InstallTestCertInScope::DefaultCertExpiry(),
            X509Default::StoreName(),
            certKeyContainer,
            X509StoreLocation::CurrentUser);

        // 1. verify a matching cert (subject + issuer) with an untrusted root is accepted
        subjectIssuerMap.clear();
        subjectIssuerMap.insert(std::pair<std::wstring, std::wstring>(subjectName, cert.Thumbprint()->PrimaryToString()));
        auto names = SecurityConfig::X509NameMap::Parse(subjectIssuerMap);
        ThumbprintSet emptyX5tSet = {};
        auto result = SecurityContextSsl::VerifyCertificate(
            L"untrusted root cert test.1 - basic",  // trace id
            cert.CertContext(),                     // cert being verified
            0,                                      // no CRL check
            true,                                   // ignore CRL offline
            false,                                  // no peer authentication
            emptyX5tSet,                            // no TP-based validation
            names,                                  // match by subject and issuer
            true);                                  // do trace cert
        expect(SUCCEEDED(result)) << fatal;

        // 2. Verify a subject-matching cert is not accepted if the issuer is missing
        subjectIssuerMap.clear();
        subjectIssuerMap.insert(std::pair<std::wstring, std::wstring>(subjectName, L""));
        names = SecurityConfig::X509NameMap::Parse(subjectIssuerMap);
        result = SecurityContextSsl::VerifyCertificate(
            L"untrusted root cert test.2 - no issuer",  // trace id
            cert.CertContext(),                         // cert being verified
            0,                                          // no CRL check
            true,                                       // ignore CRL offline
            false,                                      // no peer authentication
            emptyX5tSet,                                // no TP-based validation
            names,                                      // match by subject and issuer
            true);                                      // do trace cert
        expect(ErrorCodeValue::CertificateNotMatched == result) << fatal;

        // 3. Verify a subject-matching cert is not accepted if the issuer does not match
        subjectIssuerMap.clear();
        subjectIssuerMap.insert(std::pair<std::wstring, std::wstring>(subjectName, L"deadbeef00deadbeef00deadbeef00deadbeef00"));
        names = SecurityConfig::X509NameMap::Parse(subjectIssuerMap);
        result = SecurityContextSsl::VerifyCertificate(
            L"untrusted root cert test.3 - mismatching issuer", // trace id
            cert.CertContext(),                                 // cert being verified
            0,                                                  // no CRL check
            true,                                               // ignore CRL offline
            false,                                              // no peer authentication
            emptyX5tSet,                                        // no TP-based validation
            names,                                              // match by subject and issuer
            true);                                              // do trace cert
        expect(ErrorCodeValue::CertificateNotMatched == result) << fatal;

        // 4. verify a non-matching cert is not accepted
        subjectIssuerMap.clear();
        subjectIssuerMap.insert(std::pair<std::wstring, std::wstring>(L"unexpected.match", cert.Thumbprint()->PrimaryToString()));
        names = SecurityConfig::X509NameMap::Parse(subjectIssuerMap);
        result = SecurityContextSsl::VerifyCertificate(
            L"untrusted root cert test.4 - mismatching subject",// trace id
            cert.CertContext(),                                 // cert being verified
            0,                                                  // no CRL check
            true,                                               // ignore CRL offline
            false,                                              // no peer authentication
            emptyX5tSet,                                        // no TP-based validation
            names,                                              // match by subject and issuer
            true);                                              // do trace cert
        expect(ErrorCodeValue::CertificateNotMatched == result) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SecurityProviderMismatchTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto server = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");
        SecuritySettings serverSecurity = TTestUtil::CreateKerbSettings();
        expect(server->SetSecurity(serverSecurity).IsSuccess()) << fatal;
        expect(server->Start().IsSuccess()) << fatal;

        InstallTestCertInScope clientCert(L"CN=client@SecurityProviderMismatchTest");
        SecuritySettings clientSecurity = TTestUtil::CreateX509SettingsTp(
            clientCert.Thumbprint()->PrimaryToString(),
            L"",
            clientCert.Thumbprint()->PrimaryToString(),
            L"");

        auto client = DatagramTransportFactory::CreateTcpClient();
        expect(client->SetSecurity(clientSecurity).IsSuccess()) << fatal;
        expect(client->Start().IsSuccess()) << fatal;

        auto msg(std::make_unique<Message>());
        msg->Headers.Add(MessageIdHeader());

        ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress());
        expect(target) << fatal;

        AutoResetEvent connectionFaulted(false);
        ErrorCode error;
        client->SetConnectionFaultHandler([&connectionFaulted, &error](ISendTarget const & faultedTarget, ErrorCode fault)
        {
            Trace.WriteInfo(TraceType, "connection to {0} faulted: {1}:{2}", faultedTarget.Address(), fault, fault.Message);
            error = fault;
            connectionFaulted.Set();
        });

        client->SendOneWay(target, std::move(msg));

        expect(connectionFaulted.WaitOne(TimeSpan::FromSeconds(20))) << fatal;
        Trace.WriteInfo(TraceType, "connetion fault = {0}", error);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    void Cases::X509_LoadByThumbprint_DoubleLoad()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope cert;

        std::vector<SecurityCredentialsSPtr> cred;
        auto err = SecurityCredentials::AcquireSsl(
            cert.StoreLocation(),
            cert.StoreName(),
            cert.Thumbprint(),
            &cred,
            nullptr);

        Trace.WriteInfo(TraceType, "reload should get the same result");
        std::vector<SecurityCredentialsSPtr> cred2;
        err = SecurityCredentials::AcquireSsl(
            cert.StoreLocation(),
            cert.StoreName(),
            cert.Thumbprint(),
            &cred2,
            nullptr);

        expect(SecurityCredentials::SortedVectorsEqual(cred, cred2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoCommonNames()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        auto cn1 = wformatString("name1-{0}", Guid::NewGuid());
        auto cn2 = wformatString("name2-{0}", Guid::NewGuid());
        InstallTestCertInScope testCert1(L"CN=" + cn1);
        InstallTestCertInScope testCert1_2(L"CN=" + cn1, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));
        InstallTestCertInScope testCert2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(72));
        InstallTestCertInScope testCert2_2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(24));
        InstallTestCertInScope testCert2_3(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(70));

        auto securitySettings  = TTestUtil::CreateX509Settings(cn1, cn2, L"DoesNotMatterForThisTest", L"");
        std::vector<SecurityCredentialsSPtr> credentials, svrCredentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials,
            &svrCredentials);

        expect(error.IsSuccess()) << fatal;

        expect(credentials.size() == 5) << fatal;
        expect(svrCredentials.size() == 5) << fatal;

        Trace.WriteInfo(TraceType, "testCert2 should be loaded because its expiration is later than testCert1");
        expect(credentials.front()->X509CertThumbprint() == *(testCert2.Thumbprint())) << fatal;
        expect(svrCredentials.front()->X509CertThumbprint() == *(testCert2.Thumbprint())) << fatal;

        Trace.WriteInfo(TraceType, "reload should get the same result");
        std::vector<SecurityCredentialsSPtr> credentials2, svrCredentials2;
        error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials2,
            &svrCredentials2);

        expect(SecurityCredentials::SortedVectorsEqual(credentials, credentials2)) << fatal;
        expect(SecurityCredentials::SortedVectorsEqual(svrCredentials, svrCredentials2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoCommonNames2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        auto cn1 = wformatString("name1-{0}", Guid::NewGuid());
        auto cn2 = wformatString("name2-{0}", Guid::NewGuid());
        InstallTestCertInScope testCert1(L"CN=" + cn1);
        InstallTestCertInScope testCert1_2(L"CN=" + cn1, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));
        InstallTestCertInScope testCert2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(72));

        //The following two certs are specified the same expiration as the two above, to test edge case for expiration sorting,
        //the ordering of these two certs relative to the two above will be non-deterministic after sorting.
        InstallTestCertInScope testCert2_2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));
        InstallTestCertInScope testCert2_3(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(72));

        auto securitySettings = TTestUtil::CreateX509Settings(cn2, cn1, L"DoesNotMatterForThisTest", L"");
        std::vector<SecurityCredentialsSPtr> credentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials,
            nullptr);

        expect(error.IsSuccess()) << fatal;

        expect(credentials.size() == 5) << fatal;

        Trace.WriteInfo(TraceType, "testCert2 should be loaded because its expiration is later than testCert1");
        expect(credentials.front()->X509CertThumbprint() == *(testCert2.Thumbprint()) ||
            credentials.front()->X509CertThumbprint() == *(testCert2_3.Thumbprint())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoCommonNames3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        auto cn1 = wformatString("name1-{0}", Guid::NewGuid());
        auto cn2 = wformatString("name2-{0}", Guid::NewGuid());
        InstallTestCertInScope testCert1(L"CN=" + cn1);
        InstallTestCertInScope testCert1_2(L"CN=" + cn1, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(24));
        InstallTestCertInScope testCert2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(72));
        InstallTestCertInScope testCert2_2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));
        InstallTestCertInScope testCert2_3(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(70));

        auto securitySettings = TTestUtil::CreateX509Settings(cn1, cn2, L"DoesNotMatterForThisTest", L"");
        std::vector<SecurityCredentialsSPtr> svrCredentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            nullptr,
            &svrCredentials);

        expect(error.IsSuccess()) << fatal;

        expect(svrCredentials.size() == 5) << fatal;

        Trace.WriteInfo(TraceType, "testCert2 should be loaded because its expiration is later than testCert1");
        expect(svrCredentials.front()->X509CertThumbprint() == *(testCert2.Thumbprint())) << fatal;

        Trace.WriteInfo(TraceType, "reload should get the same result");
        std::vector<SecurityCredentialsSPtr> svrCredentials2;
        error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            nullptr,
            &svrCredentials2);

        expect(SecurityCredentials::SortedVectorsEqual(svrCredentials, svrCredentials2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoCommonNames4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        auto cn1 = wformatString("name1-{0}", Guid::NewGuid());
        auto cn2 = wformatString("name2-{0}", Guid::NewGuid());
        InstallTestCertInScope testCert1(L"CN=" + cn1);
        InstallTestCertInScope testCert1_2(L"CN=" + cn1, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));

        Trace.WriteInfo(TraceType, "findValue has both cn1 and cn2, but testCert2 is not installed");
        auto securitySettings = TTestUtil::CreateX509Settings(cn1, cn2, L"DoesNotMatterForThisTest", L"");
        std::vector<SecurityCredentialsSPtr> credentials, svrCredentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials,
            &svrCredentials);

        expect(error.IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "credentials: {0}", SecurityCredentials::VectorsToString(credentials));
        expect(credentials.size() == 2) << fatal;
        Trace.WriteInfo(TraceType, "svrCredentials: {0}", SecurityCredentials::VectorsToString(svrCredentials));
        expect(svrCredentials.size() == 2) << fatal;

        Trace.WriteInfo(TraceType, "testCert1_2 should be loaded because its expiration is later than testCert1");
        expect(credentials.front()->X509CertThumbprint() == *(testCert1_2.Thumbprint())) << fatal;
        expect(svrCredentials.front()->X509CertThumbprint() == *(testCert1_2.Thumbprint())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoCommonNames5()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        auto cn1 = wformatString("name1-{0}", Guid::NewGuid());
        auto cn2 = wformatString("name2-{0}", Guid::NewGuid());
        InstallTestCertInScope testCert2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));
        InstallTestCertInScope testCert2_2(L"CN=" + cn2, nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(72));
        InstallTestCertInScope testCert2_3(L"CN=" + cn2, nullptr);

        Trace.WriteInfo(TraceType, "findValue has both cn1 and cn2, but testCert1 is not installed");
        auto securitySettings = TTestUtil::CreateX509Settings(cn1, cn2, L"DoesNotMatterForThisTest", L"");
        std::vector<SecurityCredentialsSPtr> credentials, svrCredentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials,
            &svrCredentials);

        expect(error.IsSuccess()) << fatal;

        expect(credentials.size() == 3) << fatal;
        expect(svrCredentials.size() == 3) << fatal;

        Trace.WriteInfo(TraceType, "testCert1_2 should be loaded because its expiration is later than testCert1");
        expect(credentials.front()->X509CertThumbprint() == *(testCert2_2.Thumbprint())) << fatal;
        expect(svrCredentials.front()->X509CertThumbprint() == *(testCert2_2.Thumbprint())) << fatal;

        Trace.WriteInfo(TraceType, "reload should get the same result");
        std::vector<SecurityCredentialsSPtr> credentials2, svrCredentials2;
        error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials2,
            &svrCredentials2);

        expect(SecurityCredentials::SortedVectorsEqual(credentials, credentials2)) << fatal;
        expect(SecurityCredentials::SortedVectorsEqual(svrCredentials, svrCredentials2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoThumbprints()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        InstallTestCertInScope testCert1(L"");
        InstallTestCertInScope testCert2(L"", nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));

        auto securitySettings = TTestUtil::CreateX509Settings2(
            testCert1.Thumbprint()->PrimaryToString(),
            testCert2.Thumbprint()->PrimaryToString(),
            L"DoesNotMatterForThisTest",
            L"");

        std::vector<SecurityCredentialsSPtr> credentials, svrCredentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials,
            &svrCredentials);

        expect(error.IsSuccess()) << fatal;

        expect(credentials.size() == 2) << fatal;
        expect(svrCredentials.size() == 2) << fatal;

        Trace.WriteInfo(TraceType, "testCert1 should be loaded because its expiration is later than testCert1");
        expect(credentials.front()->X509CertThumbprint() == *(testCert2.Thumbprint())) << fatal;
        expect(svrCredentials.front()->X509CertThumbprint() == *(testCert2.Thumbprint())) << fatal;

        Trace.WriteInfo(TraceType, "reload should get the same result");
        std::vector<SecurityCredentialsSPtr> credentials2, svrCredentials2;
        error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials2,
            &svrCredentials2);

        expect(SecurityCredentials::SortedVectorsEqual(credentials, credentials2)) << fatal;
        expect(SecurityCredentials::SortedVectorsEqual(svrCredentials, svrCredentials2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoThumbprints2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        InstallTestCertInScope testCert1(L"", nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));
        InstallTestCertInScope testCert2(L"");

        auto securitySettings = TTestUtil::CreateX509Settings2(
            testCert1.Thumbprint()->PrimaryToString(),
            testCert2.Thumbprint()->PrimaryToString(),
            L"DoesNotMatterForThisTest",
            L"");

        std::vector<SecurityCredentialsSPtr> credentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials,
            nullptr);

        expect(error.IsSuccess()) << fatal;

        expect(credentials.size() == 2) << fatal;

        Trace.WriteInfo(TraceType, "testCert1 should be loaded because its expiration is later than testCert1");
        expect(credentials.front()->X509CertThumbprint() == *(testCert1.Thumbprint())) << fatal;

        Trace.WriteInfo(TraceType, "reload should get the same result");
        std::vector<SecurityCredentialsSPtr> credentials2;
        error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials2,
            nullptr);

        expect(SecurityCredentials::SortedVectorsEqual(credentials, credentials2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoThumbprints3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        InstallTestCertInScope testCert1(L"", nullptr, InstallTestCertInScope::DefaultCertExpiry() + TimeSpan::FromHours(48));
        InstallTestCertInScope testCert2(L"");

        auto securitySettings = TTestUtil::CreateX509Settings2(
            testCert1.Thumbprint()->PrimaryToString(),
            testCert2.Thumbprint()->PrimaryToString(),
            L"DoesNotMatterForThisTest",
            L"");

        std::vector<SecurityCredentialsSPtr> svrCredentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            nullptr,
            &svrCredentials);

        expect(error.IsSuccess()) << fatal;

        expect(svrCredentials.size() == 2) << fatal;

        Trace.WriteInfo(TraceType, "testCert1 should be loaded because its expiration is later than testCert1");
        expect(svrCredentials.front()->X509CertThumbprint() == *(testCert1.Thumbprint())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoThumbprints4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        InstallTestCertInScope testCert1(L"");

        auto securitySettings = TTestUtil::CreateX509Settings2(
            testCert1.Thumbprint()->PrimaryToString(),
            L"ffffffffffffffffffffffffffffffffffffffff", // secondary certificate load will fail
            L"DoesNotMatterForThisTest",
            L"");

        std::vector<SecurityCredentialsSPtr> credentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            &credentials,
            nullptr);

        expect(error.IsSuccess()) << fatal;

        expect(credentials.size() == 1) << fatal;

        Trace.WriteInfo(TraceType, "testCert1 should be loaded because secondary certificate is not installed");
        expect(credentials.front()->X509CertThumbprint() == *(testCert1.Thumbprint())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509_LoadByTwoThumbprints5()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = SecurityConfig::GetConfig().UseSecondaryIfNewer;
        SecurityConfig::GetConfig().UseSecondaryIfNewer = true;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().UseSecondaryIfNewer = saved; });

        InstallTestCertInScope testCert2(L"");

        auto securitySettings = TTestUtil::CreateX509Settings2(
            L"ffffffffffffffffffffffffffffffffffffffff", // primary certificate load will fail
            testCert2.Thumbprint()->PrimaryToString(),
            L"DoesNotMatterForThisTest",
            L"");

        std::vector<SecurityCredentialsSPtr> svrCredentials;
        auto error = SecurityCredentials::AcquireSsl(
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            nullptr,
            &svrCredentials);

        expect(error.IsSuccess()) << fatal;

        expect(svrCredentials.size() == 1) << fatal;

        Trace.WriteInfo(TraceType, "testCert2 should be loaded because primary certificate is not installed");
        expect(svrCredentials.front()->X509CertThumbprint() == *(testCert2.Thumbprint())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"SecSuite"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
        "SecSuite/NegotiationTokenChecksCombinedSize"_test = []
        {
            struct Context : SecurityContext { using SecurityContext::GetMergedMessageBody; };
            auto message = [](std::vector<Common::const_buffer> const & buffers)
            {
                return std::make_unique<Message>(buffers, [](auto const &, void *) {}, nullptr);
            };

            ByteBuffer merged;
            std::byte bytes[]{std::byte{1}, std::byte{2}, std::byte{3}};
            auto input = message({{bytes, 1}, {bytes + 1, 2}});
            expect(Context::GetMergedMessageBody(input, merged) == SEC_E_OK) << fatal;
            expect(std::ranges::equal(merged, bytes));

            // Reuse one block to describe 4 GiB without allocating the payload.
            ByteBuffer block(1u << 16);
            auto oversized = message(std::vector<Common::const_buffer>(1u << 16, {block.data(), block.size()}));
            expect(Context::GetMergedMessageBody(oversized, merged) ==
                opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow));
            expect(std::ranges::equal(merged, bytes));
            expect(Context::GetMergedMessageBody(nullptr, merged) == SEC_E_OK && merged.empty());
        };
        "SecSuite/X509Test_SelfSigned_Ipv4"_test = [] { Cases().X509Test_SelfSigned_Ipv4(); };
        "SecSuite/X509Test_SelfSigned_Ipv6"_test = [] { Cases().X509Test_SelfSigned_Ipv6(); };
        "SecSuite/X509Test_SelfSigned_ChainValidation1"_test = [] { Cases().X509Test_SelfSigned_ChainValidation1(); };
        "SecSuite/X509Test_SelfSigned_ChainValidation2"_test = [] { Cases().X509Test_SelfSigned_ChainValidation2(); };
        "SecSuite/X509Test_Expired"_test = [] { Cases().X509Test_Expired(); };
        "SecSuite/X509Test_CertRefresh_LoadByName"_test = [] { Cases().X509Test_CertRefresh_LoadByName(); };
        "SecSuite/ClaimsAuthWithServerThumbprint"_test = [] { Cases().ClaimsAuthWithServerThumbprint(); };
        "SecSuite/ClaimsAuthWithServerThumbprint2"_test = [] { Cases().ClaimsAuthWithServerThumbprint2(); };
        "SecSuite/ClaimsTokenErrorTest"_test = [] { Cases().ClaimsTokenErrorTest(); };
        "SecSuite/ClaimsTokenExpirationTest"_test = [] { Cases().ClaimsTokenExpirationTest(); };
        "SecSuite/X509_ImplicitPeerTrust_Enabled"_test = [] { Cases().X509_ImplicitPeerTrust_Enabled(); };
        "SecSuite/X509_ImplicitPeerTrust_Disabled"_test = [] { Cases().X509_ImplicitPeerTrust_Disabled(); };
        "SecSuite/X509_ImplicitPeerTrust_Disabled2"_test = [] { Cases().X509_ImplicitPeerTrust_Disabled2(); };
#ifdef PLATFORM_UNIX
        "SecSuite/LeaseTransportMode"_test = [] { Cases().LeaseTransportMode(); };
        "SecSuite/ClaimsAuthTestsWithClientRoles"_test = [] { Cases().ClaimsAuthTestsWithClientRoles(); };
        "SecSuite/X509ManyMessage_SelfSignedTest"_test = [] { Cases().X509ManyMessage_SelfSignedTest(); };
#endif
#ifdef PLATFORM_UNIX
#else
        "SecSuite/ClaimsAuthTestsWithClientRoles"_test = [] { Cases().ClaimsAuthTestsWithClientRoles(); };
        "SecSuite/ClaimsAuthTestsWithClientRolesAndIssuerStores"_test = [] { Cases().ClaimsAuthTestsWithClientRolesAndIssuerStores(); };
        "SecSuite/X509Test_CertRefresh_IssuerStore"_test = [] { Cases().X509Test_CertRefresh_IssuerStore(); };
        "SecSuite/X509TestCASignedCerts_ClientCert"_test = [] { Cases().X509TestCASignedCerts_ClientCert(); };
        "SecSuite/FramingProtectionEnabledByConfig"_test = [] { Cases().FramingProtectionEnabledByConfig(); };
        "SecSuite/FramingProtectionEnabled_OneSided1"_test = [] { Cases().FramingProtectionEnabled_OneSided1(); };
        "SecSuite/FramingProtectionEnabled_OneSided2"_test = [] { Cases().FramingProtectionEnabled_OneSided2(); };
        "SecSuite/FramingProtectionEnabledByConfig_ManyMessages"_test = [] { Cases().FramingProtectionEnabledByConfig_ManyMessages(); };
        "SecSuite/FramingProtectionEnabledByConfig_ManySmallMessages"_test = [] { Cases().FramingProtectionEnabledByConfig_ManySmallMessages(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_ByConfig_EncryptAndSign"_test = [] { Cases().FramingProtectionEnabled_Negotiate_ByConfig_EncryptAndSign(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_ByConfig_Sign"_test = [] { Cases().FramingProtectionEnabled_Negotiate_ByConfig_Sign(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_1"_test = [] { Cases().FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_1(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_2"_test = [] { Cases().FramingProtectionEnabled_Negotiate_OneSided_EncryptAndSign_2(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_OneSided_Sign_1"_test = [] { Cases().FramingProtectionEnabled_Negotiate_OneSided_Sign_1(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_OneSided_Sign_2"_test = [] { Cases().FramingProtectionEnabled_Negotiate_OneSided_Sign_2(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_ManyMessages_EncryptAndSign"_test = [] { Cases().FramingProtectionEnabled_Negotiate_ManyMessages_EncryptAndSign(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_ManySmallMessages_EncryptAndSign"_test = [] { Cases().FramingProtectionEnabled_Negotiate_ManySmallMessages_EncryptAndSign(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_ManyMessages_Sign"_test = [] { Cases().FramingProtectionEnabled_Negotiate_ManyMessages_Sign(); };
        "SecSuite/FramingProtectionEnabled_Negotiate_ManySmallMessages_Sign"_test = [] { Cases().FramingProtectionEnabled_Negotiate_ManySmallMessages_Sign(); };
#endif
        "SecSuite/NonX509SenderWithX509ReceiverTest"_test = [] { Cases().NonX509SenderWithX509ReceiverTest(); };
        "SecSuite/ConnectionDeniedTest"_test = [] { Cases().ConnectionDeniedTest(); };
        "SecSuite/SecureMessageSendCallBackTest"_test = [] { Cases().SecureMessageSendCallBackTest(); };
        "SecSuite/ClientServerMessageSizeLimitTest_X509_WithoutClientRole1"_test = [] { Cases().ClientServerMessageSizeLimitTest_X509_WithoutClientRole1(); };
        "SecSuite/ClientServerMessageSizeLimitTest_X509_WithoutClientRole2"_test = [] { Cases().ClientServerMessageSizeLimitTest_X509_WithoutClientRole2(); };
        "SecSuite/ClientServerMessageSizeLimitTest_X509_WithoutClientRole3"_test = [] { Cases().ClientServerMessageSizeLimitTest_X509_WithoutClientRole3(); };
        "SecSuite/ClientServerMessageSizeLimitTest_X509_WithoutClientRole4"_test = [] { Cases().ClientServerMessageSizeLimitTest_X509_WithoutClientRole4(); };
        "SecSuite/ClientServerMessageSizeLimitTest_X509_ClientRoleEnabled"_test = [] { Cases().ClientServerMessageSizeLimitTest_X509_ClientRoleEnabled(); };
        "SecSuite/ReplyBeyondClientLimit"_test = [] { Cases().ReplyBeyondClientLimit(); };
        "SecSuite/ReplyBeyondServerSideLimit"_test = [] { Cases().ReplyBeyondServerSideLimit(); };
        "SecSuite/EncryptionTestsX509"_test = [] { Cases().EncryptionTestsX509(); };
        "SecSuite/AdminRoleTestX509_ClientRoleDisabled"_test = [] { Cases().AdminRoleTestX509_ClientRoleDisabled(); };
        "SecSuite/AdminRoleTestX509_IncorrectId"_test = [] { Cases().AdminRoleTestX509_IncorrectId(); };
        "SecSuite/NegotiationTimeoutTestSsl"_test = [] { Cases().NegotiationTimeoutTestSsl(); };
#ifndef PLATFORM_UNIX
        "SecSuite/AdminRoleTestX509_CorrectId"_test = [] { Cases().AdminRoleTestX509_CorrectId(); };
        "SecSuite/TcpIPv4NegotiateSspiIntegrityTest"_test = [] { Cases().TcpIPv4NegotiateSspiIntegrityTest(); };
        "SecSuite/TcpIPv6NegotiateSspiIntegrityTest"_test = [] { Cases().TcpIPv6NegotiateSspiIntegrityTest(); };
        "SecSuite/TcpIPv4NegotiateSspiEncryptionTest"_test = [] { Cases().TcpIPv4NegotiateSspiEncryptionTest(); };
        "SecSuite/TcpIPv6NegotiateSspiEncryptionTest"_test = [] { Cases().TcpIPv6NegotiateSspiEncryptionTest(); };
        "SecSuite/TcpIPv4KerberosSspiIntegrityTest"_test = [] { Cases().TcpIPv4KerberosSspiIntegrityTest(); };
        "SecSuite/TcpIPv6KerberosSspiIntegrityTest"_test = [] { Cases().TcpIPv6KerberosSspiIntegrityTest(); };
        "SecSuite/TcpIPv4KerberosSspiEncryptionTest"_test = [] { Cases().TcpIPv4KerberosSspiEncryptionTest(); };
        "SecSuite/TcpIPv6KerberosSspiEncryptionTest"_test = [] { Cases().TcpIPv6KerberosSspiEncryptionTest(); };
        "SecSuite/SignTestsWithDeletedHeaders"_test = [] { Cases().SignTestsWithDeletedHeaders(); };
        "SecSuite/AdminRoleTestKerberos_ClientRoleDisabled"_test = [] { Cases().AdminRoleTestKerberos_ClientRoleDisabled(); };
        "SecSuite/AdminRoleTestKerberos_CorrectId"_test = [] { Cases().AdminRoleTestKerberos_CorrectId(); };
        "SecSuite/AdminRoleTestKerberos_IncorrectId"_test = [] { Cases().AdminRoleTestKerberos_IncorrectId(); };
        "SecSuite/NegotiationTimeoutTestKerb"_test = [] { Cases().NegotiationTimeoutTestKerb(); };
        "SecSuite/X509CertIssuerMatchTest1"_test = [] { Cases().X509CertIssuerMatchTest1(); };
        "SecSuite/X509CertIssuerMatchTest2"_test = [] { Cases().X509CertIssuerMatchTest2(); };
        "SecSuite/X509CertIssuerMatchTest3"_test = [] { Cases().X509CertIssuerMatchTest3(); };
        "SecSuite/X509CertIssuerMatchTest_UntrustedRoot"_test = [] { Cases().X509CertIssuerMatchTest_UntrustedRoot(); };
        "SecSuite/SecurityProviderMismatchTest"_test = [] { Cases().SecurityProviderMismatchTest(); };
#endif
        "SecSuite/X509_LoadByThumbprint_DoubleLoad"_test = [] { Cases().X509_LoadByThumbprint_DoubleLoad(); };
        "SecSuite/X509_LoadByTwoCommonNames"_test = [] { Cases().X509_LoadByTwoCommonNames(); };
        "SecSuite/X509_LoadByTwoCommonNames2"_test = [] { Cases().X509_LoadByTwoCommonNames2(); };
        "SecSuite/X509_LoadByTwoCommonNames3"_test = [] { Cases().X509_LoadByTwoCommonNames3(); };
        "SecSuite/X509_LoadByTwoCommonNames4"_test = [] { Cases().X509_LoadByTwoCommonNames4(); };
        "SecSuite/X509_LoadByTwoCommonNames5"_test = [] { Cases().X509_LoadByTwoCommonNames5(); };
        "SecSuite/X509_LoadByTwoThumbprints"_test = [] { Cases().X509_LoadByTwoThumbprints(); };
        "SecSuite/X509_LoadByTwoThumbprints2"_test = [] { Cases().X509_LoadByTwoThumbprints2(); };
        "SecSuite/X509_LoadByTwoThumbprints3"_test = [] { Cases().X509_LoadByTwoThumbprints3(); };
        "SecSuite/X509_LoadByTwoThumbprints4"_test = [] { Cases().X509_LoadByTwoThumbprints4(); };
        "SecSuite/X509_LoadByTwoThumbprints5"_test = [] { Cases().X509_LoadByTwoThumbprints5(); };
    };
    }

    struct TestMessageHeader : MessageHeader<MessageHeaderId::Example>, public Serialization::FabricSerializable
    {
        TestMessageHeader(std::size_t size)
        {
            data_.reserve(size);
            for (std::uint32_t i = 0; i < size; ++ i)
            {
                data_.push_back((std::byte)i);
            }
        }

        FABRIC_FIELDS_01(data_);

    private:
        std::vector<std::byte> data_;
    };

    void SecureTransportTests::EncryptionTestX509(std::uint32_t outgoingHeaderChunkSize)
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "outgoingHeaderChunkSize = {0}", outgoingHeaderChunkSize);
        MessageHeaders::Test_SetOutgoingChunkSize(outgoingHeaderChunkSize);
        auto restore = Common::OnScopeExit([] { MessageHeaders::Test_SetOutgoingChunkSizeToDefault(); });

        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        auto sender = DatagramTransportFactory::CreateTcpClient();

        InstallTestCertInScope testCert;
        SecuritySettings securitySettings = TTestUtil::CreateX509SettingsTp(
            testCert.Thumbprint()->PrimaryToString(),
            L"", 
            testCert.Thumbprint()->PrimaryToString(),
            L"");

        expect(receiver->SetSecurity(securitySettings).IsSuccess()) << fatal;
        expect(sender->SetSecurity(securitySettings).IsSuccess()) << fatal;

        std::uint32_t headerSizes[] = {
            0,
            1,
            2,
            3,
            outgoingHeaderChunkSize / 3,
            outgoingHeaderChunkSize / 2,
            outgoingHeaderChunkSize - 1,
            outgoingHeaderChunkSize,
            outgoingHeaderChunkSize + 1,
            outgoingHeaderChunkSize + 2,
            (outgoingHeaderChunkSize < 1024) ? (outgoingHeaderChunkSize * 2) : 2048,
            (outgoingHeaderChunkSize < 1024) ? (outgoingHeaderChunkSize * 3) : 3071,
            (outgoingHeaderChunkSize < 1024) ? (outgoingHeaderChunkSize * 16) : 16*1024,
            (outgoingHeaderChunkSize < 1024) ? ((outgoingHeaderChunkSize + 1) * 23) : 23 * 1023,
            (outgoingHeaderChunkSize < 1024) ? (outgoingHeaderChunkSize * 32) : 32 * 1024
        };

        std::uint32_t receiveChunkSize = (std::uint32_t)TransportConfig::GetConfig().SslReceiveChunkSize;
        std::uint32_t bodySizes[] = {
            0,
            1,
            2,
            3,
            receiveChunkSize / 3,
            receiveChunkSize / 2,
            receiveChunkSize - 1,
            receiveChunkSize,
            receiveChunkSize + 1,
            receiveChunkSize + 2,
            receiveChunkSize * 2 - 1,
            receiveChunkSize * 2,
            receiveChunkSize * 2 + receiveChunkSize / 2,
            receiveChunkSize * 3,
            receiveChunkSize * 3 + receiveChunkSize / 3
        };

        const std::uint32_t messageExpected = sizeof(headerSizes) / sizeof(std::uint32_t);
        std::uint32_t messageReceived = 0;
        AutoResetEvent allMessageReceived;

        receiver->SetMessageHandler([&allMessageReceived, &receiver, messageExpected, &messageReceived](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[receiver] got a message {0} from {1}", message->MessageId, st->Address());
            if (message->SerializedBodySize() > 0)
            {
                TestMessageBody payload;
                expect(message->GetBody(payload)) << fatal;
                expect(payload.Verify()) << fatal;
            }

            ++ messageReceived;
            if (messageReceived == messageExpected)
            {
                allMessageReceived.Set();
            }
        });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress(), L"");
        expect(target) << fatal;

        for (std::uint32_t i = 0; i < messageExpected; ++ i)
        {
            MessageUPtr message;
            if (bodySizes[i] == 0)
            {
                message = std::make_unique<Message>();
            }
            else
            {
                message = std::make_unique<Message>(TestMessageBody(bodySizes[i]));
            }

            if (headerSizes[i] > 0)
            {
                message->Headers.Add(MessageIdHeader());
                message->Headers.Add(TestMessageHeader(headerSizes[i]));
            }

            sender->SendOneWay(target, std::move(message));
        }

        expect(allMessageReceived.WaitOne(TimeSpan::FromSeconds(60))) << fatal;

        sender->Stop();
        receiver->Stop();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void SecureTransportTests::SignTestWithDeletedHeaders(std::size_t outgoingHeaderChunkSize, bool deleteHeader)
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "outgoingHeaderChunkSize = {0}", outgoingHeaderChunkSize);
        MessageHeaders::Test_SetOutgoingChunkSize(outgoingHeaderChunkSize);

        auto sender = DatagramTransportFactory::CreateTcpClient();
        auto receiver = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());

        SecuritySettings securitySettings;
        securitySettings.Test_SetRawValues(SecurityProvider::Negotiate, ProtectionLevel::Sign);

        expect(sender->SetSecurity(securitySettings).IsSuccess()) << fatal;
        expect(receiver->SetSecurity(securitySettings).IsSuccess()) << fatal;

        AutoResetEvent replyReceived;
        sender->SetMessageHandler([&replyReceived](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got reply {0} from {1}", message->MessageId, st->Address());
            replyReceived.Set();
        });

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [&messageReceived, &receiver, deleteHeader, outgoingHeaderChunkSize](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message {0} from {1}", message->MessageId, st->Address());
                messageReceived.Set();

                for (std::size_t i = 16; i < 48; ++i)
                {
                    message->Headers.Add(TestMessageHeader(i));
                }

                if (deleteHeader)
                {
                    // Delete some headers to verify deleted-header-skipping when generating signature
                    std::size_t i = 0;
                    for(auto header = message->Headers.Begin(); header != message->Headers.End(); ++i)
                    {
                        if (((outgoingHeaderChunkSize % 2) == 0) && ((i % 2) == 0))
                        {
                            message->Headers.Remove(header);
                        }
                        else if ((outgoingHeaderChunkSize % 3) == (i % 3))
                        {
                            message->Headers.Remove(header);
                        }
                        else
                        {
                            ++ header;
                        }
                    }
                }

                receiver->SendOneWay(st, std::move(message));
            });

        expect(sender->Start().IsSuccess()) << fatal;
        expect(receiver->Start().IsSuccess()) << fatal;

        std::wstring localListenerIdentity = TransportSecurity().LocalWindowsIdentity();

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress(), L"", localListenerIdentity);
        expect(target) << fatal;

        auto message = std::make_unique<Message>();
        for (std::size_t i = 0; i < 32; ++i)
        {
            message->Headers.Add(TestMessageHeader(i));
        }

        if (deleteHeader)
        {
            // Delete some headers to verify deleted-header-skipping when generating signature
            std::size_t i = 0;
            for(auto header = message->Headers.Begin(); header != message->Headers.End(); ++i)
            {
                if (((outgoingHeaderChunkSize % 2) == 0) && ((i % 2) == 0))
                {
                    message->Headers.Remove(header);
                }
                else if ((outgoingHeaderChunkSize % 3) == (i % 3))
                {
                    message->Headers.Remove(header);
                }
                else
                {
                    ++ header;
                }
            }
        }

        message->Headers.Add(MessageIdHeader());
        message->Headers.Add(ActionHeader(testAction));

        sender->SendOneWay(target, std::move(message));

        bool receivedMessageOne = messageReceived.WaitOne(TimeSpan::FromSeconds(60));
        expect(receivedMessageOne) << fatal;

        bool receivedReplyOne = replyReceived.WaitOne(TimeSpan::FromSeconds(60));
        expect(receivedReplyOne) << fatal;

        sender->Stop();
        receiver->Stop();

        MessageHeaders::Test_SetOutgoingChunkSizeToDefault();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void SecureTransportTests::AdminRoleTest(SecuritySettings & securitySettings, bool enable, bool enableCorrectClientId)
    {
        auto client = DatagramTransportFactory::CreateTcpClient();
        expect(client != nullptr) << fatal;
        auto error = client->SetSecurity(securitySettings);
        expect(error.IsSuccess()) << fatal;

        auto server = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        expect(server != nullptr) << fatal;

        TransportSecurity::AssignAdminRoleToLocalUser = false;
        auto restore = Common::OnScopeExit([&] { TransportSecurity::AssignAdminRoleToLocalUser = true; });

        auto securityProvider = securitySettings.SecurityProvider();
        if (securityProvider == SecurityProvider::Ssl)
        {
            if (enable)
            {
                if (enableCorrectClientId)
                {
                    static int counter = 0;
                    if (counter == 0)
                    {
                        ++counter;
                        Trace.WriteInfo(TraceType, "enable admin role with client cert thumbprint");
                        CertContextUPtr clientCert;
                        error = CryptoUtility::GetCertificate(
                            securitySettings.X509StoreLocation(),
                            securitySettings.X509StoreName(),
                            securitySettings.X509FindValue(),
                            clientCert);

                        expect(error.IsSuccess()) << fatal;
                        Thumbprint clientCertThumbprint;
                        error = clientCertThumbprint.Initialize(clientCert.get());
                        expect(error.IsSuccess()) << fatal;
                        securitySettings.EnableAdminRole(wformatString(clientCertThumbprint), SecurityConfig::X509NameMap(), L"");
                    }
                    else
                    {
                        Trace.WriteInfo(TraceType, "enable admin role with client cert commonName");
                        std::wstring certCommonName;
                        error = CryptoUtility::GetCertificateCommonName(
                            securitySettings.X509StoreLocation(),
                            securitySettings.X509StoreName(),
                            securitySettings.X509FindValue(),
                            certCommonName);

                        expect(error.IsSuccess()) << fatal;

                        SecurityConfig::X509NameMap names;
                        names.Add(certCommonName);
                        securitySettings.EnableAdminRole(L"", names, L"");
                    }
                }
                else
                {
                    securitySettings.EnableAdminRole(L"", SecurityConfig::X509NameMap(), L"");
                }
            }
        }
        else
        {
            expect(securityProvider == SecurityProvider::Kerberos) << fatal;

            if (enable)
            {
                if (enableCorrectClientId)
                {
                    securitySettings.EnableAdminRole(TransportSecurity().LocalWindowsIdentity());
                }
                else
                {
                    securitySettings.EnableAdminRole(L"");
                }
            }
        }

        error = server->SetSecurity(securitySettings);
        expect(error.IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        TTestUtil::SetMessageHandler(
            server,
            testAction,
            [securityProvider, enable, enableCorrectClientId, &messageReceived](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "server: got a message {0} from {1}", message->MessageId, st->Address());

                if (enable)
                {
                    if (enableCorrectClientId)
                    {
                        expect(message->IsInRole(RoleMask::Admin)) << fatal;
                        expect(message->Clone()->IsInRole(RoleMask::Admin)) << fatal;
                    }
                    else
                    {
                        expect(message->IsInRole(RoleMask::User)) << fatal;
                        expect(message->Clone()->IsInRole(RoleMask::User)) << fatal;
                    }
                }
                else
                {
                    // when disabled, RoleMask::All should have been assigned
                    expect(message->IsInRole(RoleMask::All)) << fatal;
                    expect(message->Clone()->IsInRole(RoleMask::All)) << fatal;
                    messageReceived.Set();
                    return;
                }

                messageReceived.Set();
            });

        error = server->Start();
        expect(error.IsSuccess()) << fatal;

        error = client->Start();
        expect(error.IsSuccess()) << fatal;

        auto message = std::make_unique<Message>();
        message->Headers.Add(ActionHeader(testAction));
        message->Headers.Add(MessageIdHeader());

        ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress(), L"", TransportSecurity().LocalWindowsIdentity());
        expect(target) << fatal;

        error = client->SendOneWay(target, std::move(message));
        expect(error.IsSuccess()) << fatal;

        messageReceived.WaitOne(TimeSpan::FromSeconds(30));
    }

    void SecureTransportTests::NegotiationTimeoutTest(SecurityProvider::Enum securityProvider)
    {
        TimeSpan savedConnectionOpenTimeout = TransportConfig::GetConfig().ConnectionOpenTimeout;
        TransportConfig::GetConfig().ConnectionOpenTimeout = TimeSpan::FromSeconds(3);
        auto restore = Common::OnScopeExit([savedConnectionOpenTimeout] { TransportConfig::GetConfig().ConnectionOpenTimeout = savedConnectionOpenTimeout; });

        const std::wstring listenerCn = L"NegotiationTimeoutTest";
        InstallTestCertInScope listenerCert(L"CN=" + listenerCn);

        SecuritySettings securitySettings;
        if (securityProvider == SecurityProvider::Ssl)
        {
            securitySettings = TTestUtil::CreateX509SettingsTp(
                listenerCert.Thumbprint()->PrimaryToString(),
                L"", 
                listenerCert.Thumbprint()->PrimaryToString(),
                L"");
        }
        else
        {
            expect(securityProvider == SecurityProvider::Kerberos) << fatal;
            securitySettings = TTestUtil::CreateKerbSettings();
        }

        auto listener = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());

        auto error = listener->SetSecurity(securitySettings);
        expect(error.IsSuccess()) << fatal;

        error = listener->Start();
        expect(error.IsSuccess()) << fatal;

        Endpoint listenEndpoint;
        auto err = TcpTransportUtility::TryParseEndpointString(listener->ListenAddress(), listenEndpoint);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;

        AutoResetEvent testCompleted(false);
        Threadpool::Post([&listenEndpoint, &testCompleted]
        {
#ifdef PLATFORM_UNIX
            auto sd = socket(AF_INET, SOCK_STREAM, 0);
            Invariant(sd >= 0);
            auto connected = connect(sd, listenEndpoint.AsSockAddr, listenEndpoint.AddressLength); 
            Invariant(!connected);

            char buf[1024]; 
            while(read(sd, buf, sizeof(buf)) > 0);
#else
            SOCKET socket = WSASocket(AF_INET, SOCK_STREAM, IPPROTO_TCP, nullptr, 0, 0);
            expect(!(socket == INVALID_SOCKET)) << fatal;

            Trace.WriteInfo(TraceType, "connecting");
            int connected = WSAConnect(socket, listenEndpoint.AsSockAddr, listenEndpoint.AddressLength, nullptr, nullptr, nullptr, nullptr);
            Trace.WriteInfo(TraceType, "connected: {0}", ::WSAGetLastError());
            expect(!(connected == SOCKET_ERROR)) << fatal;

            char receiveBuffer[1];
            WSABUF wsaBuffer = {sizeof(receiveBuffer), receiveBuffer};
            ULONG bytesReceived;

            // In order to cause negotation timeout, do not send any data, just keep reading to detect connection break.
            for(;;)
            {
                DWORD flags = MSG_PARTIAL;
                Trace.WriteInfo(TraceType, "receiving");
                if (WSARecv(socket, &wsaBuffer, 1, &bytesReceived, &flags, nullptr, nullptr) != 0)
                {
                    Trace.WriteInfo(TraceType, "received failed: {0}", ::WSAGetLastError());
                    break;
                }

                Trace.WriteInfo(TraceType, "received {0} bytes", bytesReceived);
                if (bytesReceived == 0)
                {
                    Trace.WriteInfo(TraceType, "receive reached end of stream");
                    break;
                }
            }
#endif

            testCompleted.Set();
        });

        expect(testCompleted.WaitOne(TransportConfig::GetConfig().ConnectionOpenTimeout + TimeSpan::FromSeconds(60))) << fatal;
    }

    void SecureTransportTests::X509CertIssuerMatchTest(std::wstring const & issuers, bool shouldPass)
    {
        auto server = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());
        SecuritySettings serverSecurity = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"WinFabric-Test-SAN1-Bob",
            issuers);

        expect(server->SetSecurity(serverSecurity).IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetListenAddress();
        TTestUtil::SetMessageHandler(
            server,
            testAction,
            [&messageReceived](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[server] got a message {0} from {1}", message->MessageId, st->Address());
                messageReceived.Set();
            });

        expect(server->Start().IsSuccess()) << fatal;

        auto client = DatagramTransportFactory::CreateTcpClient();
        SecuritySettings clientSecurity = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Bob",
            L"WinFabric-Test-SAN1-Alice",
            issuers);

        expect(client->SetSecurity(clientSecurity).IsSuccess()) << fatal;
        expect(client->Start().IsSuccess()) << fatal;


        auto msg(std::make_unique<Message>());
        msg->Headers.Add(ActionHeader(testAction));
        msg->Headers.Add(MessageIdHeader());

        ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress());
        expect(target) << fatal;

        client->SendOneWay(target, std::move(msg));
        if (shouldPass)
        {
            expect(messageReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        }
        else
        {
            expect(!(messageReceived.WaitOne(TimeSpan::FromSeconds(1)))) << fatal;
        }
    }

    void SecureTransportTests::BasicTestWin(
        SecurityProvider::Enum provider,
        std::wstring const & senderAddress,
        std::wstring const & receiverAddress,
        ProtectionLevel::Enum protectionLevel)
    {
        expect((provider == SecurityProvider::Negotiate) || (provider == SecurityProvider::Kerberos)) << fatal;

        SecuritySettings securitySettings;
        securitySettings.Test_SetRawValues(provider, protectionLevel);

        SecurityTest(senderAddress, securitySettings, receiverAddress, securitySettings);
    }

    void SecureTransportTests::X509ManyMessage_SelfSigned(
        std::wstring const & senderAddress,
        std::wstring const & receiverAddress)
    {
        const std::wstring senderCn = L"sender.test.com";
        const std::wstring receiverCn = L"receiver.test.com";
        InstallTestCertInScope senderCert(L"CN=" + senderCn);
        InstallTestCertInScope receiverCert(L"CN=" + receiverCn);

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            senderCert.Thumbprint()->PrimaryToString(),
            L"",
            receiverCert.Thumbprint()->PrimaryToString(),
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            receiverCert.Thumbprint()->PrimaryToString(),
            L"",
            senderCert.Thumbprint()->PrimaryToString(),
            L"");

        ManyMessageTest(senderAddress, senderSecSettings, receiverAddress, receiverSecSettings);
    }

    void SecureTransportTests::X509ManySmallMessage_SelfSigned(
        std::wstring const & senderAddress,
        std::wstring const & receiverAddress)
    {
        const std::wstring senderCn = L"sender.test.com";
        const std::wstring receiverCn = L"receiver.test.com";
        InstallTestCertInScope senderCert(L"CN=" + senderCn);
        InstallTestCertInScope receiverCert(L"CN=" + receiverCn);

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            senderCert.Thumbprint()->PrimaryToString(),
            L"",
            receiverCert.Thumbprint()->PrimaryToString(),
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            receiverCert.Thumbprint()->PrimaryToString(),
            L"",
            senderCert.Thumbprint()->PrimaryToString(),
            L"");

        ManySmallMessageTest(senderAddress, senderSecSettings, receiverAddress, receiverSecSettings);
    }

    void SecureTransportTests::X509Test_SelfSigned(
        std::wstring const & senderAddress,
        std::wstring const & receiverAddress)
    {
        const std::wstring senderCn = L"sender.test.com";
        const std::wstring receiverCn = L"receiver.test.com";
        InstallTestCertInScope senderCert(L"CN=" + senderCn);
        InstallTestCertInScope receiverCert(L"CN=" + receiverCn);

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            senderCert.Thumbprint()->PrimaryToString(),
            L"", 
            receiverCert.Thumbprint()->PrimaryToString(),
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            receiverCert.Thumbprint()->PrimaryToString(),
            L"",
            senderCert.Thumbprint()->PrimaryToString(),
            L"");

        SecurityTest(senderAddress, senderSecSettings, receiverAddress, receiverSecSettings);
    }

    void SecureTransportTests::SecurityTest(
        std::wstring const & senderAddress,
        SecuritySettings const & senderSecSettings,
        std::wstring const & receiverAddress,
        SecuritySettings const & receiverSecSettings,
        bool failureExpected)
    {
        auto sender = DatagramTransportFactory::CreateTcp(senderAddress);
        auto receiver = DatagramTransportFactory::CreateTcp(receiverAddress);

        expect(sender->SetSecurity(senderSecSettings).IsSuccess()) << fatal;
        expect(receiver->SetSecurity(receiverSecSettings).IsSuccess()) << fatal;

        AutoResetEvent replyReceived;

        std::wstring requestAction = L"action... oh yeah!";

        // Make sure message body span more than one chunk on the incoming side
        std::wstring requestBodyString;
        std::size_t targetMessageBodySize = 2 * TransportConfig::GetConfig().SslReceiveChunkSize + 1;
        while((requestBodyString.size() * sizeof(wchar_t)) < targetMessageBodySize)
        {
            requestBodyString += L"Message ";
        }
        requestBodyString += L"oh yeah";

        TcpTestMessage requestBody(requestBodyString);
        MessageIdHeader requestIdHeader;

        std::wstring replyAction = L"reply action... oh yeah!";
        TcpTestMessage replyBody(L"Reply message message message message oh yeah");
        MessageIdHeader replyIdHeader;

        TTestUtil::SetMessageHandler(
            sender,
            replyAction,
            [&replyReceived, replyAction, replyBody, &replyIdHeader](MessageUPtr & message, ISendTarget::SPtr const &) -> void
            {
                Trace.WriteInfo(TraceType, "[sender] got a message");

                expect(replyAction == message->Action) << fatal;

                TcpTestMessage body;
                expect(message->GetBody(body)) << fatal;

                expect(replyAction == message->Action) << fatal;
                expect(replyBody.message_ == body.message_) << fatal;
                expect(replyIdHeader.MessageId == message->MessageId) << fatal;

                replyReceived.Set();
            });

        expect(sender->Start().IsSuccess()) << fatal;

        AutoResetEvent messageReceived;
        TTestUtil::SetMessageHandler(
            receiver,
            requestAction,
            [receiver, sender, &messageReceived, requestAction, requestBody, replyAction, replyBody, &requestIdHeader, &replyIdHeader](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", sender->ListenAddress(), st->Address());

                expect(sender->ListenAddress() == st->Address()) << fatal;

                TcpTestMessage body;
                expect(message->GetBody(body)) << fatal;

                expect(requestAction == message->Action) << fatal;
                expect(requestBody.message_ == body.message_) << fatal;
                expect(requestIdHeader.MessageId == message->MessageId) << fatal;

                messageReceived.Set();

                auto reply = std::make_unique<Message>(replyBody);
                reply->Headers.Add(ActionHeader(replyAction));
                reply->Headers.Add(replyIdHeader);

                // ping back
                receiver->SendOneWay(st, std::move(reply));

                sender->Stop();
                receiver->Stop();
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        std::wstring localListenerIdentity = TransportSecurity().LocalWindowsIdentity();
        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress(), L"", localListenerIdentity);
        expect(target) << fatal;

        auto oneway = std::make_unique<Message>(requestBody);
        oneway->Headers.Add(ActionHeader(requestAction));
        oneway->Headers.Add(requestIdHeader);

        Trace.WriteInfo(TraceType, "sending message ...");
        sender->SendOneWay(target, std::move(oneway));

        auto waitTime = failureExpected ? TimeSpan::FromSeconds(1) : TimeSpan::FromSeconds(30);
        Trace.WriteInfo(TraceType, "wait for receiver to get the message");
        bool receivedMessageOne = messageReceived.WaitOne(waitTime);
        expect(receivedMessageOne == !failureExpected) << fatal;

        Trace.WriteInfo(TraceType, "wait for sender to get a reply");
        bool receivedReplyOne = replyReceived.WaitOne(waitTime);
        expect(receivedReplyOne == !failureExpected) << fatal;

        sender->Stop();
        receiver->Stop();
    }

    void SecureTransportTests::ManyMessageTest(
        std::wstring const & senderAddress,
        SecuritySettings const & senderSecSettings,
        std::wstring const & receiverAddress,
        SecuritySettings const & receiverSecSettings)
    {
        auto saved = SecurityConfig::GetConfig().WindowsSecurityMaxEncryptSize;
        SecurityConfig::GetConfig().WindowsSecurityMaxEncryptSize = TransportConfig::GetConfig().SslReceiveChunkSize;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().WindowsSecurityMaxEncryptSize = saved; });

        auto sender = DatagramTransportFactory::CreateTcp(senderAddress);
        auto receiver = DatagramTransportFactory::CreateTcp(receiverAddress);

        expect(sender->SetSecurity(senderSecSettings).IsSuccess()) << fatal;
        expect(receiver->SetSecurity(receiverSecSettings).IsSuccess()) << fatal;

        AutoResetEvent replyReceived;
        auto action = TTestUtil::GetGuidAction();
        static const int replyBodySize = 0;

        TTestUtil::SetMessageHandler(
            sender,
            action,
            [&replyReceived, action](MessageUPtr & message, ISendTarget::SPtr const &) -> void
            {
                Trace.WriteInfo(TraceType, "[sender] got a message");

                expect(action == message->Action) << fatal;

                TestMessageBody replyBody;
                expect(message->GetBody(replyBody)) << fatal;

                expect(replyBody.Verify()) << fatal;
                Trace.WriteInfo(TraceType, "replyBody.size() = {0}, replyBodySize = {1}", replyBody.size(), replyBodySize);
                expect(replyBody.size() == replyBodySize) << fatal;

                replyReceived.Set();
            });

        expect(sender->Start().IsSuccess()) << fatal;

        auto wsme = SecurityConfig::GetConfig().WindowsSecurityMaxEncryptSize;
        auto bb0 = std::make_shared<ByteBuffer>(1024);
        auto bb1 = std::make_shared<ByteBuffer>(wsme + 1024);
        auto bb2 = std::make_shared<ByteBuffer>(wsme * 3 + 1024);
        auto bb3 = std::make_shared<ByteBuffer>(wsme * 5 + 1024);
        auto bb4 = std::make_shared<ByteBuffer>(wsme * 7 + 1024);
        auto bb5 = std::make_shared<ByteBuffer>(wsme * 8);

        std::vector<const_buffer> bufferList = {
            const_buffer(bb0->data(), bb0->size()),
            const_buffer(bb1->data(), bb1->size()),
            const_buffer(bb2->data(), bb2->size()),
            const_buffer(bb3->data(), bb3->size()),
            const_buffer(bb4->data(), bb4->size()),
            const_buffer(bb5->data(), bb5->size()) };

        auto msgWithLargeBufferChunk = std::make_unique<Message>(
            bufferList,
            [bb0, bb1, bb2, bb3, bb4, bb5](std::vector<Common::const_buffer> const &, void*) {},
            nullptr);

        msgWithLargeBufferChunk->Headers.Add(ActionHeader(action));
        msgWithLargeBufferChunk->Headers.Add(MessageIdHeader());

        const unsigned int largeMessageSize = msgWithLargeBufferChunk->SerializedSize();

        static const int requestTotal = 37;
        static const unsigned int maxRequestSize = TransportConfig::GetConfig().SslReceiveChunkSize * 5;

        atomic_uint64 receiveCount(0);
        AutoResetEvent messageReceived;
        TTestUtil::SetMessageHandler(
            receiver,
            action,
            [receiver, sender, &receiveCount, &messageReceived, action, largeMessageSize](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[receiver] got a message {0} {1}", sender->ListenAddress(), st->Address());

                expect(sender->ListenAddress() == st->Address()) << fatal;
                expect(action == message->Action) << fatal;

                auto seq = ++receiveCount;
                if (seq <= requestTotal)
                {
                    TestMessageBody body;
                    expect(message->GetBody(body)) << fatal;

                    auto requestBodySize = maxRequestSize * seq / requestTotal + seq;
                    Trace.WriteInfo(TraceType, "body.size() = {0}, requestBodySize = {1}", body.size(), requestBodySize);
                    expect(body.size() == requestBodySize) << fatal;
                    expect(body.Verify()) << fatal;
                }
                else
                {
                    auto incomingSize = message->SerializedSize();
                    auto expectedSize = largeMessageSize;
                    auto incomingBodySize = message->SerializedBodySize();
                    auto incomingHeaderSize = message->SerializedHeaderSize();
                    Trace.WriteInfo(
                        TraceType,
                        "incomingSize = {0}, expectedSize = {1}, incomingBodySize = {2}, incomingHeaderSize = {3}",
                        incomingSize, expectedSize, incomingBodySize, incomingHeaderSize);

                    expect(incomingSize == expectedSize) << fatal;
                    messageReceived.Set();

                    auto reply = std::make_unique<Message>(TestMessageBody(replyBodySize));
                    reply->Headers.Add(ActionHeader(action));
                    reply->Headers.Add(MessageIdHeader());

                    // ping back
                    receiver->SendOneWay(st, std::move(reply));
                }
            });

        expect(receiver->Start().IsSuccess()) << fatal;

        std::wstring localListenerIdentity = TransportSecurity().LocalWindowsIdentity();
        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress(), L"", localListenerIdentity);
        expect(target) << fatal;

        // Make sure message body span more than one chunk on the incoming side
        for (int i = 1; i <= requestTotal; ++i)
        {
            TestMessageBody requestBody(maxRequestSize * i / requestTotal + i);

            auto oneway = std::make_unique<Message>(requestBody);
            oneway->Headers.Add(ActionHeader(action));
            oneway->Headers.Add(MessageIdHeader());

            Trace.WriteInfo(TraceType, "sending message {0} ...");
            sender->SendOneWay(target, std::move(oneway));
            std::this_thread::yield();
        }

        // send message with large chunks to test that SecurityContextWin properly breaks up large buffer chunks to fit when framing protection is enabled
        Trace.WriteInfo(TraceType, "sending msgWithLargeBufferChunk");
        sender->SendOneWay(target, std::move(msgWithLargeBufferChunk));

        auto waitTime = TimeSpan::FromSeconds(60);
        Trace.WriteInfo(TraceType, "wait for receiver to get the message");
        bool receivedMessageOne = messageReceived.WaitOne(waitTime);
        expect(receivedMessageOne == true) << fatal;

        Trace.WriteInfo(TraceType, "wait for sender to get a reply");
        bool receivedReplyOne = replyReceived.WaitOne(waitTime);
        expect(receivedReplyOne == true) << fatal;

        sender->Stop();
        receiver->Stop();
    }

    void SecureTransportTests::ManySmallMessageTest(
        std::wstring const & senderAddress,
        SecuritySettings const & senderSecSettings,
        std::wstring const & receiverAddress,
        SecuritySettings const & receiverSecSettings)
    {
        auto node1 = DatagramTransportFactory::CreateTcp(senderAddress);
        auto node2 = DatagramTransportFactory::CreateTcp(receiverAddress);

        expect(node1->SetSecurity(senderSecSettings).IsSuccess()) << fatal;
        expect(node2->SetSecurity(receiverSecSettings).IsSuccess()) << fatal;

        AutoResetEvent node1ReceivedAll(false);
        auto action = TTestUtil::GetGuidAction();
        atomic_uint64 node1ReceiveCount(0);
        static const int messageToSend = 3000;

        TTestUtil::SetMessageHandler(
            node1,
            action,
            [&node1ReceivedAll, &node1ReceiveCount, action](MessageUPtr & message, ISendTarget::SPtr const &) -> void
            {
                Trace.WriteInfo(TraceType, "[node1] got a message");
                expect(action == message->Action) << fatal;
                auto count = ++node1ReceiveCount;
                if (count == messageToSend)
                {
                    node1ReceivedAll.Set();
                }
            });

        expect(node1->Start().IsSuccess()) << fatal;

        static const int requestBodySize = 128;
        static const int maxMessageSize = TransportConfig::GetConfig().SslReceiveChunkSize * 5;
        atomic_uint64 node2ReceiveCount(0);
        AutoResetEvent node2ReceivedAll;
        TTestUtil::SetMessageHandler(
            node2,
            action,
            [node2, node1, &node2ReceiveCount, &node2ReceivedAll, action](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "[node2] got a message {0} {1}", node1->ListenAddress(), st->Address());

                expect(node1->ListenAddress() == st->Address()) << fatal;

                TestMessageBody body;
                expect(message->GetBody(body)) << fatal;

                expect(action == message->Action) << fatal;
                Trace.WriteInfo(TraceType, "body.size() = {0}, requestBodySize = {1}", body.size(), requestBodySize);
                expect(body.size() == requestBodySize) << fatal;
                expect(body.Verify()) << fatal;

                if (++node2ReceiveCount == messageToSend)
                {
                    node2ReceivedAll.Set();
                }
            });

        expect(node2->Start().IsSuccess()) << fatal;

        std::wstring localListenerIdentity = TransportSecurity().LocalWindowsIdentity();

        Threadpool::Post([&]
        {
            ISendTarget::SPtr target = node1->ResolveTarget(node2->ListenAddress(), L"", localListenerIdentity);
            expect(target) << fatal;

            for (int i = 1; i <= messageToSend; ++i)
            {
                TestMessageBody requestBody(requestBodySize);

                auto oneway = std::make_unique<Message>(requestBody);
                oneway->Headers.Add(ActionHeader(action));
                oneway->Headers.Add(MessageIdHeader());

                Trace.WriteInfo(TraceType, "node1 sending message {0} ...");
                node1->SendOneWay(target, std::move(oneway));
            }
        });

        std::this_thread::sleep_for(std::chrono::seconds(3)); // try to avoid duplicate connections between node1 and node2

        Threadpool::Post([&]
        {
            ISendTarget::SPtr target = node2->ResolveTarget(node1->ListenAddress(), L"", localListenerIdentity);
            expect(target) << fatal;

            for (int i = 1; i <= messageToSend; ++i)
            {
                auto oneway = std::make_unique<Message>();
                oneway->Headers.Add(ActionHeader(action));
                oneway->Headers.Add(MessageIdHeader());

                Trace.WriteInfo(TraceType, "node2 sending message {0} ...");
                node2->SendOneWay(target, std::move(oneway));
            }
        });

        auto waitTime = TimeSpan::FromSeconds(60);
        Trace.WriteInfo(TraceType, "wait for node2 to get all messages");
        expect(node2ReceivedAll.WaitOne(waitTime)) << fatal;
        Trace.WriteInfo(TraceType, "node2 received {0} messages", node2ReceiveCount.load());

        Trace.WriteInfo(TraceType, "wait for node1 to get all messages");
        expect(node1ReceivedAll.WaitOne(waitTime)) << fatal;
        Trace.WriteInfo(TraceType, "node1 received {0} messages", node1ReceiveCount.load());

        node1->Stop();
        node2->Stop();
    }

#ifndef PLATFORM_UNIX

    void SecureTransportTests::FramingProtectionEnabled_Negotiate_ByConfig(ProtectionLevel::Enum protectionLevel)
    {
        SecurityConfig & securityConfig = SecurityConfig::GetConfig();
        auto saved = securityConfig.FramingProtectionEnabled;
        securityConfig.FramingProtectionEnabled = true;
        KFinally([&]
        {
            securityConfig.FramingProtectionEnabled = saved;
        });

        BasicTestWin(
            SecurityProvider::Negotiate,
            L"127.0.0.1:0",
            L"127.0.0.1:0",
            protectionLevel);
    }

#endif

    void SecureTransportTests::ClaimAuthTestClientSend(
        std::wstring const & receiverAddress,
        std::wstring const & clientClaims,
        bool expectFailure,
        bool clientIsAdmin,
        std::wstring const clientCertFindValue,
        Common::SecurityConfig::IssuerStoreKeyValueMap clientIssuerStore)
    {
        Trace.WriteInfo(TraceType, "ClaimAuthTestClientSend({0})", clientClaims);

        SecuritySettings clientSecurity;
        if (!clientClaims.empty())
        {
            auto error = SecuritySettings::CreateClaimTokenClient(clientClaims, L"", L"WinFabric-Test-SAN1-Alice", L"", wformatString(ProtectionLevel::EncryptAndSign), clientSecurity);
            expect(error.IsSuccess()) << fatal;
        }
        else
        {
            clientSecurity = TTestUtil::CreateX509Settings(
                clientCertFindValue,
                L"WinFabric-Test-SAN1-Alice",
                clientIssuerStore);
        }

        Trace.WriteInfo(TraceType, "client security settings = {0}, expectFailure = {1}, cilentIsAdmin = {2}", clientSecurity, expectFailure, clientIsAdmin);

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->SetSecurity(clientSecurity).IsSuccess()) << fatal;

        auto request(std::make_unique<Message>());
        request->Headers.Add(MessageIdHeader());

        AutoResetEvent replyReceived;
        MessageId requestId = request->MessageId;
        sender->SetMessageHandler([&replyReceived, &requestId, clientIsAdmin](MessageUPtr & reply, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got reply {0} from {1}", reply->TraceId(), st->Address());
            expect(reply->RelatesTo == requestId) << fatal;
            ClientIsAdmin clientIsAdminFromServer = false;
            expect(reply->GetBody(clientIsAdminFromServer)) << fatal;
            expect(clientIsAdminFromServer.IsAdmin == clientIsAdmin) << fatal;
            replyReceived.Set();
        });

        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiverAddress);
        expect(target) << fatal;

        sender->SendOneWay(target, std::move(request));
        if (expectFailure)
        {
            expect(!(replyReceived.WaitOne(TimeSpan::FromSeconds(1)))) << fatal;
        }
        else
        {
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        }
    }

    void SecureTransportTests::ClaimAuthTestClientSend2(
        std::wstring const & receiverAddress,
        std::wstring const & svrCertThumbprint,
        std::wstring const & clientClaims,
        bool expectFailure,
        bool clientIsAdmin,
        std::wstring const clientCertFindValue)
    {
        Trace.WriteInfo(TraceType, "ClaimAuthTestClientSend({0})", clientClaims);

        SecuritySettings clientSecurity;
        if (!clientClaims.empty())
        {
            auto error = SecuritySettings::CreateClaimTokenClient(clientClaims, svrCertThumbprint, L"", L"", wformatString(ProtectionLevel::EncryptAndSign), clientSecurity);
            expect(error.IsSuccess()) << fatal;
        }
        else
        {
            clientSecurity = TTestUtil::CreateX509SettingsTp(
                clientCertFindValue,
                L"",
                svrCertThumbprint,
                L"");
        }

        Trace.WriteInfo(TraceType, "client security settings = {0}, expectFailure = {1}, cilentIsAdmin = {2}", clientSecurity, expectFailure, clientIsAdmin);

        auto sender = DatagramTransportFactory::CreateTcpClient();
        expect(sender->SetSecurity(clientSecurity).IsSuccess()) << fatal;

        auto request(std::make_unique<Message>());
        request->Headers.Add(MessageIdHeader());

        AutoResetEvent replyReceived;
        MessageId requestId = request->MessageId;
        sender->SetMessageHandler([&replyReceived, &requestId, clientIsAdmin](MessageUPtr & reply, ISendTarget::SPtr const & st) -> void
        {
            Trace.WriteInfo(TraceType, "[sender] got reply {0} from {1}", reply->TraceId(), st->Address());
            expect(reply->RelatesTo == requestId) << fatal;
            ClientIsAdmin clientIsAdminFromServer = false;
            expect(reply->GetBody(clientIsAdminFromServer)) << fatal;
            expect(clientIsAdminFromServer.IsAdmin == clientIsAdmin) << fatal;
            replyReceived.Set();
        });

        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiverAddress);
        expect(target) << fatal;

        sender->SendOneWay(target, std::move(request));
        if (expectFailure)
        {
            expect(!(replyReceived.WaitOne(TimeSpan::FromSeconds(1)))) << fatal;
        }
        else
        {
            expect(replyReceived.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        }
    }

    namespace X509Compatibility
    {
        namespace
        {
            const auto certToLoad = L"*.eastus.cloudapp.azure.com";
            const auto server = L"server.eastus.cloudapp.azure.com";
            const auto client = L"client.eastus.cloudapp.azure.com";
            const auto svrAddressEnv = L"X509CompatibilitySvrAddress";

            const auto msgAction = L"X509CompatibilityTest";
            constexpr int replyBodySize = 0;
            constexpr int maxMessageSizeFactor = 5;
            constexpr int requestTotal = 37;

            void StartClient()
            {
                SecurityConfig::X509NameMap serverMap;
                serverMap.Add(server);

                SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
                    certToLoad,
                    serverMap);

                auto svrAddress = Environment::GetEnvironmentVariableW(svrAddressEnv);

                auto sender = DatagramTransportFactory::CreateTcpClient();

                expect(sender->SetSecurity(senderSecSettings).IsSuccess()) << fatal;

                AutoResetEvent replyReceived;

                TTestUtil::SetMessageHandler(
                    sender,
                    msgAction,
                    [&replyReceived](MessageUPtr & message, ISendTarget::SPtr const &) -> void
                {
                    Trace.WriteInfo(TraceType, "[sender] got a message");

                    TestMessageBody replyBody;
                    expect(message->GetBody(replyBody)) << fatal;

                    expect(msgAction == message->Action) << fatal;
                    expect(replyBody.Verify()) << fatal;
                    Trace.WriteInfo(TraceType, "replyBody.size() = {0}, replyBodySize = {1}", replyBody.size(), replyBodySize);
                    expect(replyBody.size() == replyBodySize) << fatal;

                    replyReceived.Set();
                });

                expect(sender->Start().IsSuccess()) << fatal;

                ISendTarget::SPtr target = sender->ResolveTarget(svrAddress);
                expect(target) << fatal;

                // Make sure message body span more than one chunk on the incoming side
                const int maxMessageSize = TransportConfig::GetConfig().SslReceiveChunkSize * maxMessageSizeFactor;
                for (int i = 1; i <= requestTotal; ++i)
                {
                    TestMessageBody requestBody(maxMessageSize * i / requestTotal + i);

                    auto oneway = std::make_unique<Message>(requestBody);
                    oneway->Headers.Add(ActionHeader(msgAction));
                    oneway->Headers.Add(MessageIdHeader());

                    Trace.WriteInfo(TraceType, "sending message {0} ...");
                    sender->SendOneWay(target, std::move(oneway));
                    std::this_thread::yield();
                }

                auto waitTime = TimeSpan::FromSeconds(60);
                Trace.WriteInfo(TraceType, "wait for a reply");
                bool receivedReplyOne = replyReceived.WaitOne(waitTime);
                expect(receivedReplyOne == true) << fatal;

                sender->Stop();
            }

            void StartServer()
            {
                SecurityConfig::X509NameMap clientMap;
                clientMap.Add(client);

                SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
                    certToLoad,
                    clientMap);

                Endpoint svrEndpoint;
                auto err = TcpTransportUtility::GetFirstLocalAddress(svrEndpoint, ResolveOptions::IPv4);
                expect(err.IsSuccess()) << fatal;

                auto receiver = DatagramTransportFactory::CreateTcp(svrEndpoint.ToString());

                expect(receiver->SetSecurity(receiverSecSettings).IsSuccess()) << fatal;

                atomic_uint64 receiveCount(0);
                AutoResetEvent allRequestsReceived;
                static const int maxMessageSize = TransportConfig::GetConfig().SslReceiveChunkSize * maxMessageSizeFactor;
                TTestUtil::SetMessageHandler(
                    receiver,
                    msgAction,
                    [receiver, &receiveCount, &allRequestsReceived](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
                {
                    Trace.WriteInfo(TraceType, "[receiver] got a message {0}", st->Address());

                    TestMessageBody body;
                    expect(message->GetBody(body)) << fatal;

                    expect(msgAction == message->Action) << fatal;
                    auto seq = receiveCount.load() + 1;
                    auto requestBodySize = maxMessageSize * seq / requestTotal + seq;
                    Trace.WriteInfo(TraceType, "body.size() = {0}, requestBodySize = {1}", body.size(), requestBodySize);
                    expect(body.size() == requestBodySize) << fatal;
                    expect(body.Verify()) << fatal;

                    if (++receiveCount == requestTotal)
                    {
                        auto reply = std::make_unique<Message>(TestMessageBody(replyBodySize));
                        reply->Headers.Add(ActionHeader(msgAction));
                        reply->Headers.Add(MessageIdHeader());

                        // ping back
                        receiver->SendOneWay(st, std::move(reply));

                        allRequestsReceived.Set();
                    }
                });

                expect(receiver->Start().IsSuccess()) << fatal;

                std::cout << "server started listening on " << StringUtility::Utf16ToUtf8(receiver->ListenAddress()) << std::endl;

#ifdef PLATFORM_UNIX
                std::cout << "run the following command to start client on Windows:" << std::endl;
                std::cout << StringUtility::Utf16ToUtf8(wformatString("    set {0}={1} & Transport.Test.exe --run_test=X509Compat/Client", svrAddressEnv, receiver->ListenAddress())) << std::endl;
                std::cout << StringUtility::Utf16ToUtf8(wformatString("    set {0}={1} & Transport.Test.exe --run_test=X509Compat/Client2", svrAddressEnv, receiver->ListenAddress())) << std::endl;
#else
                std::cout << "run the following command to start client on Linux:" << std::endl;
                std::cout << StringUtility::Utf16ToUtf8(wformatString("    {0}={1} ./Transport.Test.exe --run_test=X509Compat/Client", svrAddressEnv, receiver->ListenAddress())) << std::endl;
#endif

                auto waitTime = TimeSpan::FromSeconds(300);
                Trace.WriteInfo(TraceType, "wait for requests");
                bool receivedMessageOne = allRequestsReceived.WaitOne(waitTime);
                expect(receivedMessageOne == true) << fatal;

                std::this_thread::sleep_for(std::chrono::seconds(3)); // ensure reply is sent back

                receiver->Stop();
            }
        }
    }

    // X509Compat tests x509 security compatibility between Linux and Windows
    // To run the tests:
    // 1. copy \\sylvia\share\tools\test.with.ca.signed.certs.tgz to your Linux machine
    // 2. tar xfzv test.with.ca.signed.certs.tgz
    // 3. cd test.with.ca.signed.certs
    // 4. sudo ./install.certs.sh
    // 5. run Server* test case on Windows/Linux and copy X509CompatibilityTest environment variable value from console output
    // 6. on a different platform, set X509CompatibilityTest to value copied in the previous step and run Client* test case
    // NOTE: *FramingProtectionEnabled cases are only available on Windows, as framing protection is always enabled on Linux
    namespace X509Compat
    {
    struct Cases : SecureTransportTests
    {
        void Client();
        void Server();
        void Server2();
        void Client2();
    };

    void Cases::Client()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        X509Compatibility::StartClient();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::Server()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        X509Compatibility::StartServer();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifndef PLATFORM_UNIX

    void Cases::Server2() //FramingProtectionEnabled
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecurityConfig & securityConfig = SecurityConfig::GetConfig();
        auto saved = securityConfig.FramingProtectionEnabled;
        securityConfig.FramingProtectionEnabled = true;
        KFinally([&]
        {
            securityConfig.FramingProtectionEnabled = saved;
        });

        X509Compatibility::StartServer();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::Client2() //FramingProtectionEnabled
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecurityConfig & securityConfig = SecurityConfig::GetConfig();
        auto saved = securityConfig.FramingProtectionEnabled;
        securityConfig.FramingProtectionEnabled = true;
        KFinally([&]
        {
            securityConfig.FramingProtectionEnabled = saved;
        });

        X509Compatibility::StartClient();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    static const boost::ut::suite<"X509Compat"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
        boost::ut::tag("manual") / "X509Compat/Client"_test = [] { Cases().Client(); };
        boost::ut::tag("manual") / "X509Compat/Server"_test = [] { Cases().Server(); };
#ifndef PLATFORM_UNIX
        boost::ut::tag("manual") / "X509Compat/Server2"_test = [] { Cases().Server2(); };
        boost::ut::tag("manual") / "X509Compat/Client2"_test = [] { Cases().Client2(); };
#endif
    };
    }

    void SecureTransportTests::ClientServerMessageSizeLimitTest_WithoutClientRole(
        bool disableIncomingMessageSizeLimitOnClient,
        bool disableOutgoingMessageSizeLimitOnServer)
    {
        const std::wstring clientCn = L"client.test.com";
        const std::wstring serverCn = L"server.test.com";
        InstallTestCertInScope clientCert(L"CN=" + clientCn);
        InstallTestCertInScope serverCert(L"CN=" + serverCn);

        auto clientSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCert.Thumbprint()->PrimaryToString(),
            L"",
            serverCert.Thumbprint()->PrimaryToString(),
            L"");

        auto serverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCert.Thumbprint()->PrimaryToString(),
            L"",
            clientCert.Thumbprint()->PrimaryToString(),
            L"");

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        Assert::DisableTestAssertInThisScope disableTestAssertInThisScope;

        auto client = DatagramTransportFactory::CreateTcpClient();
        auto server = DatagramTransportFactory::CreateTcp(TTestUtil::GetListenAddress());

        expect(client->SetSecurity(clientSecSettings).IsSuccess()) << fatal;
        expect(server->SetSecurity(serverSecSettings).IsSuccess()) << fatal;

        std::uint32_t lowMessageSizeLimit = 1024;
        client->SetMaxOutgoingFrameSize(lowMessageSizeLimit);
        if (!disableIncomingMessageSizeLimitOnClient)
        {
            Trace.WriteInfo(TraceType, "setting incoming message size limit on client side");
            client->SetMaxIncomingFrameSize(lowMessageSizeLimit);
        }

        server->SetMaxIncomingFrameSize(lowMessageSizeLimit);
        if (!disableOutgoingMessageSizeLimitOnServer)
        {
            Trace.WriteInfo(TraceType, "setting outgoing message size limit on server side");
            server->SetMaxOutgoingFrameSize(lowMessageSizeLimit); //Setting or not setting this should not matter, what matters is if incoming message size limit is enabled on client side
        }

        // Make sure message is larger than size limit
        std::wstring requestBodyString;
        while (requestBodyString.size() * sizeof(wchar_t) < TransportSecurity::Test_GetInternalMaxFrameSize(lowMessageSizeLimit))
        {
            requestBodyString += L"Message ";
        }
        requestBodyString += L"oh yeah";

        TcpTestMessage requestBody(requestBodyString);

        AutoResetEvent messageReceived;
        std::wstring testAction = TTestUtil::GetGuidAction();
        ISendTarget::SPtr clientTargetOnServer;
        TTestUtil::SetMessageHandler(
            server,
            testAction,
            [&messageReceived, requestBody, &clientTargetOnServer](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "server got a message from {0}", st->Address());
                clientTargetOnServer = st;

                if (message->Actor != Actor::GenericTestActor)
                {
                    TcpTestMessage body;
                    expect(message->GetBody(body)) << fatal;
                    expect(requestBody.message_ == body.message_) << fatal;
                }

                messageReceived.Set();
            });

        AutoResetEvent clientReceivedMsg(false);
        TTestUtil::SetMessageHandler(
            client,
            testAction,
            [&clientReceivedMsg, &requestBody](MessageUPtr & message, ISendTarget::SPtr const & st) -> void
            {
                Trace.WriteInfo(TraceType, "client got a message from {0}", st->Address());

                TcpTestMessage body;
                expect(message->GetBody(body)) << fatal;
                expect(requestBody.message_ == body.message_) << fatal;

                clientReceivedMsg.Set();
            });

        expect(client->Start().IsSuccess()) << fatal;

        auto maxFrameSize = server->Security()->MaxIncomingFrameSize();
        expect(maxFrameSize > lowMessageSizeLimit) << fatal; // Due to safety margin added inside transport
        expect(maxFrameSize == server->Security()->MaxIncomingFrameSize()) << fatal; // Verification for RDBug 3130417

        expect(server->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = client->ResolveTarget(server->ListenAddress(), L"");
        expect(target) << fatal;

        auto ping = std::make_unique<Message>();
        ping->Headers.Add(ActionHeader(testAction));
        ping->Headers.Add(ActorHeader(Actor::GenericTestActor));
        ping->Headers.Add(MessageIdHeader());
        Trace.WriteInfo(
            TraceType,
            "sending ping {0} to trigger security negotiaion, dropping on sending side is only enabled after security negotiation is completed",
            ping->TraceId());
        auto error = client->SendOneWay(target, std::move(ping));
        expect(error.IsSuccess()) << fatal;
        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
        //no need to wait for ping reply to be recevied by clients. Without client role enabled, all clients
        //are admin clients, oversized outgoing messages from admin clients should not be dropped either before
        //or after the connection is confirmed

        auto oneway = std::make_unique<Message>(requestBody);
        oneway->Headers.Add(ActionHeader(testAction));
        oneway->Headers.Add(MessageIdHeader());

        error = client->SendOneWay(target, std::move(oneway));
        Trace.WriteInfo(TraceType, "Message will not be dropped. When client role is not enabled, all clients are admin clients, for which both sending and receiving side message size checkings are disabled");
        expect(error.IsSuccess()) << fatal;
        expect(messageReceived.WaitOne(TimeSpan::FromSeconds(10))) << fatal;

        auto largeMessageFromServerToClient = std::make_unique<Message>(requestBody);
        largeMessageFromServerToClient->Headers.Add(ActionHeader(testAction));
        largeMessageFromServerToClient->Headers.Add(MessageIdHeader());
        error = server->SendOneWay(clientTargetOnServer, std::move(largeMessageFromServerToClient));
        Trace.WriteInfo(TraceType, "server send returned {0}", error);

        if (disableIncomingMessageSizeLimitOnClient)
        {
            expect(error.IsSuccess()) << fatal;
            expect(clientReceivedMsg.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
        }
        else
        {
            Trace.WriteInfo(TraceType, "server side outoging message size limit: {0}/0x{0:x}, should have been adjusted according to client limits");
            expect(clientTargetOnServer->MaxOutgoingMessageSize() == TransportSecurity::Test_GetInternalMaxFrameSize(lowMessageSizeLimit)) << fatal;
            expect(!(error.IsSuccess())) << fatal;
            expect(!(clientReceivedMsg.WaitOne(TimeSpan::FromMilliseconds(100)))) << fatal;
        }

        client->Stop();
        server->Stop();
    }

#ifdef PLATFORM_UNIX

    // To run x509 tests with CA signed certs:
    // 1. copy \\sylvia\share\tools\test.with.ca.signed.certs.tgz to your Linux machine
    // 2. tar xfzv test.with.ca.signed.certs.tgz
    // 3. cd test.with.ca.signed.certs
    // 4. sudo ./install.certs.sh
    // 5. ${TestFolder}/Transport.Test.exe --run_test=X509_CA_Signed

    namespace X509_CA_Signed
    {
    struct Cases : SecureTransportTests
    {
        void X509TestCASignedCerts1();
        void X509TestCASignedCerts2();
        void X509TestCASignedCerts3_1();
        void X509TestCASignedCerts3_2();
        void X509TestCASignedCerts3_3();
        void X509TestCASignedCerts_revoked();
        void X509TestCASignedCerts_UntrustedRoot();
        void X509TestCASignedCerts_UntrustedRoot2();
    };

    void Cases::X509TestCASignedCerts1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring serverCertThumbprint = L"93CDFEA6416084BF700A49DC656B2778718C65AF";
        std::wstring clientCertThumbprint = L"EDFF522AD07C5E1760E685A4F3AF5C67A4CA96BB";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCertThumbprint,
            L"", 
            serverCertThumbprint+L"?true",
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCertThumbprint,
            L"",
            clientCertThumbprint+L"?true",
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring server = L"server";
        std::wstring client = L"client";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            client,
            L"", 
            server,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            server,
            L"",
            client,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts3_1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test should pass as crl checking is disabled in Transport.Test.exe.cfg" << std::endl;

        std::wstring certToLoad = L"*.eastus.cloudapp.azure.com";
        std::wstring server = L"server.eastus.cloudapp.azure.com";
        std::wstring client = L"client.eastus.cloudapp.azure.com";
        std::wstring issuerCertThumbprint = L"97EFF3028677894BDD4F9AC53F789BEE5DF4AD86";

        SecurityConfig::X509NameMap serverMap;
        serverMap.Add(server, issuerCertThumbprint);

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            certToLoad,
            serverMap);

        SecurityConfig::X509NameMap clientMap;
        clientMap.Add(client, issuerCertThumbprint);

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            certToLoad,
            clientMap);

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts3_2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test should pass as crl retrieval failure is ignored" << std::endl;
        auto savedValue = SecurityConfig::GetConfig().CrlCheckingFlag;
        SecurityConfig::GetConfig().CrlCheckingFlag = 0x40000000;
        auto savedValue2 = SecurityConfig::GetConfig().IgnoreCrlOfflineError;
        SecurityConfig::GetConfig().IgnoreCrlOfflineError = true;
        auto savedValue3 = SecurityConfig::GetConfig().IgnoreSvrCrlOfflineError;
        SecurityConfig::GetConfig().IgnoreSvrCrlOfflineError = true;
        auto restore = Common::OnScopeExit([=]
        {
            SecurityConfig::GetConfig().CrlCheckingFlag = savedValue;
            SecurityConfig::GetConfig().IgnoreCrlOfflineError = savedValue2;
            SecurityConfig::GetConfig().IgnoreSvrCrlOfflineError = savedValue3;
        });

        std::wstring certToLoad = L"*.eastus.cloudapp.azure.com";
        std::wstring server = L"server.eastus.cloudapp.azure.com";
        std::wstring client = L"client.eastus.cloudapp.azure.com";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            certToLoad,
            L"", 
            server,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            certToLoad,
            L"",
            client,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts3_3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "failure expected as crl is not available from Linux machines" << std::endl;
        auto savedValue = SecurityConfig::GetConfig().CrlCheckingFlag;
        SecurityConfig::GetConfig().CrlCheckingFlag = 0x40000000;
        auto restore = Common::OnScopeExit([=]
        {
            SecurityConfig::GetConfig().CrlCheckingFlag = savedValue;
        });

        std::wstring certToLoad = L"*.eastus.cloudapp.azure.com";
        std::wstring server = L"server.eastus.cloudapp.azure.com";
        std::wstring client = L"client.eastus.cloudapp.azure.com";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            certToLoad,
            L"", 
            server,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            certToLoad,
            L"",
            client,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts_revoked()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test with revoked certs, failure expected" << std::endl;

        int savedValue = SecurityConfig::GetConfig().CrlCheckingFlag;
        SecurityConfig::GetConfig().CrlCheckingFlag = 0x40000000;
        auto restore = Common::OnScopeExit([=] { SecurityConfig::GetConfig().CrlCheckingFlag = savedValue; });

        std::wstring server = L"revoked";
        std::wstring client = L"revoked";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            client,
            L"", 
            server,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            server,
            L"",
            client,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts_UntrustedRoot()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test with certs chained to untrusted root, failure expected" << std::endl;

        std::wstring server = L"WinFabric-Test-SAN1-Alice";
        std::wstring client= L"WinFabric-Test-SAN1-Alice";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509Settings(
            client,
            L"", 
            server,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509Settings(
            server,
            L"",
            client,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509TestCASignedCerts_UntrustedRoot2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::cout << "test with certs chained to untrusted root, test should pass since auth is done by cert thumbprint matching" << std::endl;

        std::wstring server = L"WinFabric-Test-SAN1-Alice";
        std::wstring client= L"WinFabric-Test-SAN1-Alice";
        std::wstring serverCertThumbprint = L"7812205A39D22376DAA037F05AEDE3601A7E64BF";
        std::wstring clientCertThumbprint = L"7812205A39D22376DAA037F05AEDE3601A7E64BF";

        SecuritySettings senderSecSettings = TTestUtil::CreateX509SettingsTp(
            clientCertThumbprint,
            L"", 
            serverCertThumbprint,
            L"");

        SecuritySettings receiverSecSettings = TTestUtil::CreateX509SettingsTp(
            serverCertThumbprint,
            L"",
            clientCertThumbprint,
            L"");

        SecurityTest(L"127.0.0.1:0", senderSecSettings, L"127.0.0.1:0", receiverSecSettings);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"X509_CA_Signed"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts1"_test = [] { Cases().X509TestCASignedCerts1(); };
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts2"_test = [] { Cases().X509TestCASignedCerts2(); };
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts3_1"_test = [] { Cases().X509TestCASignedCerts3_1(); };
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts3_2"_test = [] { Cases().X509TestCASignedCerts3_2(); };
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts3_3"_test = [] { Cases().X509TestCASignedCerts3_3(); };
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts_revoked"_test = [] { Cases().X509TestCASignedCerts_revoked(); };
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts_UntrustedRoot"_test = [] { Cases().X509TestCASignedCerts_UntrustedRoot(); };
        boost::ut::tag("manual") / "X509_CA_Signed/X509TestCASignedCerts_UntrustedRoot2"_test = [] { Cases().X509TestCASignedCerts_UntrustedRoot2(); };
    };
    }

#endif

}
