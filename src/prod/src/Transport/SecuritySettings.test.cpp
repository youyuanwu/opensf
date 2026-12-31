// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/NtStatusInterop.h"
#include "TestCommon.h"
#include "Common/CryptoTest.h"

import std;
import boost.ut;
import opensf.fabricruntime.contracts;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.win32.certificates;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

namespace Transport
{
    class SecuritySettingsTest
    {
        // Round trip test with three things that affect extension allocation in public types
    protected:
        void RoundTripTest(
            std::wstring const & certIssuerThumbprints,
            std::wstring const & remoteCertThumbprnits,
            std::wstring const & findValueSecondary,
            X509FindType::Enum findType = X509FindType::FindByThumbprint);

        SecurityTestSetup securityTestSetup_;
    };

    Common::StringLiteral const TraceType("SecuritySettingsSuite");
    namespace SecuritySettingsSuite
    {
    struct Cases : SecuritySettingsTest
    {
        void FindByExtensionTest();
        void RoundTripTest0();
        void RoundTripTest1();
        void RoundTripTest2();
        void RoundTripTest3();
        void RoundTripTest4();
        void RoundTripTest5();
        void RoundTripTest6();
        void RoundTripTest7();
        void RoundTripTest8();
        void RoundTripTest9();
        void ThumprintNullTest();
        void RoundTripTest9_2();
        void RoundTripTest10();
        void RoundTripTest10_2();
        void RoundTripTest10_3();
        void X509NameMapTest();
        void X509NameMapTest2();
        void FromPublicApiTest();
        void FromPublicApiTestWithIssuers();
        void PublicApiTestWithNullThumbprint();
        void FromPublicApiTest2();
        void FromPublicApiTest2WithIssuers();
        void X509NameMapTest_IssuerPinning_PubKeyOrThumbprint();
        void IssuerStoreKeyValueMap_MatchTest();
        void IssuerStoreKeyValueMap_MatchTest2();
        void IssuerStoreKeyValueMap_MatchTest3();
        void IssuerStoreKeyValueMap_MatchTest4();
        void X509FindValueSecondaryTests();
        void SslEqualityTest3();
        void SslEqualityTest2();
        void RoleClaimsTest();
        void RoleClaimsOrListTest();
        void ClaimsEqualityTest();
        void KerbEqualityTest();
        void SslEqualityTest();
        void ClaimsTest();
        void X509NameDuplicate0();
        void X509NameDuplicate1();
        void X509NameDuplicate2();
        void X509NameDuplicate3();
        void X509NameDuplicate4();
    };

    void Cases::FindByExtensionTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        X509FindValue::SPtr findValue;
        std::wstring nameValue = L"TestDnsName.microsoft.com";
        std::wstring findValueString = L"2.5.29.17:3=" + nameValue;
        auto error = X509FindValue::Create(X509FindType::FindByExtension, findValueString, findValue);
        expect(error.IsSuccess()) << fatal;

        CERT_ALT_NAME_ENTRY const & certAltName = *((CERT_ALT_NAME_ENTRY const *)findValue->Value());
        expect(certAltName.dwAltNameChoice == opensf::win32::DnsName) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(certAltName.pwszDNSName, nameValue.c_str())) << fatal;

        std::wstring invalidFindValue = L"2.5.29.17:2=" + nameValue;
        error = X509FindValue::Create(X509FindType::FindByExtension, invalidFindValue, findValue);
        expect(error.IsError(Common::NtStatusInterop::ToErrorCode(opensf::abi::NotSupported).ReadValue())) << fatal;

        std::wstring invalidFindValue2 = L"2.5.29.17=xyz" + nameValue;
        error = X509FindValue::Create(X509FindType::FindByExtension, invalidFindValue2, findValue);
        expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

        std::wstring invalidFindValue3 = L"2.5.29.17:3:xyz" + nameValue;
        error = X509FindValue::Create(X509FindType::FindByExtension, invalidFindValue3, findValue);
        expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

        std::wstring invalidFindValue4 = L"2.5.29.8:3=" + nameValue;
        error = X509FindValue::Create(X509FindType::FindByExtension, invalidFindValue4, findValue);
        expect(error.IsError(Common::NtStatusInterop::ToErrorCode(opensf::abi::NotSupported).ReadValue())) << fatal;

        SecuritySettings secSettings = TTestUtil::CreateX509Settings3(
            findValueString,
            nameValue,
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1");

        expect(secSettings.X509FindValue()->Type() == X509FindType::FindByExtension) << fatal;
        CERT_ALT_NAME_ENTRY const & certAltName2 = *((CERT_ALT_NAME_ENTRY const *)secSettings.X509FindValue()->Value());
        expect(certAltName2.dwAltNameChoice == opensf::win32::DnsName) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(certAltName2.pwszDNSName, nameValue.c_str())) << fatal;

        ScopedHeap heap;
        FABRIC_SECURITY_CREDENTIALS credentails;
        secSettings.ToPublicApi(heap, credentails);
        expect(credentails.Kind == FABRIC_SECURITY_CREDENTIAL_KIND_X509) << fatal;
        FABRIC_X509_CREDENTIALS const & x509Credentials = *((FABRIC_X509_CREDENTIALS const *)credentails.Value);
        expect(x509Credentials.FindType == FABRIC_X509_FIND_TYPE_FINDBYEXTENSION) << fatal;
        CERT_ALT_NAME_ENTRY const & certAltName3 = *((CERT_ALT_NAME_ENTRY const *)x509Credentials.FindValue);
        expect(certAltName3.dwAltNameChoice == opensf::win32::DnsName) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(certAltName3.pwszDNSName, nameValue.c_str())) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest0()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"",
            L"",
            L"");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1",
            L"",
            L"");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f2",
            L"");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f3",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f2",
            L"");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"",
            L"",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f4");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest5()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1",
            L"",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f4");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest6()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f2",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f4");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest7()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f2",
            L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f4");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest8()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        RoundTripTest(L"", L"", L"", X509FindType::FindBySubjectName);
        RoundTripTest(L"", L"", L"CN=NameSecondary", X509FindType::FindBySubjectName);
        RoundTripTest(L"", L"", L"NameSecondary", X509FindType::FindBySubjectName);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest9()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings fromConfig = TTestUtil::CreateX509Settings(
            L"CN=SomeName",
            L"rn1,RN2,rN3,Rn4,rn5",
            L"a3449b018d0f6839a2c5d62b5b6c6ac822b6f662,b3449b018d0f6839a2c5d62b5b6c6ac822b6f662,b3449b018d0f6839a2c5d62b5b6c6ac822b6f663");

        Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

        FABRIC_SECURITY_CREDENTIALS publicType = {};
        ScopedHeap heap;
        fromConfig.ToPublicApi(heap, publicType);

        SecuritySettings fromPublicType;
        auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);

        expect(fromConfig == fromPublicType) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ThumprintNullTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        ThumbprintSet thumbprintSet;
        auto error = thumbprintSet.Add(nullptr);
        expect(error.IsError(ErrorCodeValue::ArgumentNull)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest9_2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        FABRIC_SECURITY_CREDENTIALS publicType = {};
        ScopedHeap heap;
        SecuritySettings fromConfig2;
        {
            // create fromConfig in inner scope to detect missing memory allocation in ToPublicApi
            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(
                L"CN=SomeName",
                L"rn1,RN2,rN3,Rn4,rn5",
                L"a3449b018d0f6839a2c5d62b5b6c6ac822b6f662,b3449b018d0f6839a2c5d62b5b6c6ac822b6f662,b3449b018d0f6839a2c5d62b5b6c6ac822b6f663");

            fromConfig2 = fromConfig;

            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);
            fromConfig.ToPublicApi(heap, publicType);
        }

        SecuritySettings fromPublicType;
        auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
        expect(fromConfig2 == fromPublicType) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest10()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::vector<std::wstring> subjectAltNames;
        subjectAltNames.push_back(L"TestDns.TestSubDomain.Microsoft.Com");

        SecuritySettings fromConfig = TTestUtil::CreateX509SettingsBySan(
            X509Default::StoreName(),
            subjectAltNames.front(),
            subjectAltNames.front());

        Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

        FABRIC_SECURITY_CREDENTIALS publicType = {};
        ScopedHeap heap;
        fromConfig.ToPublicApi(heap, publicType);

        SecuritySettings fromPublicType;
        auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
        Trace.WriteInfo(TraceType, "SecuritySettings::FromPublicApi={0}", error);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);

        expect(fromConfig == fromPublicType) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest10_2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::vector<std::wstring> subjectAltNames;
        subjectAltNames.push_back(L"TestDns.TestSubDomain.Microsoft.Com");

        FABRIC_SECURITY_CREDENTIALS publicType = {};
        ScopedHeap heap;
        {
            // create fromConfig in inner scope to detect missing memory allocation in ToPublicApi
            SecuritySettings fromConfig = TTestUtil::CreateX509SettingsBySan(
                X509Default::StoreName(),
                subjectAltNames.front(),
                subjectAltNames.front());

            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);
            fromConfig.ToPublicApi(heap, publicType);
        }

        SecuritySettings fromPublicType;
        auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
        Trace.WriteInfo(TraceType, "SecuritySettings::FromPublicApi={0}", error);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);

        SecuritySettings fromConfig2 = TTestUtil::CreateX509SettingsBySan(
            X509Default::StoreName(),
            subjectAltNames.front(),
            subjectAltNames.front());

        expect(fromConfig2 == fromPublicType) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoundTripTest10_3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::vector<std::wstring> subjectAltNames;
        subjectAltNames.push_back(L"TestDns.TestSubDomain.Microsoft.Com");

        FABRIC_SECURITY_CREDENTIALS publicType = {};
        ScopedHeap heap;
        SecuritySettings fromConfig2;
        {
            // create fromConfig in inner scope to detect missing memory allocation in ToPublicApi
            SecuritySettings fromConfig = TTestUtil::CreateX509SettingsBySan(
                X509Default::StoreName(),
                subjectAltNames.front(),
                subjectAltNames.front());

            fromConfig2 = fromConfig;

            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);
            fromConfig.ToPublicApi(heap, publicType);
        }

        SecuritySettings fromPublicType;
        auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
        Trace.WriteInfo(TraceType, "SecuritySettings::FromPublicApi={0}", error);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);

        expect(fromConfig2 == fromPublicType) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509NameMapTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Thumbprint::SPtr certIssuerThumbprint1;
        auto err = Thumbprint::Create(L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1", certIssuerThumbprint1);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;
        Thumbprint::SPtr certIssuerThumbprint2;
        err = Thumbprint::Create(L"b3449b018d0f6839a2c5d62b5b6c6ac822b6f662", certIssuerThumbprint2);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;
        Thumbprint::SPtr certIssuerThumbprint3;
        err = Thumbprint::Create(L"a3449b018d0f6839a2c5d62b5b6c6ac822b6f662", certIssuerThumbprint3);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;

        SecurityConfig::X509NameMap remoteNames;
        remoteNames.Add(L"RemoteNameWithNoIssuerPinning");
        remoteNames.Add(L"RemoteNameWithOneIssuer", wformatString(certIssuerThumbprint2));
        remoteNames.Add(L"RemoteNameWithTwoIssuers", wformatString(certIssuerThumbprint3) + L"," + wformatString(certIssuerThumbprint2));

        SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames);
        Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

        Trace.WriteInfo(TraceType, "test name and issuer matching");
        SecurityConfig::X509NameMapBase::const_iterator match;
        bool matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithNoIssuerPinning",
            certIssuerThumbprint1,
            match);

        expect(matched) << fatal;
        expect(match->second.IsEmpty()) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint1,
            match);

        expect(!(matched)) << fatal;


        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint2,
            match);

        expect(matched) << fatal;
        expect(match->second.Size() == 1) << fatal;
        expect(match->second.Contains(certIssuerThumbprint2)) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint1))) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint3))) << fatal;

        match = fromConfig.RemoteX509Names().Find(L"RemoteNameWithTwoIssuers");
        expect(match != fromConfig.RemoteX509Names().CEnd()) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint2, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint3, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint1, match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint1,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint2,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint3,
            match);
        expect(!(matched)) << fatal;

        FABRIC_SECURITY_CREDENTIALS publicType = {};
        ScopedHeap heap;
        fromConfig.ToPublicApi(heap, publicType);

        SecuritySettings fromPublicType;
        auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
        expect(error.IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
        expect(fromConfig == fromPublicType) << fatal;
        expect(fromPublicType.RemoteX509Names().Size() == 3) << fatal;

        Trace.WriteInfo(TraceType, "repeat the same match tests after round trip conversion");
        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithNoIssuerPinning",
            certIssuerThumbprint1,
            match);

        expect(matched) << fatal;
        expect(match->second.IsEmpty()) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint1,
            match);

        expect(!(matched)) << fatal;


        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint2,
            match);

        expect(matched) << fatal;
        expect(match->second.Size() == 1) << fatal;
        expect(match->second.Contains(certIssuerThumbprint2)) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint1))) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint3))) << fatal;

        match = fromConfig.RemoteX509Names().Find(L"RemoteNameWithTwoIssuers");
        expect(match != fromConfig.RemoteX509Names().CEnd()) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint2, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint3, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint1, match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint1,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint2,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint3,
            match);
        expect(!(matched)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509NameMapTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Thumbprint::SPtr certIssuerThumbprint1;
        auto err = Thumbprint::Create(L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1", certIssuerThumbprint1);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;
        Thumbprint::SPtr certIssuerThumbprint2;
        err = Thumbprint::Create(L"b3449b018d0f6839a2c5d62b5b6c6ac822b6f662", certIssuerThumbprint2);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;
        Thumbprint::SPtr certIssuerThumbprint3;
        err = Thumbprint::Create(L"a3449b018d0f6839a2c5d62b5b6c6ac822b6f662", certIssuerThumbprint3);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;

        SecurityConfig::X509NameMap remoteNames;
        remoteNames.Add(L"RemoteNameWithNoIssuerPinning");
        remoteNames.Add(L"RemoteNameWithOneIssuer", wformatString(certIssuerThumbprint2));
        remoteNames.Add(L"RemoteNameWithTwoIssuers", wformatString(certIssuerThumbprint3) + L"," + wformatString(certIssuerThumbprint2));

        SecuritySettings fromConfig = TTestUtil::CreateX509Settings2(L"c3449b018d0f6839a2c5d62b5b6c6ac822b6f662", remoteNames);
        Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

        Trace.WriteInfo(TraceType, "test name and issuer matching");
        SecurityConfig::X509NameMapBase::const_iterator match;
        bool matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithNoIssuerPinning",
            certIssuerThumbprint1,
            match);

        expect(matched) << fatal;
        expect(match->second.IsEmpty()) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint1,
            match);

        expect(!(matched)) << fatal;


        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint2,
            match);

        expect(matched) << fatal;
        expect(match->second.Size() == 1) << fatal;
        expect(match->second.Contains(certIssuerThumbprint2)) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint1))) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint3))) << fatal;

        match = fromConfig.RemoteX509Names().Find(L"RemoteNameWithTwoIssuers");
        expect(match != fromConfig.RemoteX509Names().CEnd()) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint2, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint3, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint1, match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint1,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint2,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint3,
            match);
        expect(!(matched)) << fatal;

        FABRIC_SECURITY_CREDENTIALS publicType = {};
        ScopedHeap heap;
        fromConfig.ToPublicApi(heap, publicType);

        SecuritySettings fromPublicType;
        auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
        expect(error.IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
        expect(fromConfig == fromPublicType) << fatal;
        expect(fromPublicType.RemoteX509Names().Size() == 3) << fatal;

        Trace.WriteInfo(TraceType, "repeat the same match tests after round trip conversion");
        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithNoIssuerPinning",
            certIssuerThumbprint1,
            match);

        expect(matched) << fatal;
        expect(match->second.IsEmpty()) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint1,
            match);

        expect(!(matched)) << fatal;


        matched = fromConfig.RemoteX509Names().Match(
            L"RemoteNameWithOneIssuer",
            certIssuerThumbprint2,
            match);

        expect(matched) << fatal;
        expect(match->second.Size() == 1) << fatal;
        expect(match->second.Contains(certIssuerThumbprint2)) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint1))) << fatal;
        expect(!(match->second.Contains(certIssuerThumbprint3))) << fatal;

        match = fromConfig.RemoteX509Names().Find(L"RemoteNameWithTwoIssuers");
        expect(match != fromConfig.RemoteX509Names().CEnd()) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint2, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint3, match);
        expect(matched) << fatal;
        matched = fromConfig.RemoteX509Names().MatchIssuer(certIssuerThumbprint1, match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint1,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint2,
            match);
        expect(!(matched)) << fatal;

        matched = fromConfig.RemoteX509Names().Match(
            L"NoSuchNameInTheMap",
            certIssuerThumbprint3,
            match);
        expect(!(matched)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FromPublicApiTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring const remoteName0 = L"remoteName0";
        std::wstring const remoteName1 = L"remoteName1";
        wchar_t* findValue = L"CN=LocalSubjectName";

        FABRIC_X509_CREDENTIALS x509Credentials = {};
        x509Credentials.FindType = FABRIC_X509_FIND_TYPE_FINDBYSUBJECTNAME;
        x509Credentials.FindValue = findValue;
        x509Credentials.StoreName = X509Default::StoreName().c_str();
        x509Credentials.StoreLocation = FABRIC_X509_STORE_LOCATION_LOCALMACHINE;
        x509Credentials.AllowedCommonNameCount = 2;
        LPCWSTR remoteNames[] = { remoteName0.c_str(), remoteName1.c_str() };
        x509Credentials.AllowedCommonNames = remoteNames;

        FABRIC_SECURITY_CREDENTIALS credentials = { FABRIC_SECURITY_CREDENTIAL_KIND_X509, &x509Credentials };

        SecuritySettings settings;
        auto error = SecuritySettings::FromPublicApi(credentials, settings);
        expect(error.IsSuccess()) << fatal;

        expect(settings.RemoteX509Names().Size() == 2) << fatal;
        SecurityConfig::X509NameMapBase::const_iterator matched;
        auto thumbprint = std::make_shared<Thumbprint>();
        Trace.WriteInfo(TraceType, "matching with issuer thumbprint '{0}'", thumbprint);
        expect(settings.RemoteX509Names().Match(remoteName0, thumbprint, matched)) << fatal;
        expect(settings.RemoteX509Names().Match(remoteName1, thumbprint, matched)) << fatal;

        expect(thumbprint->Initialize(L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1").IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "matching with issuer thumbprint '{0}'", thumbprint);
        expect(settings.RemoteX509Names().Match(remoteName0, thumbprint, matched)) << fatal;
        expect(settings.RemoteX509Names().Match(remoteName1, thumbprint, matched)) << fatal;

        expect(!(settings.RemoteX509Names().Match(L"NotExists", thumbprint, matched))) << fatal;

        ScopedHeap heap;
        FABRIC_SECURITY_CREDENTIALS publicApiType = {};
        settings.ToPublicApi(heap, publicApiType);

        expect(publicApiType.Kind == credentials.Kind) << fatal;

        FABRIC_X509_CREDENTIALS const & x509CredentialsRef = *((FABRIC_X509_CREDENTIALS const *)(publicApiType.Value));
        expect(x509CredentialsRef.FindType == x509Credentials.FindType) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive((LPCWSTR)(x509CredentialsRef.FindValue), (LPCWSTR)(x509Credentials.FindValue))) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.StoreName, x509Credentials.StoreName)) << fatal;
        expect(x509CredentialsRef.StoreLocation == x509Credentials.StoreLocation) << fatal;
        expect(x509CredentialsRef.AllowedCommonNameCount == 0) << fatal;
        expect(x509CredentialsRef.Reserved != nullptr) << fatal;

        FABRIC_X509_CREDENTIALS_EX1 const & x509Ex1 = *((FABRIC_X509_CREDENTIALS_EX1 const*)(x509CredentialsRef.Reserved));
        expect(x509Ex1.IssuerThumbprintCount == 0) << fatal;
        expect(x509Ex1.Reserved != nullptr) << fatal;

        FABRIC_X509_CREDENTIALS_EX2 const & x509Ex2 = *((FABRIC_X509_CREDENTIALS_EX2 const*)(x509Ex1.Reserved));
        expect(x509Ex2.RemoteCertThumbprintCount == 0) << fatal;
        expect(x509Ex2.FindValueSecondary == nullptr) << fatal;
        expect(x509Ex2.RemoteX509NameCount == 2) << fatal;

        bool b0 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[0].Name, x509Credentials.AllowedCommonNames[0]);
        bool b1 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[1].Name, x509Credentials.AllowedCommonNames[1]);
        bool b2 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[0].Name, x509Credentials.AllowedCommonNames[1]);
        bool b3 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[1].Name, x509Credentials.AllowedCommonNames[0]);
        Trace.WriteInfo(TraceType, "b: {0}, {1}, {2}, {3}", b0, b1, b2, b3);
        expect((b0 && b1) || (b2 && b3)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::FromPublicApiTestWithIssuers()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring const remoteName0 = L"remoteName0";
        std::wstring const remoteName1 = L"remoteName1";
        wchar_t* findValue = L"CN=LocalSubjectName";

        FABRIC_X509_CREDENTIALS x509Credentials = {};
        x509Credentials.FindType = FABRIC_X509_FIND_TYPE_FINDBYSUBJECTNAME;
        x509Credentials.FindValue = findValue; 
        x509Credentials.StoreName = X509Default::StoreName().c_str();
        x509Credentials.StoreLocation = FABRIC_X509_STORE_LOCATION_LOCALMACHINE;
        x509Credentials.AllowedCommonNameCount = 2;
        LPCWSTR remoteNames[] = { remoteName0.c_str(), remoteName1.c_str() };
        x509Credentials.AllowedCommonNames = remoteNames;

        ScopedHeap h;
        ReferencePointer<FABRIC_X509_CREDENTIALS_EX1> x509Ex1RPtr = h.AddItem<FABRIC_X509_CREDENTIALS_EX1>();
        ReferencePointer<FABRIC_X509_CREDENTIALS_EX2> x509Ex2RPtr = h.AddItem<FABRIC_X509_CREDENTIALS_EX2>();
        ReferencePointer<FABRIC_X509_CREDENTIALS_EX3> x509Ex3RPtr = h.AddItem<FABRIC_X509_CREDENTIALS_EX3>();

        x509Credentials.Reserved = x509Ex1RPtr.GetRawPointer();
        FABRIC_X509_CREDENTIALS_EX1 & ex1 = *x509Ex1RPtr;

        ex1.Reserved = x509Ex2RPtr.GetRawPointer();
        FABRIC_X509_CREDENTIALS_EX2 & ex2 = *((FABRIC_X509_CREDENTIALS_EX2*)(ex1.Reserved));

        ex2.Reserved = x509Ex3RPtr.GetRawPointer();
        FABRIC_X509_CREDENTIALS_EX3 & ex3 = *((FABRIC_X509_CREDENTIALS_EX3*)(ex2.Reserved));
        
        FABRIC_X509_ISSUER_NAME issuer1 = {};
        issuer1.Name = L"issuer1";
        LPCWSTR issuerStores1[] = { L"Root", L"My" };
        issuer1.IssuerStores = issuerStores1;
        issuer1.IssuerStoreCount = 2;

        FABRIC_X509_ISSUER_NAME issuer2 = {};
        issuer2.Name = L"issuer2";
        LPCWSTR issuerStores2[] = { L"Root" };
        issuer2.IssuerStores = issuerStores2;
        issuer2.IssuerStoreCount = 1;

        FABRIC_X509_ISSUER_NAME issuers[] = { issuer1, issuer2 };
        ex3.RemoteCertIssuers = issuers;
        ex3.RemoteCertIssuerCount = 2;

        FABRIC_SECURITY_CREDENTIALS credentials = { FABRIC_SECURITY_CREDENTIAL_KIND_X509, &x509Credentials };

        SecuritySettings settings;
        auto error = SecuritySettings::FromPublicApi(credentials, settings);
        expect(error.IsSuccess()) << fatal;

        expect(settings.RemoteX509Names().Size() == 2) << fatal;
        SecurityConfig::X509NameMapBase::const_iterator matched;
        auto thumbprint = std::make_shared<Thumbprint>();
        Trace.WriteInfo(TraceType, "matching with issuer thumbprint '{0}'", thumbprint);
        expect(settings.RemoteX509Names().Match(remoteName0, thumbprint, matched)) << fatal;
        expect(settings.RemoteX509Names().Match(remoteName1, thumbprint, matched)) << fatal;

        expect(thumbprint->Initialize(L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1").IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "matching with issuer thumbprint '{0}'", thumbprint);
        expect(settings.RemoteX509Names().Match(remoteName0, thumbprint, matched)) << fatal;
        expect(settings.RemoteX509Names().Match(remoteName1, thumbprint, matched)) << fatal;

        expect(!(settings.RemoteX509Names().Match(L"NotExists", thumbprint, matched))) << fatal;

        expect(settings.RemoteCertIssuers().Size() == 2) << fatal;
        expect(settings.RemoteCertIssuers().Find(L"issuer1") != settings.RemoteCertIssuers().CEnd()) << fatal;
        expect(settings.RemoteCertIssuers().Find(L"issuer2") != settings.RemoteCertIssuers().CEnd()) << fatal;
        expect(!(settings.RemoteCertIssuers().Find(L"not exists") != settings.RemoteCertIssuers().CEnd())) << fatal;

        ScopedHeap heap;
        FABRIC_SECURITY_CREDENTIALS publicApiType = {};
        settings.ToPublicApi(heap, publicApiType);

        expect(publicApiType.Kind == credentials.Kind) << fatal;

        FABRIC_X509_CREDENTIALS const & x509CredentialsRef = *((FABRIC_X509_CREDENTIALS const *)(publicApiType.Value));
        expect(x509CredentialsRef.FindType == x509Credentials.FindType) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive((LPCWSTR)(x509CredentialsRef.FindValue), (LPCWSTR)(x509Credentials.FindValue))) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.StoreName, x509Credentials.StoreName)) << fatal;
        expect(x509CredentialsRef.StoreLocation == x509Credentials.StoreLocation) << fatal;
        expect(x509CredentialsRef.AllowedCommonNameCount == 0) << fatal;
        expect(x509CredentialsRef.Reserved != nullptr) << fatal;

        FABRIC_X509_CREDENTIALS_EX1 const & x509Ex1 = *((FABRIC_X509_CREDENTIALS_EX1 const*)(x509CredentialsRef.Reserved));
        expect(x509Ex1.IssuerThumbprintCount == 0) << fatal;
        expect(x509Ex1.Reserved != nullptr) << fatal;

        FABRIC_X509_CREDENTIALS_EX2 const & x509Ex2 = *((FABRIC_X509_CREDENTIALS_EX2 const*)(x509Ex1.Reserved));
        expect(x509Ex2.RemoteCertThumbprintCount == 0) << fatal;
        expect(x509Ex2.FindValueSecondary == nullptr) << fatal;
        expect(x509Ex2.RemoteX509NameCount == 2) << fatal;
        expect(x509Ex2.Reserved != nullptr) << fatal;

        bool b0 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[0].Name, x509Credentials.AllowedCommonNames[0]);
        bool b1 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[1].Name, x509Credentials.AllowedCommonNames[1]);
        bool b2 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[0].Name, x509Credentials.AllowedCommonNames[1]);
        bool b3 = StringUtility::AreEqualCaseInsensitive(x509Ex2.RemoteX509Names[1].Name, x509Credentials.AllowedCommonNames[0]);
        Trace.WriteInfo(TraceType, "b: {0}, {1}, {2}, {3}", b0, b1, b2, b3);
        expect((b0 && b1) || (b2 && b3)) << fatal;

        FABRIC_X509_CREDENTIALS_EX3 const & x509Ex3 = *((FABRIC_X509_CREDENTIALS_EX3 const*)(x509Ex2.Reserved));
        expect(x509Ex3.RemoteCertIssuerCount == 2) << fatal;
        expect(x509Ex3.RemoteCertIssuers[0].IssuerStoreCount == 2) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[0].Name, L"issuer1")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[0].IssuerStores[0], L"My")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[0].IssuerStores[1], L"Root")) << fatal;
        expect(x509Ex3.RemoteCertIssuers[1].IssuerStoreCount == 1) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[1].Name, L"issuer2")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[1].IssuerStores[0], L"Root")) << fatal;
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::PublicApiTestWithNullThumbprint()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        
        std::wstring const remoteName0 = L"remoteName0";
        std::wstring const remoteName1 = L"remoteName1";
        wchar_t* findValue = L"CN=LocalSubjectName";
        FABRIC_X509_CREDENTIALS x509Credentials = {};
        x509Credentials.FindType = FABRIC_X509_FIND_TYPE_FINDBYSUBJECTNAME;
        x509Credentials.FindValue = findValue;
        x509Credentials.StoreName = X509Default::StoreName().c_str();
        x509Credentials.StoreLocation = FABRIC_X509_STORE_LOCATION_LOCALMACHINE;
        x509Credentials.AllowedCommonNameCount = 2;
        LPCWSTR remoteNames[] = { remoteName0.c_str(), remoteName1.c_str() };
        x509Credentials.AllowedCommonNames = remoteNames;
        ScopedHeap h;
        ReferencePointer<FABRIC_X509_CREDENTIALS_EX2> x509Ex2RPtr = h.AddItem<FABRIC_X509_CREDENTIALS_EX2>();
        ReferencePointer<FABRIC_X509_CREDENTIALS_EX1> x509Ex1RPtr = h.AddItem<FABRIC_X509_CREDENTIALS_EX1>();
        x509Ex1RPtr->Reserved = x509Ex2RPtr.GetRawPointer();
        x509Credentials.Reserved = x509Ex1RPtr.GetRawPointer();
        FABRIC_X509_CREDENTIALS_EX1 & ex1 = *x509Ex1RPtr;
        FABRIC_X509_CREDENTIALS_EX2 & ex2 = *((FABRIC_X509_CREDENTIALS_EX2*)(ex1.Reserved));
        ex2.RemoteCertThumbprintCount = 1;
        //Null Thumbprint
        LPCWSTR remoteCertThumbprints[] = { nullptr };
        ex2.RemoteCertThumbprints = remoteCertThumbprints;
        FABRIC_SECURITY_CREDENTIALS credentials = { FABRIC_SECURITY_CREDENTIAL_KIND_X509, &x509Credentials };
        SecuritySettings settings;
        auto error = SecuritySettings::FromPublicApi(credentials, settings);
        expect(error.IsError(ErrorCodeValue::ArgumentNull)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifdef PLATFORM_UNIX

    void Cases::FromPublicApiTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope localCert;

        FABRIC_X509_NAME remoteName0 = { L"remoteName0", nullptr };
        FABRIC_X509_NAME remoteName1 = { L"remoteName1", L"fffffffffffffffffffffffffffffffffffffff1" };
        FABRIC_X509_NAME remoteNames[] = {remoteName0, remoteName1 };

        FABRIC_X509_CREDENTIALS2 x509Credentials = {};

        auto certLoadPath = StringUtility::Utf8ToUtf16(localCert.X509ContextRef().FilePath());
        x509Credentials.CertLoadPath = certLoadPath.c_str();

        x509Credentials.RemoteCertThumbprintCount = 1;
        LPCWSTR remoteCertThumbprints[] = { L"fffffffffffffffffffffffffffffffffffffff2" };
        x509Credentials.RemoteCertThumbprints = remoteCertThumbprints;

        x509Credentials.RemoteX509NameCount = std::size(remoteNames);
        x509Credentials.RemoteX509Names = remoteNames;

        x509Credentials.ProtectionLevel = FABRIC_PROTECTION_LEVEL_ENCRYPTANDSIGN;

        FABRIC_SECURITY_CREDENTIALS credentials = { FABRIC_SECURITY_CREDENTIAL_KIND_X509_2, &x509Credentials };

        SecuritySettings settings;
        auto error = SecuritySettings::FromPublicApi(credentials, settings);
        expect(error.IsSuccess()) << fatal;

        CertContextUPtr certLoaded;
        error = CryptoUtility::GetCertificate(
            settings.X509StoreLocation(),
            settings.X509StoreName(),
            nullptr,
            certLoaded);

        expect(error.IsSuccess()) << fatal;
        expect(static_cast<bool>(certLoaded)) << fatal;

        expect(settings.RemoteX509Names().Size() == 2) << fatal;
        SecurityConfig::X509NameMapBase::const_iterator matched;
        auto thumbprint = std::make_shared<Thumbprint>();
        Trace.WriteInfo(TraceType, "matching with issuer thumbprint '{0}'", thumbprint);
        expect(settings.RemoteX509Names().Match(remoteName0.Name, thumbprint, matched)) << fatal;
        expect(!(settings.RemoteX509Names().Match(remoteName1.Name, thumbprint, matched))) << fatal;

        expect(thumbprint->Initialize(remoteName1.IssuerCertThumbprint).IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "matching with issuer thumbprint '{0}'", thumbprint);
        expect(settings.RemoteX509Names().Match(remoteName0.Name, thumbprint, matched)) << fatal;
        expect(settings.RemoteX509Names().Match(remoteName1.Name, thumbprint, matched)) << fatal;

        expect(!(settings.RemoteX509Names().Match(L"NotExists", thumbprint, matched))) << fatal;

        ScopedHeap heap;
        FABRIC_SECURITY_CREDENTIALS publicApiType = {};
        settings.ToPublicApi(heap, publicApiType);

        expect(publicApiType.Kind == credentials.Kind) << fatal;

        auto const & x509CredentialsRef = *((FABRIC_X509_CREDENTIALS2 const *)(publicApiType.Value));
        expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.CertLoadPath, x509Credentials.CertLoadPath)) << fatal;
        expect(x509CredentialsRef.RemoteCertThumbprintCount == x509Credentials.RemoteCertThumbprintCount) << fatal;

        Trace.WriteInfo(TraceType, "x509CredentialsRef.RemoteCertThumbprints[0] = {0}", x509CredentialsRef.RemoteCertThumbprints[0]);
        Trace.WriteInfo(TraceType, "x509Credentials.RemoteCertThumbprints[0] = {0}", x509Credentials.RemoteCertThumbprints[0]);
        expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.RemoteCertThumbprints[0], x509Credentials.RemoteCertThumbprints[0])) << fatal;
        expect(x509CredentialsRef.RemoteX509NameCount == x509Credentials.RemoteX509NameCount) << fatal;
        for (int i = 0; i < x509CredentialsRef.RemoteX509NameCount; ++i)
        {
            expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.RemoteX509Names[i].Name, x509Credentials.RemoteX509Names[i].Name)) << fatal;
            if (x509CredentialsRef.RemoteX509Names[i].IssuerCertThumbprint)
            {
                expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.RemoteX509Names[i].IssuerCertThumbprint, x509Credentials.RemoteX509Names[i].IssuerCertThumbprint)) << fatal;
            }
            else
            {
                expect(x509Credentials.RemoteX509Names[i].IssuerCertThumbprint == nullptr) << fatal;
            }
        }

        expect(x509CredentialsRef.ProtectionLevel == x509Credentials.ProtectionLevel) << fatal;
        expect(x509CredentialsRef.Reserved != nullptr) << fatal;
        FABRIC_X509_CREDENTIALS_EX3 const & x509Ex3 = *((FABRIC_X509_CREDENTIALS_EX3 const*)(x509CredentialsRef.Reserved));
        expect(x509Ex3.RemoteCertIssuerCount == 0) << fatal;
        
        SecuritySettings settings2;
        error = SecuritySettings::FromPublicApi(publicApiType, settings2);
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        Trace.WriteInfo(TraceType, "settings2 = {0}", settings2);
        expect(settings == settings2) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

  
    void Cases::FromPublicApiTest2WithIssuers()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope localCert;

        FABRIC_X509_NAME remoteName0 = { L"remoteName0", nullptr };
         FABRIC_X509_NAME remoteNames[] = {remoteName0 };

        FABRIC_X509_CREDENTIALS2 x509Credentials = {};

        auto certLoadPath = StringUtility::Utf8ToUtf16(localCert.X509ContextRef().FilePath());
        x509Credentials.CertLoadPath = certLoadPath.c_str();

        x509Credentials.RemoteCertThumbprintCount = 1;
        LPCWSTR remoteCertThumbprints[] = { L"fffffffffffffffffffffffffffffffffffffff2" };
        x509Credentials.RemoteCertThumbprints = remoteCertThumbprints;

        x509Credentials.RemoteX509NameCount = std::size(remoteNames);
        x509Credentials.RemoteX509Names = remoteNames;

        x509Credentials.ProtectionLevel = FABRIC_PROTECTION_LEVEL_ENCRYPTANDSIGN;

        ScopedHeap h;
        ReferencePointer<FABRIC_X509_CREDENTIALS_EX3> x509Ex3RPtr = h.AddItem<FABRIC_X509_CREDENTIALS_EX3>();
        x509Credentials.Reserved = x509Ex3RPtr.GetRawPointer();
        FABRIC_X509_CREDENTIALS_EX3 & ex3 = *((FABRIC_X509_CREDENTIALS_EX3*)(x509Credentials.Reserved));
        
        FABRIC_X509_ISSUER_NAME issuer1 = {};
        issuer1.Name = L"issuer1";
        LPCWSTR issuerStores1[] = { L"Root", L"My" };
        issuer1.IssuerStores = issuerStores1;
        issuer1.IssuerStoreCount = 2;

        FABRIC_X509_ISSUER_NAME issuer2 = {};
        issuer2.Name = L"issuer2";
        LPCWSTR issuerStores2[] = { L"Root" };
        issuer2.IssuerStores = issuerStores2;
        issuer2.IssuerStoreCount = 1;

        FABRIC_X509_ISSUER_NAME issuers[] = { issuer1, issuer2 };
        ex3.RemoteCertIssuers = issuers;
        ex3.RemoteCertIssuerCount = 2;
      
        FABRIC_SECURITY_CREDENTIALS credentials = { FABRIC_SECURITY_CREDENTIAL_KIND_X509_2, &x509Credentials };

        SecuritySettings settings;
        auto error = SecuritySettings::FromPublicApi(credentials, settings);
        expect(error.IsSuccess()) << fatal;

        CertContextUPtr certLoaded;
        error = CryptoUtility::GetCertificate(
            settings.X509StoreLocation(),
            settings.X509StoreName(),
            nullptr,
            certLoaded);

        expect(error.IsSuccess()) << fatal;
        expect(static_cast<bool>(certLoaded)) << fatal;

        expect(settings.RemoteX509Names().Size() == 1) << fatal;
        SecurityConfig::X509NameMapBase::const_iterator matched;
        auto thumbprint = std::make_shared<Thumbprint>();
        Trace.WriteInfo(TraceType, "matching with issuer thumbprint '{0}'", thumbprint);
        expect(settings.RemoteX509Names().Match(remoteName0.Name, thumbprint, matched)) << fatal;
       
        expect(!(settings.RemoteX509Names().Match(L"NotExists", thumbprint, matched))) << fatal;

        expect(settings.RemoteCertIssuers().Size() == 2) << fatal;
        expect(settings.RemoteCertIssuers().Find(L"issuer1") != settings.RemoteCertIssuers().CEnd()) << fatal;
        expect(settings.RemoteCertIssuers().Find(L"issuer2") != settings.RemoteCertIssuers().CEnd()) << fatal;
        expect(!(settings.RemoteCertIssuers().Find(L"not exists") != settings.RemoteCertIssuers().CEnd())) << fatal;

        ScopedHeap heap;
        FABRIC_SECURITY_CREDENTIALS publicApiType = {};
        settings.ToPublicApi(heap, publicApiType);

        expect(publicApiType.Kind == credentials.Kind) << fatal;

        auto const & x509CredentialsRef = *((FABRIC_X509_CREDENTIALS2 const *)(publicApiType.Value));
        expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.CertLoadPath, x509Credentials.CertLoadPath)) << fatal;
        expect(x509CredentialsRef.RemoteCertThumbprintCount == x509Credentials.RemoteCertThumbprintCount) << fatal;

        Trace.WriteInfo(TraceType, "x509CredentialsRef.RemoteCertThumbprints[0] = {0}", x509CredentialsRef.RemoteCertThumbprints[0]);
        Trace.WriteInfo(TraceType, "x509Credentials.RemoteCertThumbprints[0] = {0}", x509Credentials.RemoteCertThumbprints[0]);
        expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.RemoteCertThumbprints[0], x509Credentials.RemoteCertThumbprints[0])) << fatal;
        expect(x509CredentialsRef.RemoteX509NameCount == x509Credentials.RemoteX509NameCount) << fatal;
        for (int i = 0; i < x509CredentialsRef.RemoteX509NameCount; ++i)
        {
            expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.RemoteX509Names[i].Name, x509Credentials.RemoteX509Names[i].Name)) << fatal;
            if (x509CredentialsRef.RemoteX509Names[i].IssuerCertThumbprint)
            {
                expect(StringUtility::AreEqualCaseInsensitive(x509CredentialsRef.RemoteX509Names[i].IssuerCertThumbprint, x509Credentials.RemoteX509Names[i].IssuerCertThumbprint)) << fatal;
            }
            else
            {
                expect(x509Credentials.RemoteX509Names[i].IssuerCertThumbprint == nullptr) << fatal;
            }
        }

        expect(x509CredentialsRef.ProtectionLevel == x509Credentials.ProtectionLevel) << fatal;
        expect(x509CredentialsRef.Reserved != nullptr) << fatal;

        FABRIC_X509_CREDENTIALS_EX3 const & x509Ex3 = *((FABRIC_X509_CREDENTIALS_EX3 const*)(x509CredentialsRef.Reserved));
        expect(x509Ex3.RemoteCertIssuerCount == 2) << fatal;
        expect(x509Ex3.RemoteCertIssuers[0].IssuerStoreCount == 2) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[0].Name, L"issuer1")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[0].IssuerStores[0], L"My")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[0].IssuerStores[1], L"Root")) << fatal;
        expect(x509Ex3.RemoteCertIssuers[1].IssuerStoreCount == 1) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[1].Name, L"issuer2")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3.RemoteCertIssuers[1].IssuerStores[0], L"Root")) << fatal;
        
        SecuritySettings settings2;
        error = SecuritySettings::FromPublicApi(publicApiType, settings2);
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        Trace.WriteInfo(TraceType, "settings2 = {0}", settings2);
        expect(settings == settings2) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IssuerStoreKeyValueMap_MatchTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring certCName = L"cert1";
        InstallTestCertInScope cert1(L"CN=" + certCName);

        X509PubKey::SPtr certIssuerPubKey = std::make_shared<X509PubKey>(cert1.CertContext());
        Thumbprint::SPtr certIssuerThumbprint;
        auto err = Thumbprint::Create(cert1.CertContext(), certIssuerThumbprint);
        expect(err.IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "only add issuer stores");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(certCName, L"");

            SecurityConfig::IssuerStoreKeyValueMap issuerMap;
            issuerMap.Add(certCName, L"My");

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames, issuerMap);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            fromConfig.ToPublicApi(heap, publicType);

            SecuritySettings fromPublicType;
            auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig == fromPublicType) << fatal;
            expect(fromPublicType.RemoteX509Names().Size() == 1) << fatal;

            Trace.WriteInfo(TraceType, "repeat the same match tests after round trip conversion");
            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;
        }
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#else

    void Cases::X509NameMapTest_IssuerPinning_PubKeyOrThumbprint()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring cert1CName = L"cert1.X509NameMapTest";
        InstallTestCertInScope cert1(L"CN=" + cert1CName);

        X509PubKey::SPtr cert1IssuerPubKey = std::make_shared<X509PubKey>(cert1.CertContext());
        Thumbprint::SPtr cert1IssuerThumbprint;
        auto err = Thumbprint::Create(cert1.CertContext(), cert1IssuerThumbprint);
        expect(err.IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "only add issuer pubkey to allow list");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(cert1CName, cert1IssuerPubKey);

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerPubKey,
                cert1IssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerPubKey,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerThumbprint,
                match);

            expect(!(matched)) << fatal;
        }

        Trace.WriteInfo(TraceType, "only add issuer certificate thumbprint to allow list");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(cert1CName, cert1IssuerThumbprint);

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerPubKey,
                cert1IssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerPubKey,
                match);

            expect(!(matched)) << fatal;
        }

        Trace.WriteInfo(TraceType, "add both issuer pubkey and issuer certificate thumbprint to allow list");
        {
            SecurityConfig::X509NameMap remoteNames;
            X509IdentitySet cert1IssuerIdSet;
            cert1IssuerIdSet.Add(cert1IssuerPubKey);
            cert1IssuerIdSet.Add(cert1IssuerThumbprint);
            remoteNames.Add(cert1CName, cert1IssuerIdSet);

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerPubKey,
                cert1IssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerPubKey,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                cert1CName,
                cert1IssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IssuerStoreKeyValueMap_MatchTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::shared_ptr<Common::X509FindValue> findValue;
        X509FindValue::Create(X509FindType::FindByThumbprint, L"b3 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62", findValue);
        CertContextUPtr cert;
        auto error = CryptoUtility::GetCertificate(
            X509StoreLocation::LocalMachine,
            L"Root",
            findValue,
            cert);
        expect(error.IsSuccess()) << fatal;
        X509PubKey::SPtr certIssuerPubKey = std::make_shared<X509PubKey>(cert.get());
        Thumbprint::SPtr certIssuerThumbprint; 
        error = Thumbprint::Create(cert.get(), certIssuerThumbprint);
        expect(error.IsSuccess()) << fatal;

        std::wstring certCName = L"WinFabric-Test-SAN1-Alice";
        std::wstring certIssuerName = L"WinFabric-Test-TA-CA";
        Trace.WriteInfo(TraceType, "only add issuer stores");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(certCName, L"");

            SecurityConfig::IssuerStoreKeyValueMap issuerMap;
            issuerMap.Add(certIssuerName, L"Root");

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames, issuerMap);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            fromConfig.ToPublicApi(heap, publicType);

            SecuritySettings fromPublicType;
            error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig == fromPublicType) << fatal;
            expect(fromPublicType.RemoteX509Names().Size() == 1) << fatal;

            Trace.WriteInfo(TraceType, "repeat the same match tests after round trip conversion");
            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 1) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;
        }
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IssuerStoreKeyValueMap_MatchTest2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::shared_ptr<Common::X509FindValue> findValue;
        X509FindValue::Create(X509FindType::FindByThumbprint, L"b3 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62", findValue);
        CertContextUPtr cert;
        auto error = CryptoUtility::GetCertificate(
            X509StoreLocation::LocalMachine,
            L"Root",
            findValue,
            cert);
        expect(error.IsSuccess()) << fatal;
        X509PubKey::SPtr certIssuerPubKey = std::make_shared<X509PubKey>(cert.get());
        Thumbprint::SPtr certIssuerThumbprint;
        error = Thumbprint::Create(cert.get(), certIssuerThumbprint);
        expect(error.IsSuccess()) << fatal;

        std::shared_ptr<Common::X509FindValue> findValue2;
        X509FindValue::Create(X509FindType::FindByThumbprint, L"bc 21 ae 9f 0b 88 cf 6e a9 b4 d6 23 3f 97 2a 60 63 b2 25 a9", findValue2);
        CertContextUPtr cert2;
        error = CryptoUtility::GetCertificate(
            X509StoreLocation::LocalMachine,
            L"Root",
            findValue,
            cert2);
        expect(error.IsSuccess()) << fatal;
        X509PubKey::SPtr certIssuerPubKey2 = std::make_shared<X509PubKey>(cert2.get());
        Thumbprint::SPtr certIssuerThumbprint2;
        error = Thumbprint::Create(cert2.get(), certIssuerThumbprint2);
        expect(error.IsSuccess()) << fatal;

        std::wstring certCName = L"WinFabric-Test-SAN1-Alice";

        std::wstring certIssuerName = L"WinFabric-Test-TA-CA";
        std::wstring certIssuerName2 = L"WinFabric-Test-Expired";
        Trace.WriteInfo(TraceType, "only add issuer stores");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(certCName, L"");

            SecurityConfig::IssuerStoreKeyValueMap issuerMap;
            issuerMap.Add(certIssuerName, L"Root");
            issuerMap.Add(certIssuerName2, L"Root");

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames, issuerMap);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey2,
                certIssuerThumbprint2,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey2,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint2,
                match);

            expect(!(matched)) << fatal;

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            fromConfig.ToPublicApi(heap, publicType);

            SecuritySettings fromPublicType;
            error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig == fromPublicType) << fatal;
            expect(fromPublicType.RemoteX509Names().Size() == 1) << fatal;

            Trace.WriteInfo(TraceType, "repeat the same match tests after round trip conversion");
            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey2,
                certIssuerThumbprint2,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey2,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() == 2) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint2,
                match);

            expect(!(matched)) << fatal;
        }
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IssuerStoreKeyValueMap_MatchTest3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::shared_ptr<Common::X509FindValue> findValue;
        X509FindValue::Create(X509FindType::FindByThumbprint, L"b3 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62", findValue);
        CertContextUPtr cert;
        auto error = CryptoUtility::GetCertificate(
            X509StoreLocation::LocalMachine,
            L"Root",
            findValue,
            cert);
        expect(error.IsSuccess()) << fatal;
        X509PubKey::SPtr certIssuerPubKey = std::make_shared<X509PubKey>(cert.get());
        Thumbprint::SPtr certIssuerThumbprint;
        error = Thumbprint::Create(cert.get(), certIssuerThumbprint);
        expect(error.IsSuccess()) << fatal;

        std::wstring certCName = L"WinFabric-Test-SAN1-Alice";
        Trace.WriteInfo(TraceType, "only add issuer stores");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(certCName, L"");

            // verify for empty issuer store name. In this case all certs in ROOT should be white-listed
            SecurityConfig::IssuerStoreKeyValueMap issuerMap;
            issuerMap.Add(L"", L"Root");

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames, issuerMap);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() > 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() > 1) << fatal;

            matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            fromConfig.ToPublicApi(heap, publicType);

            SecuritySettings fromPublicType;
            error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig == fromPublicType) << fatal;
            expect(fromPublicType.RemoteX509Names().Size() == 1) << fatal;

            Trace.WriteInfo(TraceType, "repeat the same match tests after round trip conversion");
            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.Size() > 1) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerPubKey,
                match);
            expect(matched) << fatal;
            expect(match->second.Size() > 1) << fatal;

            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(!(matched)) << fatal;
        }
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::IssuerStoreKeyValueMap_MatchTest4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring certCName = L"WinFabric-Test-SAN1-Alice";
        std::wstring certCNIssuerName = L"Dummy-Issuer-Not-PresentInStore";
        Thumbprint::SPtr certIssuerThumbprint;
        auto err = Thumbprint::Create(L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1", certIssuerThumbprint);
        Trace.WriteInfo(TraceType, "only add issuer stores");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(certCName, L"");

            // Verify if issuer is not present in store. By design we will whitelist everything.
            SecurityConfig::IssuerStoreKeyValueMap issuerMap;
            issuerMap.Add(certCNIssuerName, L"Root");

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames, issuerMap);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            Trace.WriteInfo(TraceType, "test name and issuer matching");
            SecurityConfig::X509NameMapBase::const_iterator match;
            bool matched = fromConfig.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.IsEmpty()) << fatal;

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            fromConfig.ToPublicApi(heap, publicType);

            SecuritySettings fromPublicType;
            auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig == fromPublicType) << fatal;
            expect(fromPublicType.RemoteX509Names().Size() == 1) << fatal;

            Trace.WriteInfo(TraceType, "repeat the same match tests after round trip conversion");
            matched = fromPublicType.RemoteX509Names().Match(
                certCName,
                certIssuerThumbprint,
                match);

            expect(matched) << fatal;
            expect(match->second.IsEmpty()) << fatal;
        }
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    void Cases::X509FindValueSecondaryTests()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "testing conversion");
        {
            X509FindValue::SPtr findValue;
            std::wstring const primaryValue = L"primaryValue";
            auto error = X509FindValue::Create(X509FindType::FindBySubjectName, primaryValue, findValue);
            expect(error.IsSuccess()) << fatal;

            std::pair<std::wstring, std::wstring> values = findValue->ToStrings();
            expect(values.first == primaryValue) << fatal;
            expect(values.second.empty()) << fatal;
        }

        Trace.WriteInfo(TraceType, "testing conversion 2");
        {
            X509FindValue::SPtr findValue;
            std::wstring const primaryValue = L"primaryValue";
            std::wstring const secondaryValue = L"secondaryValue";
            auto error = X509FindValue::Create(X509FindType::FindBySubjectName, primaryValue, secondaryValue, findValue);
            expect(error.IsSuccess()) << fatal;
            expect(findValue->Secondary() != nullptr) << fatal;

            std::pair<std::wstring, std::wstring> values = findValue->ToStrings();
            Trace.WriteInfo(TraceType, "first = {0}, second = {1}", values.first, values.second);
            expect(values.first == primaryValue) << fatal;
            expect(values.second == secondaryValue) << fatal;
        }

        Trace.WriteInfo(TraceType, "testing conversion 3");
        {
            X509FindValue::SPtr findValue;
            std::wstring const primaryValue = L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f1";
            std::wstring const secondaryValue = L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff f2";
            auto error = X509FindValue::Create(X509FindType::FindByThumbprint, primaryValue, secondaryValue, findValue);
            expect(error.IsSuccess()) << fatal;
            expect(findValue->Secondary() != nullptr) << fatal;

            std::pair<std::wstring, std::wstring> values = findValue->ToStrings();
            Trace.WriteInfo(TraceType, "first = {0}, second = {1}", values.first, values.second);

            Thumbprint t1;
            error = t1.Initialize(primaryValue);
            expect(error.IsSuccess()) << fatal;
            Thumbprint t1Converted;
            error = t1Converted.Initialize(values.first);
            expect(error.IsSuccess()) << fatal;
            expect(t1 == t1Converted) << fatal;

            Thumbprint t2;
            error = t2.Initialize(secondaryValue);
            expect(error.IsSuccess()) << fatal;
            Thumbprint t2Converted;
            error = t2Converted.Initialize(values.second);
            expect(error.IsSuccess()) << fatal;
            expect(t2 == t2Converted) << fatal;
        }

        Trace.WriteInfo(TraceType, "testing secondary subject name");
        {
            std::wstring commonNameExpected = L"WinFabric-Test-SAN1-Alice";
            SecuritySettings sslSettings = TTestUtil::CreateX509Settings(
                L"CN=NoSuchNameExistOrWeFail",
                L"CN=" + commonNameExpected,
                L"AnyNonEmptyStringIsFine",
                L"");

            Trace.WriteInfo(TraceType, "sslSettings={0}", sslSettings);

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            sslSettings.ToPublicApi(heap, publicType);
            SecuritySettings fromPublicType;
            auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);

            CertContextUPtr certificate;
            error = CryptoUtility::GetCertificate(
                X509Default::StoreLocation(), 
                X509Default::StoreName(),
                fromPublicType.X509FindValue(),
                certificate);

            // Falling back on secondary only happens with credential loading
            expect(!(error.IsSuccess())) << fatal;
        }

        Trace.WriteInfo(TraceType, "testing secondary thumbprint");
        {
            std::wstring expectedThumbprintString = L"78 12 20 5a 39 d2 23 76 da a0 37 f0 5a ed e3 60 1a 7e 64 bf";
            SecuritySettings sslSettings = TTestUtil::CreateX509Settings2(
                L"ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff",
                expectedThumbprintString,
                L"AnyNonEmptyStringIsFine",
                L"");

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            sslSettings.ToPublicApi(heap, publicType);
            SecuritySettings fromPublicType;
            auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            CertContextUPtr certificate;
            error = CryptoUtility::GetCertificate(
                X509Default::StoreLocation(), 
                X509Default::StoreName(),
                fromPublicType.X509FindValue(),
                certificate);

            // Falling back on secondary only happens with credential loading
            expect(!(error.IsSuccess())) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SslEqualityTest3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring certCName = L"WinFabric-Test-SAN1-Alice";
        std::wstring certIssuerName = L"WinFabric-Test-TA-CA";
        Trace.WriteInfo(TraceType, "only add issuer stores");
        {
            SecurityConfig::X509NameMap remoteNames;
            remoteNames.Add(certCName, L"");

            SecurityConfig::IssuerStoreKeyValueMap issuerMap;
            issuerMap.Add(certIssuerName, L"Root");

            SecuritySettings fromConfig = TTestUtil::CreateX509Settings(L"CN=LocalCommonName", remoteNames, issuerMap);
            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            SecuritySettings sslSettings = fromConfig;
            expect(sslSettings == fromConfig) << fatal;
        }
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SslEqualityTest2()
    {
        std::wstring thumbprintStr1 = L"b3 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62";
        std::wstring thumbprintStr11 = L"b3449b018d0f6839a2c5d62b5b6c6ac822b6f662";
        std::wstring thumbprintStr2 = L"b4 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62";
        std::wstring thumbprintStr3 = L"85 37 1c a6 e5 50 14 3d ce 28 03 47 1b de 3a 09 e8 f8 77 0f";

        Thumbprint thumbprint1;
        expect(thumbprint1.Initialize(thumbprintStr1).IsSuccess()) << fatal;
        expect(thumbprint1 == thumbprint1) << fatal;
        {
            Thumbprint thumbprintTmp(thumbprint1);
            expect(thumbprintTmp == thumbprint1) << fatal;

            Thumbprint thumbprintTmp2(std::move(thumbprintTmp));
            expect(thumbprintTmp2 == thumbprint1) << fatal;
            expect(!(thumbprintTmp2 == thumbprintTmp)) << fatal;

            Thumbprint thumbprintTmp3;
            expect(thumbprintTmp3.Initialize(wformatString(thumbprintTmp2)).IsSuccess()) << fatal;
            expect(thumbprintTmp3 == thumbprint1) << fatal;
        }

        Thumbprint thumbprint11;
        {
            Thumbprint thumbprintTmp3;
            expect(thumbprintTmp3.Initialize(thumbprintStr11).IsSuccess()) << fatal;
            thumbprint11 = thumbprintTmp3;
            expect(thumbprint11 == thumbprintTmp3) << fatal;
        }
        expect(thumbprint1 == thumbprint11) << fatal;

        Thumbprint thumbprint2;
        {
            Thumbprint thumbprintTmp4;
            expect(thumbprintTmp4.Initialize(thumbprintStr2).IsSuccess()) << fatal;
            thumbprint2 = std::move(thumbprintTmp4);
            expect(!(thumbprint2 == thumbprintTmp4)) << fatal;
        }
        expect(!(thumbprint1 == thumbprint2)) << fatal;

        Thumbprint::SPtr thumbprint3;
        auto error = Thumbprint::Create(thumbprintStr3, thumbprint3);
        expect(error.IsSuccess()) << fatal;
        expect(!(*thumbprint3 == thumbprint1)) << fatal;
        expect(!(*thumbprint3 == thumbprint2)) << fatal;

        // Test ThumbprintSet
        ThumbprintSet thumbprintSet;
        expect(thumbprintSet.Add(thumbprintStr1).IsSuccess()) << fatal;
        expect(thumbprintSet.Value().size() == 1) << fatal;
        expect(thumbprintSet.Contains(thumbprint1)) << fatal;
        expect(thumbprintSet.Contains(thumbprint11)) << fatal;
        expect(!(thumbprintSet.Contains(thumbprint2))) << fatal;
        expect(!(thumbprintSet.Contains(*thumbprint3))) << fatal;
        expect(thumbprintSet.Add(thumbprintStr11).IsSuccess()) << fatal;
        expect(thumbprintSet.Add(thumbprintStr2).IsSuccess()) << fatal;
        expect(thumbprintSet.Contains(thumbprint2)) << fatal;
        expect(!(thumbprintSet.Contains(*thumbprint3))) << fatal;
        expect(thumbprintSet.Add(thumbprintStr3).IsSuccess()) << fatal;
        expect(thumbprintSet.Contains(*thumbprint3)) << fatal;

        // Test on SSL settings
        SecuritySettings sslSettings0 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice", L"RemoteName", thumbprintStr1);

        SecuritySettings sslSettings = sslSettings0;
        expect(sslSettings == sslSettings0) << fatal;

        expect(sslSettings.RemoteX509Names().Size() == 1) << fatal;
        auto thumbprint1SPtr = std::make_shared<Thumbprint>(thumbprint1);
        expect(sslSettings.RemoteX509Names().CBegin()->second.Contains(thumbprint1SPtr)) << fatal;
        auto thumbprint2SPtr = std::make_shared<Thumbprint>(thumbprint2);
        expect(!sslSettings.RemoteX509Names().CBegin()->second.Contains(thumbprint2SPtr)) << fatal;

        SecuritySettings sslSettings2 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice", L"RemoteName", thumbprintStr11);
        expect(sslSettings2 == sslSettings0) << fatal;

        SecuritySettings sslSettings3 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice", L"RemoteName", thumbprintStr2);
        expect(sslSettings3 != sslSettings0) << fatal;
        expect(sslSettings3 != sslSettings2) << fatal;

        SecuritySettings sslSettings4 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"RemoteName",
            thumbprintStr11 + L"," + thumbprintStr3);

        expect(sslSettings4 != sslSettings0) << fatal;
        expect(sslSettings4 != sslSettings2) << fatal;
        expect(sslSettings4 != sslSettings3) << fatal;

        SecuritySettings sslSettings5 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"RemoteName",
            thumbprintStr1);

        SecuritySettings sslSettings6 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"RemoteName",
            thumbprintStr2);

        expect(sslSettings5 != sslSettings6) << fatal;

        SecuritySettings sslSettings7 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"rn1,rn2,rn3",
            thumbprintStr1);

        SecuritySettings sslSettings8 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"rn2,rn1,rn3",
            thumbprintStr11);

        expect(sslSettings7 == sslSettings8) << fatal;

        // Test on claims settings
        SecuritySettings claimsSettings;
        expect(SecuritySettings::CreateClaimTokenClient(L"t1=v1", thumbprintStr1, L"someName", L"", wformatString(ProtectionLevel::EncryptAndSign), claimsSettings).IsSuccess()) << fatal;

        // Test on Kerberos settings
        SecuritySettings kerbSettings;
        expect(SecuritySettings::CreateKerberos(L"someSpn", L"someClient", wformatString(ProtectionLevel::EncryptAndSign), kerbSettings).IsSuccess()) << fatal;
    }

    void Cases::RoleClaimsTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings::RoleClaims rc1;
        rc1.AddClaim(L"t1", L"v1");
        rc1.AddClaim(L"t1", L"V2");
        rc1.AddClaim(L"T2", L"v3");
        rc1.AddClaim(L"t1", L"v1");
        Trace.WriteInfo(TraceType, "rc1: {0}", rc1);

        SecuritySettings::RoleClaims rc2;
        rc2.AddClaim(L"t2", L"V3");
        rc2.AddClaim(L"T1", L"v2");
        rc2.AddClaim(L"t1", L"v1");
        Trace.WriteInfo(TraceType, "rc2: {0}", rc2);

        expect(rc1 == rc2) << fatal;

        SecuritySettings::RoleClaims rc3;
        rc3.AddClaim(L"t1", L"V2");
        rc3.AddClaim(L"T2", L"v3");
        Trace.WriteInfo(TraceType, "rc3: {0}", rc3);

        expect(rc1 != rc3) << fatal;
        expect(rc2 != rc3) << fatal;

        SecuritySettings::RoleClaims rc4;
        rc4.AddClaim(L"t2", L"v2");
        Trace.WriteInfo(TraceType, "rc4: {0}", rc4);

        SecuritySettings::RoleClaims rcNull1;
        Trace.WriteInfo(TraceType, "rcNull1: {0}", rcNull1);
        SecuritySettings::RoleClaims rcNull2;
        Trace.WriteInfo(TraceType, "rcNull2: {0}", rcNull2);

        expect(rcNull1 == rcNull2) << fatal;
        expect(rcNull1 != rc1) << fatal;
        expect(rcNull1 != rc2) << fatal;
        expect(rcNull1 != rc3) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::RoleClaimsOrListTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings::RoleClaims rc1;
        rc1.AddClaim(L"t1", L"v1");
        rc1.AddClaim(L"t2", L"v2");

        SecuritySettings::RoleClaimsOrList roleClaimsOrList;
        roleClaimsOrList.AddRoleClaims(rc1);
        Trace.WriteInfo(TraceType, "added rc1({0}), roleClaimsOrList: {1}", rc1, roleClaimsOrList);
        expect(roleClaimsOrList.Value().size() == 1) << fatal;

        roleClaimsOrList.AddRoleClaims(rc1);
        Trace.WriteInfo(TraceType, "added rc1({0}) again, roleClaimsOrList: {0}", rc1, roleClaimsOrList);
        expect(roleClaimsOrList.Value().size() == 1) << fatal;

        SecuritySettings::RoleClaims rc2;
        rc2.AddClaim(L"t2", L"V2");
        roleClaimsOrList.AddRoleClaims(rc2);
        Trace.WriteInfo(TraceType, "added rc2({0}), roleClaimsOrList: {1}", rc2, roleClaimsOrList);
        expect(roleClaimsOrList.Value().size() == 1) << fatal;

        SecuritySettings::RoleClaims rc3;
        rc3.AddClaim(L"T1", L"v1");
        rc3.AddClaim(L"T2", L"V2");
        rc3.AddClaim(L"T3", L"V3");
        roleClaimsOrList.AddRoleClaims(rc3);
        Trace.WriteInfo(TraceType, "added rc3({0}), roleClaimsOrList: {1}", rc3, roleClaimsOrList);
        expect(roleClaimsOrList.Value().size() == 1) << fatal;

        SecuritySettings::RoleClaims rc4;
        rc4.AddClaim(L"t4", L"v4");
        rc4.AddClaim(L"t3", L"v3");
        roleClaimsOrList.AddRoleClaims(rc4);
        Trace.WriteInfo(TraceType, "added rc4({0}), roleClaimsOrList: {1}", rc4, roleClaimsOrList);
        expect(roleClaimsOrList.Value().size() == 2) << fatal;

        SecuritySettings::RoleClaimsOrList roleClaimsOrList2;
        roleClaimsOrList2.AddRoleClaims(rc4);
        roleClaimsOrList2.AddRoleClaims(rc1);
        Trace.WriteInfo(TraceType, "roleClaimsOrList2: {0}", roleClaimsOrList2);
        expect(roleClaimsOrList2.Value().size() == 2) << fatal;
        expect(roleClaimsOrList != roleClaimsOrList2) << fatal;

        roleClaimsOrList2.AddRoleClaims(rc2);
        Trace.WriteInfo(TraceType, "added rc2({0}), roleClaimsOrList2: {1}", rc2, roleClaimsOrList2);
        expect(roleClaimsOrList == roleClaimsOrList2) << fatal;

        SecuritySettings::RoleClaims empty;
        roleClaimsOrList.AddRoleClaims(empty);
        Trace.WriteInfo(TraceType, "added empty({0}), roleClaimsOrList: {1}", empty, roleClaimsOrList);
        expect(roleClaimsOrList.Value().size() == 1) << fatal;
        expect(roleClaimsOrList.Contains(empty)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClaimsEqualityTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "client settings");
        SecuritySettings clientSettings1;
        auto error = SecuritySettings::CreateClaimTokenClient(
            L"c1=v1",
            L"",
            L"server1,server2",
            L"",
            wformatString(ProtectionLevel::EncryptAndSign),
            clientSettings1);

        expect(error.IsSuccess()) << fatal;

        SecuritySettings clientSettings2;
        error = SecuritySettings::CreateClaimTokenClient(
            L"c1=v1",
            L"",
            L"server2,SERVER1",
            L"",
            wformatString(ProtectionLevel::EncryptAndSign),
            clientSettings2);

        expect(error.IsSuccess()) << fatal;
        expect(clientSettings1 == clientSettings2) << fatal;

        SecuritySettings clientSettings3;
        error = SecuritySettings::CreateClaimTokenClient(
            L"c1=v1",
            L"",
            L"server2",
            L"",
            wformatString(ProtectionLevel::EncryptAndSign),
            clientSettings3);

        expect(error.IsSuccess()) << fatal;
        expect(clientSettings1 != clientSettings3) << fatal;

        SecuritySettings clientSettings4;
        error = SecuritySettings::CreateClaimTokenClient(
            L"c1=v1",
            L"",
            L"server1,server2,server3",
            L"",
            wformatString(ProtectionLevel::EncryptAndSign),
            clientSettings4);

        expect(error.IsSuccess()) << fatal;
        expect(clientSettings1 != clientSettings4) << fatal;

        Trace.WriteInfo(TraceType, "server settings");

        SecuritySettings serverSettings1 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice");
        error = serverSettings1.EnableClaimBasedAuthOnClients(L"c1=v1&&c2=v2||c3=v3", L"c0=v0");
        expect(error.IsSuccess()) << fatal;

        SecuritySettings serverSettings2 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice");
        error = serverSettings2.EnableClaimBasedAuthOnClients(L"c3=v3 || c2=V2 && C1=v1", L"c0=v0");
        expect(error.IsSuccess()) << fatal;
        expect(serverSettings1 == serverSettings2) << fatal;

        SecuritySettings serverSettings3 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice");
        error = serverSettings3.EnableClaimBasedAuthOnClients(L"c3=v3 || c2=v2", L"c0=v0");
        expect(error.IsSuccess()) << fatal;
        expect(serverSettings1 != serverSettings3) << fatal;
        expect(serverSettings2 != serverSettings3) << fatal;

        SecuritySettings serverSettings4 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice");
        error = serverSettings4.EnableClaimBasedAuthOnClients(L"c1=v1&&c2=v2", L"c0=v0");
        expect(error.IsSuccess()) << fatal;
        expect(serverSettings1 != serverSettings4) << fatal;
        expect(serverSettings2 != serverSettings4) << fatal;
        expect(serverSettings3 != serverSettings4) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::KerbEqualityTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings settings1;
        auto error = SecuritySettings::CreateKerberos(
            L"WindowsFabric/a.b.c",
            L"redmond\\u1,redmond\\u2",
            wformatString(ProtectionLevel::EncryptAndSign),
            settings1);

        expect(error.IsSuccess()) << fatal;

        SecuritySettings settings2;
        error = SecuritySettings::CreateKerberos(
            L"WindowsFabric/a.b.c",
            L"redmond\\U2,redmond\\u1",
            wformatString(ProtectionLevel::EncryptAndSign),
            settings2);

        expect(error.IsSuccess()) << fatal;
        expect(settings1 == settings2) << fatal;

        SecuritySettings settings3;
        error = SecuritySettings::CreateKerberos(
            L"WindowsFabric/a.b.c",
            L"redmond\\u2",
            wformatString(ProtectionLevel::EncryptAndSign),
            settings3);

        expect(error.IsSuccess()) << fatal;
        expect(settings1 != settings3) << fatal;

        SecuritySettings settings4;
        error = SecuritySettings::CreateKerberos(
            L"WindowsFabric/a.b.c",
            L"redmond\\u2,redmond\\u1,redmond\\u3",
            wformatString(ProtectionLevel::EncryptAndSign),
            settings4);

        expect(error.IsSuccess()) << fatal;
        expect(settings1 != settings4) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::SslEqualityTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        SecuritySettings settings1 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"WinFabricRing.Rings.WinFabricTestDomain.com");

        SecuritySettings settings2 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"WinFabricRing.Rings.WinFabricTestDomain.com");

        expect(settings1 == settings2) << fatal;

        SecuritySettings settings3 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"WinFabricRing.Rings.WinFabricTestDomain.com,SomethingExtra");

        expect(settings1 != settings3) << fatal;

        SecuritySettings settings4 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"SomethingExtra,WinFabricRing.Rings.WinFabricTestDomain.com");

        expect(settings3 == settings4) << fatal;

        SecuritySettings settings5 = TTestUtil::CreateX509Settings(
            L"CN=WinFabric-Test-SAN1-Alice",
            L"SomethingExtra,WinFabricRing.Rings.WinFabricTestDomain.com,Extra2");

        expect(settings3 != settings5) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::ClaimsTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        // basic test
        {
            SecuritySettings serverSecuritySettings0 = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice");

            const std::wstring claimTypes[] = {L"Type0", L"Type1"};
            const std::wstring claimValues[] = {L"Value0", L"Value1"};

            auto error = serverSecuritySettings0.EnableClaimBasedAuthOnClients(
                claimTypes[0] + L"=" + claimValues[0],
                claimTypes[1] + L"=" + claimValues[1]);

            expect(error.IsSuccess()) << fatal;

            auto serverSecuritySettings = serverSecuritySettings0;
            Trace.WriteInfo(TraceType, "serverSecuritySettings0={0}", serverSecuritySettings0);
            Trace.WriteInfo(TraceType, "serverSecuritySettings={0}", serverSecuritySettings);
            expect(serverSecuritySettings == serverSecuritySettings0) << fatal;

            SecuritySettings::RoleClaims rc0;
            rc0.AddClaim(L"type0", L"value0");
            SecuritySettings::RoleClaims rc1;
            rc1.AddClaim(L"type1", L"value1");

            expect(serverSecuritySettings.AdminClientClaims().Value().size() == 1) << fatal;

            expect(!serverSecuritySettings.AdminClientClaims().Contains(rc0)) << fatal;
            expect(serverSecuritySettings.AdminClientClaims().Contains(rc1)) << fatal;

            expect(!rc0.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;
            expect(rc1.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;

            expect(serverSecuritySettings.ClientClaims().Value().size() == 2) << fatal;

            expect(serverSecuritySettings.ClientClaims().Contains(rc0)) << fatal;
            expect(serverSecuritySettings.ClientClaims().Contains(rc1)) << fatal;

            expect(rc0.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;
            expect(rc1.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;

            SecuritySettings::RoleClaims empty;
            expect(!empty.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;
            expect(!empty.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;

            SecuritySettings::RoleClaims rc2;
            rc2.AddClaim(L"type3", L"value3");
            expect(!rc2.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;
            expect(!rc2.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;

            rc2.AddClaim(L"type0", L"value0");
            rc2.AddClaim(L"type1", L"value1");
            expect(rc2.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;
            expect(rc2.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;

            rc2.AddClaim(L"type2", L"value2");
            expect(rc2.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;
            expect(rc2.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;
        }

        // test combinations
        {
            SecuritySettings serverSecuritySettings = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice");

            auto error = serverSecuritySettings.EnableClaimBasedAuthOnClients(
                L"t1 = v1&&t2=v2 && t3 = v3 || t4 = v4 || t2 = v2 && t1 = v1 && t2=v2",
                L"t5 = v5 || t6 = v6 && t7=v7 || t2=v2 && t3=v3 && t1=v1 && t4=v4 || t5 = vv || t6 = v6 && t5 = vv");

            expect(error.IsSuccess()) << fatal;

            expect(serverSecuritySettings.AdminClientClaims().Value().size() == 4) << fatal;
            expect(serverSecuritySettings.ClientClaims().Value().size() == 5) << fatal;

            SecuritySettings::RoleClaims rc1;
            rc1.AddClaim(L"t2", L"V2");
            expect(!rc1.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;

            rc1.AddClaim(L"t1", L"v1");
            expect(rc1.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;

            rc1.AddClaim(L"tx", L"vx");
            expect(rc1.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;
            expect(!rc1.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;

            rc1.AddClaim(L"t3", L"v3");
            expect(!rc1.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;

            rc1.AddClaim(L"t4", L"v4");
            expect(rc1.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;

            rc1.AddClaim(L"ty", L"vy");
            expect(rc1.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;

            SecuritySettings::RoleClaims rc2;
            rc2.AddClaim(L"t5", L"vv");
            expect(rc1.IsInRole(serverSecuritySettings.ClientClaims())) << fatal;
            expect(rc1.IsInRole(serverSecuritySettings.AdminClientClaims())) << fatal;
        }

        // security provider negative test
        {
            SecuritySettings serverSecuritySettings;
            auto error = SecuritySettings::CreateNegotiateServer(L"", serverSecuritySettings);
            expect(error.IsSuccess()) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(
                L"ClaimType1=ClaimValue1",
                L"ClaimType2=ClaimValue2");

            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;
        }

        // negative tests with invalid claim strings
        {
            SecuritySettings serverSecuritySettings = TTestUtil::CreateX509Settings(L"CN=WinFabric-Test-SAN1-Alice");

            auto error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"||", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"||||", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"|| ||", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"&&", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"&&&&", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"&& &&", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"&&||", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L" && || ", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"||&&", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"|| &&", L"");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"t=", L"t1=v1");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"=v", L"t1=v1");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"=", L"t1=v1");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L" = ", L"t1=v1");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"= && = || =", L"t1=v1");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;

            error = serverSecuritySettings.EnableClaimBasedAuthOnClients(L"t= && =v || x=y", L"t1=v1");
            expect(error.IsError(ErrorCodeValue::InvalidArgument)) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509NameDuplicate0()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "test duplicate names without issuer pinning");
        SecurityConfig::X509NameMap nameMap;
        auto name = L"testName";
        nameMap.Add(name);
        nameMap.Add(name);

        expect(nameMap.Size() == 1) << fatal;

        auto match = nameMap.Find(name);
        expect(match != nameMap.CEnd()) << fatal;
        expect(match->second.IsEmpty()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509NameDuplicate1()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "test duplicate names, one with issuer pinning, one without issuer");
        SecurityConfig::X509NameMap nameMap;
        auto name = L"testName";
        auto issuerCertThumbprint = L"99 88 77 66 55 44 33 22 11 00 aa bb cc dd ee ff 00 11 22 33";
        nameMap.Add(name, issuerCertThumbprint);
        nameMap.Add(name);

        expect(nameMap.Size() == 1) << fatal;

        auto match = nameMap.Find(name);
        expect(match != nameMap.CEnd()) << fatal;
        expect(match->second.IsEmpty()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509NameDuplicate2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "test duplicate names, one with issuer pinning, one without");

        SecurityConfig::X509NameMap nameMap;
        auto name = L"testName";
        nameMap.Add(name);
        auto issuerCertThumbprint = L"99 88 77 66 55 44 33 22 11 00 aa bb cc dd ee ff 00 11 22 33";
        nameMap.Add(name, issuerCertThumbprint);

        expect(nameMap.Size() == 1) << fatal;

        auto match = nameMap.Find(name);
        expect(match != nameMap.CEnd()) << fatal;
        expect(match->second.IsEmpty()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509NameDuplicate3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "test duplicate names, both with the same issuer pinning");

        SecurityConfig::X509NameMap nameMap;
        auto name = L"testName";
        auto issuerCertThumbprint = L"99 88 77 66 55 44 33 22 11 00 aa bb cc dd ee ff 00 11 22 33";
        nameMap.Add(name, issuerCertThumbprint);
        nameMap.Add(name, issuerCertThumbprint);

        expect(nameMap.Size() == 1) << fatal;

        auto match = nameMap.Find(name);
        expect(match != nameMap.CEnd()) << fatal;
        expect(match->second.Size() == 1) << fatal;

        Thumbprint::SPtr thumbprint;
        auto error = Thumbprint::Create(issuerCertThumbprint, thumbprint);
        expect(error.IsSuccess()) << fatal;
        expect(match->second.Contains(thumbprint)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::X509NameDuplicate4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Trace.WriteInfo(TraceType, "test duplicate names, both with different issuer pinning");

        SecurityConfig::X509NameMap nameMap;
        auto name = L"testName";
        auto issuerCertThumbprint1 = L"99 88 77 66 55 44 33 22 11 00 aa bb cc dd ee ff 00 11 22 33";
        nameMap.Add(name, issuerCertThumbprint1);

        auto issuerCertThumbprint2 = L"aa 88 77 66 55 44 33 22 11 00 aa bb cc dd ee ff 00 11 22 bb";
        nameMap.Add(name, issuerCertThumbprint2);

        expect(nameMap.Size() == 1) << fatal;

        auto match = nameMap.Find(name);
        expect(match != nameMap.CEnd()) << fatal;
        expect(match->second.Size() == 2) << fatal;

        Thumbprint::SPtr thumbprint1;
        auto error = Thumbprint::Create(issuerCertThumbprint1, thumbprint1);
        expect(error.IsSuccess()) << fatal;
        expect(match->second.Contains(thumbprint1)) << fatal;

        Thumbprint::SPtr thumbprint2;
        error = Thumbprint::Create(issuerCertThumbprint2, thumbprint2);
        expect(error.IsSuccess()) << fatal;
        expect(match->second.Contains(thumbprint2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"SecuritySettingsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "SecuritySettingsSuite/FindByExtensionTest"_test = [] { Cases().FindByExtensionTest(); };
        "SecuritySettingsSuite/RoundTripTest0"_test = [] { Cases().RoundTripTest0(); };
        "SecuritySettingsSuite/RoundTripTest1"_test = [] { Cases().RoundTripTest1(); };
        "SecuritySettingsSuite/RoundTripTest2"_test = [] { Cases().RoundTripTest2(); };
        "SecuritySettingsSuite/RoundTripTest3"_test = [] { Cases().RoundTripTest3(); };
        "SecuritySettingsSuite/RoundTripTest4"_test = [] { Cases().RoundTripTest4(); };
        "SecuritySettingsSuite/RoundTripTest5"_test = [] { Cases().RoundTripTest5(); };
        "SecuritySettingsSuite/RoundTripTest6"_test = [] { Cases().RoundTripTest6(); };
        "SecuritySettingsSuite/RoundTripTest7"_test = [] { Cases().RoundTripTest7(); };
        "SecuritySettingsSuite/RoundTripTest8"_test = [] { Cases().RoundTripTest8(); };
        "SecuritySettingsSuite/RoundTripTest9"_test = [] { Cases().RoundTripTest9(); };
        "SecuritySettingsSuite/ThumprintNullTest"_test = [] { Cases().ThumprintNullTest(); };
        "SecuritySettingsSuite/RoundTripTest9_2"_test = [] { Cases().RoundTripTest9_2(); };
        "SecuritySettingsSuite/RoundTripTest10"_test = [] { Cases().RoundTripTest10(); };
        "SecuritySettingsSuite/RoundTripTest10_2"_test = [] { Cases().RoundTripTest10_2(); };
        "SecuritySettingsSuite/RoundTripTest10_3"_test = [] { Cases().RoundTripTest10_3(); };
        "SecuritySettingsSuite/X509NameMapTest"_test = [] { Cases().X509NameMapTest(); };
        "SecuritySettingsSuite/X509NameMapTest2"_test = [] { Cases().X509NameMapTest2(); };
        "SecuritySettingsSuite/FromPublicApiTest"_test = [] { Cases().FromPublicApiTest(); };
        "SecuritySettingsSuite/FromPublicApiTestWithIssuers"_test = [] { Cases().FromPublicApiTestWithIssuers(); };
        "SecuritySettingsSuite/PublicApiTestWithNullThumbprint"_test = [] { Cases().PublicApiTestWithNullThumbprint(); };
#ifdef PLATFORM_UNIX
        "SecuritySettingsSuite/FromPublicApiTest2"_test = [] { Cases().FromPublicApiTest2(); };
        "SecuritySettingsSuite/FromPublicApiTest2WithIssuers"_test = [] { Cases().FromPublicApiTest2WithIssuers(); };
        "SecuritySettingsSuite/IssuerStoreKeyValueMap_MatchTest"_test = [] { Cases().IssuerStoreKeyValueMap_MatchTest(); };
#endif
#ifdef PLATFORM_UNIX
#else
        "SecuritySettingsSuite/X509NameMapTest_IssuerPinning_PubKeyOrThumbprint"_test = [] { Cases().X509NameMapTest_IssuerPinning_PubKeyOrThumbprint(); };
        "SecuritySettingsSuite/IssuerStoreKeyValueMap_MatchTest"_test = [] { Cases().IssuerStoreKeyValueMap_MatchTest(); };
        "SecuritySettingsSuite/IssuerStoreKeyValueMap_MatchTest2"_test = [] { Cases().IssuerStoreKeyValueMap_MatchTest2(); };
        "SecuritySettingsSuite/IssuerStoreKeyValueMap_MatchTest3"_test = [] { Cases().IssuerStoreKeyValueMap_MatchTest3(); };
        "SecuritySettingsSuite/IssuerStoreKeyValueMap_MatchTest4"_test = [] { Cases().IssuerStoreKeyValueMap_MatchTest4(); };
#endif
        "SecuritySettingsSuite/X509FindValueSecondaryTests"_test = [] { Cases().X509FindValueSecondaryTests(); };
        "SecuritySettingsSuite/SslEqualityTest3"_test = [] { Cases().SslEqualityTest3(); };
        "SecuritySettingsSuite/SslEqualityTest2"_test = [] { Cases().SslEqualityTest2(); };
        "SecuritySettingsSuite/RoleClaimsTest"_test = [] { Cases().RoleClaimsTest(); };
        "SecuritySettingsSuite/RoleClaimsOrListTest"_test = [] { Cases().RoleClaimsOrListTest(); };
        "SecuritySettingsSuite/ClaimsEqualityTest"_test = [] { Cases().ClaimsEqualityTest(); };
        "SecuritySettingsSuite/KerbEqualityTest"_test = [] { Cases().KerbEqualityTest(); };
        "SecuritySettingsSuite/SslEqualityTest"_test = [] { Cases().SslEqualityTest(); };
        "SecuritySettingsSuite/ClaimsTest"_test = [] { Cases().ClaimsTest(); };
        "SecuritySettingsSuite/X509NameDuplicate0"_test = [] { Cases().X509NameDuplicate0(); };
        "SecuritySettingsSuite/X509NameDuplicate1"_test = [] { Cases().X509NameDuplicate1(); };
        "SecuritySettingsSuite/X509NameDuplicate2"_test = [] { Cases().X509NameDuplicate2(); };
        "SecuritySettingsSuite/X509NameDuplicate3"_test = [] { Cases().X509NameDuplicate3(); };
        "SecuritySettingsSuite/X509NameDuplicate4"_test = [] { Cases().X509NameDuplicate4(); };
    };
    }

    void SecuritySettingsTest::RoundTripTest(
        std::wstring const & certIssuerThumbprints,
        std::wstring const & remoteCertThumbprnits,
        std::wstring const & findValueSecondary,
        X509FindType::Enum findType)
    {
        {
            SecuritySettings fromConfig = TTestUtil::CreateX509SettingsForRoundTripTest(
                certIssuerThumbprints,
                remoteCertThumbprnits,
                findValueSecondary,
                findType);

            Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);

            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            fromConfig.ToPublicApi(heap, publicType);

            SecuritySettings fromPublicType;
            auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig == fromPublicType) << fatal;
        }

        {
            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            {
                // create fromConfig in inner scope to detect missing memory allocation in ToPublicApi
                SecuritySettings fromConfig = TTestUtil::CreateX509SettingsForRoundTripTest(
                    certIssuerThumbprints,
                    remoteCertThumbprnits,
                    findValueSecondary,
                    findType);

                Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);
                fromConfig.ToPublicApi(heap, publicType);
            }

            SecuritySettings fromPublicType;
            auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            SecuritySettings fromConfig2 = TTestUtil::CreateX509SettingsForRoundTripTest(
                certIssuerThumbprints,
                remoteCertThumbprnits,
                findValueSecondary,
                findType);

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig2 == fromPublicType) << fatal;
        }

        {
            FABRIC_SECURITY_CREDENTIALS publicType = {};
            ScopedHeap heap;
            SecuritySettings fromConfig2;
            {
                // create fromConfig in inner scope to detect missing memory allocation in ToPublicApi
                SecuritySettings fromConfig = TTestUtil::CreateX509SettingsForRoundTripTest(
                    certIssuerThumbprints,
                    remoteCertThumbprnits,
                    findValueSecondary,
                    findType);

                fromConfig2 = fromConfig;

                Trace.WriteInfo(TraceType, "FromConfiguration={0}", fromConfig);
                fromConfig.ToPublicApi(heap, publicType);
            }

            SecuritySettings fromPublicType;
            auto error = SecuritySettings::FromPublicApi(publicType, fromPublicType);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo(TraceType, "FromPublicApi={0}", fromPublicType);
            expect(fromConfig2 == fromPublicType) << fatal;
        }
    }
}
