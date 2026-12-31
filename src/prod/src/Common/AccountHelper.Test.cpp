// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AccountHelper.h"
#include "Common/CryptoUtility.h"
#include "Common/Guid.h"
#include "Common/SecureString.h"
#include "Common/Thumbprint.h"
#include "Common/TimeSpan.h"

#include "Common/CryptoTest.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

namespace Common
{
    class AccountHelperTest
    {
    public:
        static void TraceAccountNames(std::map<std::wstring, std::wstring> const & accountNames);

    protected:
        SecurityTestSetup securityTestSetup_;
    };

    Common::StringLiteral const TraceType("AccountHelperSuite");
    namespace AccountHelperSuite
    {
    struct Cases : AccountHelperTest
    {
        void GeneratePwd();
        void GeneratePwdFromX509();
        void GetAccountNamesFromX509CommonName();
    };

    void Cases::GeneratePwd()
    {
        const std::wstring accountName = L"redmond\testAccount";
        const SecureString testSecret(L"test secret");
        SecureString password;
        auto error = AccountHelper::GeneratePasswordForNTLMAuthenticatedUser(
            accountName,
            testSecret,
            password); 

        Trace.WriteInfo(TraceType, "errorCode={0}, password='{1}'", error, password);
        expect(error.IsSuccess()) << fatal;
        expect(!password.IsEmpty()) << fatal;

        SecureString password2;
        error = AccountHelper::GeneratePasswordForNTLMAuthenticatedUser(
            accountName,
            testSecret,
            password2); 

        Trace.WriteInfo(TraceType, "errorCode={0}, password2='{1}'", error, password2);
        expect(error.IsSuccess()) << fatal;
        expect(password == password2) << fatal;
    }

    void Cases::GeneratePwdFromX509()
    {
        InstallTestCertInScope testCert;
        
        const std::wstring accountName = L"redmond\testAccount";
        const SecureString testSecret(L"test secret");
        SecureString password;
        auto error = AccountHelper::GeneratePasswordForNTLMAuthenticatedUser(
            accountName,
            testSecret,
            X509Default::StoreLocation(),
            X509Default::StoreName(),
            testCert.Thumbprint()->ToStrings().first,
            password); 

        Trace.WriteInfo(TraceType, "errorCode={0}, password='{1}'", error, password);
        expect(error.IsSuccess()) << fatal;
        expect(!password.IsEmpty()) << fatal;

        SecureString password2;
        error = AccountHelper::GeneratePasswordForNTLMAuthenticatedUser(
            accountName,
            testSecret,
            X509Default::StoreLocation(),
            X509Default::StoreName(),
            testCert.Thumbprint()->ToStrings().first,
            password2); 

        Trace.WriteInfo(TraceType, "errorCode={0}, password2='{1}'", error, password2);
        expect(error.IsSuccess()) << fatal;
        expect(password == password2) << fatal;
    }

    void Cases::GetAccountNamesFromX509CommonName()
    {
        // Install a certificate with a specified common name
        std::wstring commonName = wformatString("GetCnAccountNamesTest{0}", Guid::NewGuid());
        std::wstring subjectName = L"CN=" + commonName;
        InstallTestCertInScope testCert(subjectName);

        std::wstring actualCommonName;
        auto error = CryptoUtility::GetCertificateCommonName(
            testCert.CertContext(),
            actualCommonName);
        expect(error.IsSuccess()) << fatal;
        expect(testCert.SubjectName() == subjectName) << fatal;
        expect(commonName == actualCommonName) << fatal;

        std::map<std::wstring, std::wstring> accountNames;
        error = AccountHelper::GetAccountNamesWithCertificateCommonName(
            commonName,
            testCert.StoreLocation(),
            testCert.StoreName(),
            true /*generateV1Account*/,
            accountNames);
        expect(error.IsSuccess()) << fatal;

        TraceAccountNames(accountNames);
        
        // Expect one certificate for V1, one for V2, with the thumbprint equal to the testCert's thumbprint
        expect(accountNames.size() == 2u) << fatal;

        Thumbprint::SPtr thumbprint = testCert.Thumbprint();
        std::wstring expectedThumbprint = wformatString(thumbprint);

        for (auto const & accountName : accountNames)
        {
            std::wstring actualThumbprint = accountName.second;
            Trace.WriteInfo(TraceType, "GetAccountNamesFromX509CommonName: Verify expectedThumbprint {0} equals actual {1}", expectedThumbprint, actualThumbprint);
            expect(expectedThumbprint == actualThumbprint) << fatal;
        }

        //
        // Install one more certificate with the same common name
        //
        InstallTestCertInScope testCert2(subjectName);
        std::map<std::wstring, std::wstring> accountNames2;
        error = AccountHelper::GetAccountNamesWithCertificateCommonName(
            commonName,
            testCert2.StoreLocation(),
            testCert2.StoreName(),
            false,
            accountNames2);
        expect(error.IsSuccess()) << fatal;

        TraceAccountNames(accountNames2);
        
        // V1 accounts are not generated, so expect 2 accounts using the new formats for the 2 certificates.
        expect(accountNames2.size() == 2) << fatal;

        std::wstring expectedThumbprint2 = wformatString(testCert2.Thumbprint());
        {
            auto it = std::find_if(accountNames2.begin(), accountNames2.end(),
                [expectedThumbprint](auto const & entry) { return expectedThumbprint == entry.second; });
            expect(it != accountNames2.end()) << fatal;
            auto it2 = std::find_if(accountNames2.begin(), accountNames2.end(),
                [expectedThumbprint2](auto const & entry) { return expectedThumbprint2 == entry.second; });
            expect(it2 != accountNames2.end()) << fatal;
        }

        //
        // Install a new certificate with expiration date higher than max supported of 2049. The expiration date is truncated.
        //
        InstallTestCertInScope testCert3(subjectName, nullptr, TimeSpan::FromHours(24 * 365 * 100) /*100 years*/);
        std::map<std::wstring, std::wstring> accountNames3;
        error = AccountHelper::GetAccountNamesWithCertificateCommonName(
            commonName,
            testCert3.StoreLocation(),
            testCert3.StoreName(),
            false /*generateV1Account*/,
            accountNames3);
        expect(error.IsSuccess()) << fatal;

        TraceAccountNames(accountNames3);

        // V1 accounts are not generated, so expect 3 accounts using the new formats for the 3 certificates.
        expect(accountNames3.size() == 3) << fatal;

        std::wstring expectedThumbprint3 = wformatString(testCert3.Thumbprint());
        {
            auto it = std::find_if(accountNames3.begin(), accountNames3.end(),
                [expectedThumbprint](auto const & entry) { return expectedThumbprint == entry.second; });
            expect(it != accountNames3.end()) << fatal;
            auto it2 = std::find_if(accountNames3.begin(), accountNames3.end(),
                [expectedThumbprint2](auto const & entry) { return expectedThumbprint2 == entry.second; });
            expect(it2 != accountNames3.end()) << fatal;
            auto it3 = std::find_if(accountNames3.begin(), accountNames3.end(),
                [expectedThumbprint3](auto const & entry) { return expectedThumbprint3 == entry.second; });
            expect(it3 != accountNames3.end()) << fatal;
        }

        testCert.Uninstall();
        testCert2.Uninstall();
        testCert3.Uninstall();
    }

    static const boost::ut::suite<"AccountHelperSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "AccountHelperSuite/GeneratePwd"_test = [] { Cases().GeneratePwd(); };
        "AccountHelperSuite/GeneratePwdFromX509"_test = [] { Cases().GeneratePwdFromX509(); };
        "AccountHelperSuite/GetAccountNamesFromX509CommonName"_test = [] { Cases().GetAccountNamesFromX509CommonName(); };
    };
    }
} 


void AccountHelperTest::TraceAccountNames(
    std::map<std::wstring, std::wstring> const & accountNames)
{
    std::wstring traceInfo;
    StringWriter writer(traceInfo);
    for (auto const & entry : accountNames)
    {
        writer.Write("{0} - {1} ", entry.first, entry.second);
    }

    Trace.WriteInfo(TraceType, "GetAccountNamesFromX509CommonName: Found {0} account names: {1}", accountNames.size(), traceInfo);
}
