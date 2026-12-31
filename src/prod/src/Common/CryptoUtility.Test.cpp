// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTimeInterop.h"
#include "Common/ComBaseImports.h"
import opensf.fabriccommon;
import opensf.win32.certificates;
#include "Common/CryptoUtility.h"
#include <cstdio>
#include <ktl.h>
#include <pwd.h>
#include <stddef.h>
#include <unistd.h>
#include "Common/Atomics.h"
#include "Common/ByteBuffer.h"
#include "Common/CryptoBitBlob.h"
#include "Common/CryptoUtility.Linux.h"
#include "Common/DateTime.h"
#include "Common/Environment.h"
#include "Common/ErrorCodeValue.h"
#include "Common/FabricSerializer.h"
#include "Common/File.h"
#include "Common/Guid.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/SecureString.h"
#include "Common/SecurityConfig.h"
#include "Common/Threadpool.h"
#include "Common/Thumbprint.h"
#include "Common/Types.h"
#include "Common/WaitHandle.h"
#include "Common/X509FindType.h"
#include "Common/X509FindValue.h"
#include "Common/X509PubKey.h"

#include "Common/TimeSpan.h"
#include "Common/ExpiringSet.h"
#include "Common/CryptoTest.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

std::wstring const TestCertCN = L"WinFabricCryptoUtilityTestCertCN";

namespace Common
{
    class CryptoUtilityTest
    {
    protected:
        void InstallTest();
        std::wstring GetNewCommonName();
        bool CreateAndVerfiyCertificateThumbprint(std::wstring const subjectName, X509FindValue::SPtr findValue);
        bool VerfiyCertificateThumbprint(
            X509FindValue::SPtr const & findValue,
            std::wstring const & expectedThumbprintStr,
            std::wstring const & x509Path = L"");

        bool VerfiyCertificateThumbprint(CertContext* loadedCert, std::wstring const expectedThumbprintStr);

        SecurityTestSetup securityTestSetup_;
    };

    Common::StringLiteral const TraceType("CryptoSuite");
    namespace CryptoSuite
    {
    struct Cases : CryptoUtilityTest
    {
        void InstallPem();
        void InstallCrtPrv();
        void PublicKey();
        void LoadCertificateByThumbprint();
        void LoadCertificateBySubjectName();
        void LoadCertificateByCommonName();
        void MatchCountTest();
        void EncryptTestInternal();
        void EncryptTest();
        void LoadCertificateByAltSubjectName();
        void ValidPeriod();
        void EncryptTest_SetAlgorithm();
        void EncryptTest_CertFile();
        void CreateSelfSignedCertificate_Keyset();
        void CrlOfflineErrCacheBasic();
        void CrlOfflineErrCacheOverflow();
        void CrlOfflineErrCacheRemove();
        void CrlOfflineErrCacheConcurrent();
        void CryptoBitBlobTest();
    };

#ifdef PLATFORM_UNIX

    void Cases::InstallPem()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto& config = SecurityConfig::GetConfig();
        auto saved1 = config.X509InstallExtension;
        config.X509InstallExtension = ".pem";
        auto saved2 = config.PrivateKeyInstallExtension;
        config.PrivateKeyInstallExtension = ".pem";
        KFinally([&config, saved1, saved2] { config.X509InstallExtension = saved1; config.PrivateKeyInstallExtension = saved2; }); 

        InstallTest();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::InstallCrtPrv()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto& config = SecurityConfig::GetConfig();
        auto saved1 = config.X509InstallExtension;
        config.X509InstallExtension = ".crt";
        auto saved2 = config.PrivateKeyInstallExtension;
        config.PrivateKeyInstallExtension = ".prv";
        KFinally([&config, saved1, saved2] { config.X509InstallExtension = saved1; config.PrivateKeyInstallExtension = saved2; }); 

        InstallTest();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    void Cases::PublicKey()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        InstallTestCertInScope cert1;
        InstallTestCertInScope cert2(
            L"",
            nullptr,
            InstallTestCertInScope::DefaultCertExpiry(),
            X509Default::StoreName(),
            L"CryptoSuite.PublicKey.second");

        X509PubKey key1(cert1.CertContext());
        Trace.WriteInfo(TraceType, "key1 long format = {0:l}", key1);
        Trace.WriteInfo(TraceType, "key1 = {0}", key1);

        X509PubKey key1dup(cert1.CertContext());
        Trace.WriteInfo(TraceType, "key1dup = {0}", key1dup);

        expect(key1 == key1dup) << fatal;
        expect(!(key1 < key1dup)) << fatal;
        expect(!(key1dup < key1)) << fatal;

        X509PubKey key2(cert2.CertContext());
        Trace.WriteInfo(TraceType, "key2 = {0}", key2);

        expect(!(key1 == key2)) << fatal;
        if (key1 < key2) expect(!(key2 < key1)) << fatal;
        if (key2 < key1) expect(!(key1 < key2)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::LoadCertificateByThumbprint()
    {
        std::wstring commonName = GetNewCommonName();
        std::wstring subjectName = (L"CN=" + commonName);
        InstallTestCertInScope testCert(subjectName);

        auto thumbprintStr = testCert.Thumbprint()->ToStrings().first;
        X509FindValue::SPtr findValue;
        auto error = X509FindValue::Create(X509FindType::FindByThumbprint, thumbprintStr, findValue);
        expect(error.IsSuccess()) << fatal;
        expect(VerfiyCertificateThumbprint(findValue, thumbprintStr)) << fatal;

        Thumbprint copy(*testCert.Thumbprint());
        Thumbprint moved(std::move(copy));
        auto const & blob = *static_cast<CRYPT_HASH_BLOB const *>(moved.Value());
        expect(blob.cbData == testCert.Thumbprint()->HashSizeInBytes());
        expect(reinterpret_cast<std::byte const *>(blob.pbData) == moved.Hash() && moved.Hash() != testCert.Thumbprint()->Hash());
        expect(moved.PrimaryToString() == thumbprintStr);
    }

    void Cases::LoadCertificateBySubjectName()
    {
        std::wstring commonName = GetNewCommonName();
        std::wstring subjectName = (L"CN=" + commonName);

        X509FindValue::SPtr findValue;
        auto error = X509FindValue::Create(X509FindType::FindBySubjectName, subjectName, findValue);
        expect(error.IsSuccess()) << fatal;
        expect(CreateAndVerfiyCertificateThumbprint(subjectName, findValue)) << fatal;
    }

    void Cases::LoadCertificateByCommonName()
    {
        std::wstring commonName = GetNewCommonName();
        std::wstring subjectName = (L"CN=" + commonName);

        X509FindValue::SPtr findValue;
        auto error = X509FindValue::Create(X509FindType::FindBySubjectName, commonName, findValue);
        expect(error.IsSuccess()) << fatal;
        expect(CreateAndVerfiyCertificateThumbprint(subjectName, findValue)) << fatal;
    }

    void Cases::MatchCountTest()
    {
        std::wstring commonName = L"MatchCountTest." + Guid::NewGuid().ToString();
        std::wstring subjectName = (L"CN=" + commonName);
        InstallTestCertInScope testCert(subjectName);

        Trace.WriteInfo(TraceType, "FindBySubjectName with common name");
        {
            X509FindValue::SPtr findValue;
            auto error = X509FindValue::Create(X509FindType::FindBySubjectName, commonName, findValue);
            expect(error.IsSuccess()) << fatal;

            // Load cert using given "X509FindValue" findValue
            CertContexts loadedCerts;
            error = CryptoUtility::GetCertificate(
                X509Default::StoreLocation(),
                X509Default::StoreName(),
                findValue,
                loadedCerts);

            expect(error.IsSuccess()) << "GetCertificate call" << fatal;
            expect(loadedCerts.size() == 1) << fatal;

        }

        Trace.WriteInfo(TraceType, "FindBySubjectName with subject name");
        {
            X509FindValue::SPtr findValue;
            auto error = X509FindValue::Create(X509FindType::FindBySubjectName, subjectName, findValue);
            expect(error.IsSuccess()) << fatal;

            // Load cert using given "X509FindValue" findValue
            CertContexts loadedCerts;
            error = CryptoUtility::GetCertificate(
                X509Default::StoreLocation(),
                X509Default::StoreName(),
                findValue,
                loadedCerts);

            expect(error.IsSuccess()) << "GetCertificate call" << fatal;
            expect(loadedCerts.size() == 1) << fatal;
        }

        Trace.WriteInfo(TraceType, "FindByThumbprint");
        {
            X509FindValue::SPtr findValue;
            auto error = X509FindValue::Create(X509FindType::FindByThumbprint, testCert.Thumbprint()->PrimaryToString(), findValue);
            expect(error.IsSuccess()) << fatal;

            // Load cert using given "X509FindValue" findValue
            CertContexts loadedCerts;
            error = CryptoUtility::GetCertificate(
                X509Default::StoreLocation(),
                X509Default::StoreName(),
                findValue,
                loadedCerts);

            expect(error.IsSuccess()) << "GetCertificate call" << fatal;
            expect(loadedCerts.size() == 1) << fatal;
        }
    }

    void Cases::EncryptTestInternal() // Test with internal API
    {
        InstallTestCertInScope testCert;

        std::wstring plainText = L"The lazy fox jumped";
        std::wstring cipherText;
        auto error = CryptoUtility::EncryptText(
            plainText,
            testCert.Thumbprint()->ToStrings().first,
            X509Default::StoreName(),
            X509Default::StoreLocation(),
            nullptr,
            cipherText);

        Trace.WriteInfo(TraceType, "EncryptText returned {0}", error);
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        Trace.WriteInfo(TraceType, "ciphertext: {0}", cipherText);

        SecureString decrypted;
        error = CryptoUtility::DecryptText(cipherText, X509Default::StoreLocation(), decrypted);
        Trace.WriteInfo(TraceType, "DecryptText returned {0}", error);
        Trace.WriteInfo(TraceType, "decrypted: {0}", decrypted.GetPlaintext());
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        expect(decrypted.GetPlaintext() == plainText) << fatal;
    }

    void Cases::EncryptTest() // Test with public API
    {
        InstallTestCertInScope testCert;

        ComPointer<IFabricStringResult> encryptedResult;
        std::wstring text = L"The lazy fox jumped";
        auto hr  = ::FabricEncryptText(
            text.c_str(),
            testCert.Thumbprint()->ToStrings().first.c_str(),
            X509Default::StoreName().c_str(),
            X509Default::StoreLocation_Public(),
            nullptr,
            encryptedResult.InitializationAddress());
        
        expect(hr == 0) << fatal;

        ComPointer<IFabricStringResult> encryptedResult2;
        hr  = ::FabricEncryptText(
            text.c_str(),
            testCert.Thumbprint()->ToStrings().first.c_str(),
            X509Default::StoreName().c_str(),
            X509Default::StoreLocation_Public(),
            nullptr,
            encryptedResult2.InitializationAddress());
        
        expect(hr == 0) << fatal;

        // two identical encrypt calls should produce different results
        expect(encryptedResult->get_String() != encryptedResult2->get_String()) << fatal;
        
        ComPointer<IFabricStringResult> decryptedResult;
        hr  = ::FabricDecryptText(
            encryptedResult->get_String(),
            X509Default::StoreLocation_Public(),
            decryptedResult.InitializationAddress());
        
        expect(hr == 0) << fatal;
        expect(decryptedResult->get_String() == text) << fatal;

        ComPointer<IFabricStringResult> decryptedResult2;
        hr  = ::FabricDecryptText(
            encryptedResult2->get_String(),
            X509Default::StoreLocation_Public(),
            decryptedResult2.InitializationAddress());
        
        expect(hr == 0) << fatal;
        expect(decryptedResult2->get_String() == text) << fatal;

        ComPointer<IFabricStringResult> encryptedResult3;
        
        // The max length is specified by MaxLongStringSize (1024) in Common.Test.exe.cfg.
        // The value of MaxLongStringSize controls TRY_COM_PARSE_PUBLIC_LONG_STRING marco.
        text = std::wstring(2048, 't');
        hr = ::FabricEncryptText(
            text.c_str(),
            testCert.Thumbprint()->ToStrings().first.c_str(),
            X509Default::StoreName().c_str(),
            X509Default::StoreLocation_Public(),
            nullptr,
            encryptedResult3.InitializationAddress());

        expect(hr == E_INVALIDARG) << fatal;
    }

    void Cases::LoadCertificateByAltSubjectName()
    {
        std::vector<std::wstring> subjectAltNames;
        subjectAltNames.push_back(L"TestDns");
        subjectAltNames.push_back(L"TestDns.TestSubDomain");
        subjectAltNames.push_back(L"TestDns.TestSubDomain.Microsoft.Com");
        subjectAltNames.push_back(L"TestDns.TestSubDomain.Microsoft");

        InstallTestCertInScope testCert(L"", &subjectAltNames);

        auto thumbprintStr = testCert.Thumbprint()->ToStrings().first;

        for (int i = 0; i < subjectAltNames.size(); i++)
        {
            // Try searching search string as is, its lower case variant and upper case varient.
            for (int j = 0; j < 3; j++)
            {
                std::wstring searchString = subjectAltNames[i];
                switch (j)
                {
                case 1:
                    // Convert search string to lower case.
                    StringUtility::ToLower(searchString);
                    break;
                case 2:
                    // Convert search string to upper case.
                    StringUtility::ToUpper(searchString);
                    break;
                }

                X509FindValue::SPtr findValue;
                std::wstring findValueString = L"2.5.29.17:3=" + searchString;
                auto error = X509FindValue::Create(X509FindType::FindByExtension, findValueString, findValue);
                expect(error.IsSuccess()) << fatal;
                expect(VerfiyCertificateThumbprint(findValue, thumbprintStr)) << fatal;
            }
        }
    }

#ifdef PLATFORM_UNIX

    void Cases::ValidPeriod()
    {
        auto now = DateTime::Now();
        auto expectedExpiry = now + InstallTestCertInScope::DefaultCertExpiry() - TimeSpan::FromMinutes(60*24);

        InstallTestCertInScope testCert;

        LinuxCryptUtil cryptoUtil;
        DateTime notBefore, notAfter;
        cryptoUtil.GetCertificateNotBeforeDate(testCert.CertContext(), notBefore); 
        cryptoUtil.GetCertificateNotAfterDate(testCert.CertContext(), notAfter);

        Trace.WriteInfo(TraceType, "NotBefore = {0}, NotAfter = {1}, expectedExpiry = {2}", notBefore, notAfter, expectedExpiry);
        expect(notBefore <= now) << fatal;
        expect(expectedExpiry <= notAfter) << fatal;
    }

#else
    //LINUXTODO enable this test when setting algorithm is supported on Linux
    void Cases::EncryptTest_SetAlgorithm()
    {
        InstallTestCertInScope testCert;

        ComPointer<IFabricStringResult> encryptedResult;
        std::wstring text = L"The lazy fox jumped";
        auto hr = ::FabricEncryptText(
            text.c_str(),
            testCert.Thumbprint()->ToStrings().first.c_str(),
            X509Default::StoreName().c_str(),
            X509Default::StoreLocation_Public(),
            szOID_NIST_AES192_CBC, //LINUXTODO, need to define this?
            encryptedResult.InitializationAddress());

        expect(hr == 0) << fatal;

        ComPointer<IFabricStringResult> decryptedResult;
        hr = ::FabricDecryptText(
            encryptedResult->get_String(),
            X509Default::StoreLocation_Public(),
            decryptedResult.InitializationAddress());

        expect(hr == 0) << fatal;
        expect(decryptedResult->get_String() == text) << fatal;
    }

    void Cases::EncryptTest_CertFile()
    {
        const std::wstring certFileName = L"WinFabric-Test-SAN1-Alice.cer";
        std::wstring bins;
        if (!Environment::GetEnvironmentVariableW(L"_NTTREE", bins, Common::NOTHROW()))
        {
            bins = Directory::GetCurrentDirectoryW();
        }
        
        if (!File::Exists(certFileName))
        {
            std::wstring certFileInBins = Path::Combine(bins, L"FabricUnitTests\\" + certFileName);
            // copy the binplaced certificate file
            expect(File::Copy(certFileInBins, certFileName).IsSuccess()) << fatal;
        }

        ComPointer<IFabricStringResult> encryptedResult;
        std::wstring text = L"The lazy fox jumped";
        auto hr = ::FabricEncryptText2(
            text.c_str(),
            L"WinFabric-Test-SAN1-Alice.cer",
            nullptr,
            encryptedResult.InitializationAddress());

        expect(hr == 0) << fatal;

        ComPointer<IFabricStringResult> decryptedResult;
        hr = ::FabricDecryptText(
            encryptedResult->get_String(),
            X509Default::StoreLocation_Public(),
            decryptedResult.InitializationAddress());

        expect(hr == 0) << fatal;
        expect(decryptedResult->get_String() == text) << fatal;
    }

    static PCRYPT_KEY_PROV_INFO GetKeyProvInfo(PCCERT_CONTEXT pCertContext)
    {
        DWORD dwPropId = CERT_KEY_PROV_INFO_PROP_ID;
        DWORD cbData = 0;
        void* pvData = nullptr;

        bool result = CertGetCertificateContextProperty(
          pCertContext,
          dwPropId,
          NULL,
          &cbData);
        expect(result == true) << fatal;

        pvData = (void*)malloc(cbData);
        expect(pvData != nullptr) << fatal;

        result = CertGetCertificateContextProperty(
            pCertContext,
            dwPropId,
            pvData,
            &cbData);
        expect(result == true) << fatal;

        return (PCRYPT_KEY_PROV_INFO)pvData;
    }

    static void CreateSelfSignedCertificate_Keyset_Impl(std::wstring commonName, bool fMachineKeyset)
    {
        CertContextUPtr cert = nullptr;
        ErrorCode error = CryptoUtility::CreateSelfSignedCertificate(
            L"CN=" + commonName,
            L"CN=" + commonName,
            fMachineKeyset,
            cert);
        expect(error.IsSuccess()) << fatal;
        PCRYPT_KEY_PROV_INFO pKeyProvInfo = GetKeyProvInfo(cert.get());
        expect(pKeyProvInfo != nullptr) << fatal;
        bool isMachineKeyset = pKeyProvInfo->dwFlags & CRYPT_MACHINE_KEYSET;
        expect(isMachineKeyset == fMachineKeyset) << fatal;

        // Cleanup.
        // Destroy the key container and keys.
        HCRYPTPROV hCryptProv = 0;
        bool result = CryptAcquireContext(
            &hCryptProv,
            pKeyProvInfo->pwszContainerName,
            pKeyProvInfo->pwszProvName,
            pKeyProvInfo->dwProvType,
            pKeyProvInfo->dwFlags | CRYPT_DELETEKEYSET);
        expect(result == true) << fatal;

        // Free pKeyProvInfo (allocated by GetKeyProvInfo).
        free(pKeyProvInfo);

        // Free the certificate context.
        CertFreeCertificateContext(cert.get());
    }

    void Cases::CreateSelfSignedCertificate_Keyset()
    {
        CreateSelfSignedCertificate_Keyset_Impl(GetNewCommonName(), true);
        CreateSelfSignedCertificate_Keyset_Impl(GetNewCommonName(), false);
    }

#endif

    void Cases::CrlOfflineErrCacheBasic()
    {
        auto& cache = CrlOfflineErrCache::GetDefault();
        cache.Test_Reset();

        auto& config = SecurityConfig::GetConfig();
        auto saved = config.CrlDisablePeriod;
        config.CrlDisablePeriod = TimeSpan::FromSeconds(3);
        auto saved2 = config.CrlOfflineHealthReportTtl;
        config.CrlOfflineHealthReportTtl = TimeSpan::FromSeconds(3);
        KFinally([&]
        {
            config.CrlDisablePeriod = saved;
            config.CrlOfflineHealthReportTtl = saved2;
            cache.Test_Reset();
        });

        auto cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.empty()) << fatal;

        auto offlineReported = std::make_shared<AutoResetEvent>(false);
        auto recoveryReported = std::make_shared<AutoResetEvent>(false);
        auto bothCertsAdded = std::make_shared<AutoResetEvent>(false);
        cache.SetHealthReportCallback([=] (std::size_t cacheSize, std::wstring const&)
        {
            if (cacheSize == 0)
            {
                recoveryReported->Set(); 
                return;
            }

            if (cacheSize == 1)
            {
                offlineReported->Set();
                return;
            }

            if (cacheSize == 2)
            {
                bothCertsAdded->Set();
                return;
            }
        });

        InstallTestCertInScope c1;
        InstallTestCertInScope c2;

        Trace.WriteInfo(TraceType, "test before AddError");
        unsigned int testFlag = opensf::win32::CheckChainExcludeRoot;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "test after AddError");
        cache.AddError(*(c1.Thumbprint()), c1.CertContext(), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 1) << fatal;
        auto iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        auto masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;

        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "test duplicate AddError");
        cache.AddError(*(c1.Thumbprint()), c1.CertContext(), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 1) << fatal;
        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;

        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "wait for offline report");
        expect(offlineReported->WaitOne(TimeSpan::FromSeconds(10))) << fatal;
        Trace.WriteInfo(TraceType, "wait for recovery report");
        expect(recoveryReported->WaitOne(TimeSpan::FromSeconds(10))) << fatal;

        Trace.WriteInfo(TraceType, "test after recovery report");
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "test AddError on both c1 and c2");
        cache.AddError(*(c1.Thumbprint()), c1.CertContext(), testFlag); 
        cache.AddError(*(c2.Thumbprint()), c2.CertContext(), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 2) << fatal;
        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "wait for offline report for both certs");
        expect(bothCertsAdded->WaitOne(TimeSpan::FromSeconds(10))) << fatal;
        Trace.WriteInfo(TraceType, "wait for recovery report");
        expect(recoveryReported->WaitOne(TimeSpan::FromSeconds(10))) << fatal;
    }

    void Cases::CrlOfflineErrCacheOverflow()
    {
        auto& cache = CrlOfflineErrCache::GetDefault();
        cache.Test_Reset();

        auto& config = SecurityConfig::GetConfig();
        auto saved = config.CrlOfflineErrCacheCapacity;
        config.CrlOfflineErrCacheCapacity = 3;
        KFinally([&]
        {
            config.CrlOfflineErrCacheCapacity = saved;
            cache.Test_Reset();
        });

        auto cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.empty()) << fatal;

        InstallTestCertInScope c1;
        InstallTestCertInScope c2;
        InstallTestCertInScope c3;
        InstallTestCertInScope c4;
        InstallTestCertInScope c5;

        unsigned int testFlag = opensf::win32::CheckChainExcludeRoot;
        cache.AddError(*(c1.Thumbprint()), c1.CertContext(), testFlag); 
        AutoResetEvent().WaitOne(TimeSpan::FromMilliseconds(1));
        cache.AddError(*(c2.Thumbprint()), c2.CertContext(), testFlag); 
        AutoResetEvent().WaitOne(TimeSpan::FromMilliseconds(1));
        cache.AddError(*(c3.Thumbprint()), c3.CertContext(), testFlag); 
        AutoResetEvent().WaitOne(TimeSpan::FromMilliseconds(1));
        cache.AddError(*(c4.Thumbprint()), c4.CertContext(), testFlag); 
        AutoResetEvent().WaitOne(TimeSpan::FromMilliseconds(1));
        cache.AddError(*(c5.Thumbprint()), c5.CertContext(), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == config.CrlOfflineErrCacheCapacity) << fatal;

        auto iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c4.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c5.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        auto masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c4.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c5.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
    }

    void Cases::CrlOfflineErrCacheRemove()
    {
        auto& cache = CrlOfflineErrCache::GetDefault();
        cache.Test_Reset();
        KFinally([&] { cache.Test_Reset(); });

        auto cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.empty()) << fatal;

        InstallTestCertInScope c1;
        InstallTestCertInScope c2;
        InstallTestCertInScope c3;

        Trace.WriteInfo(TraceType, "test before AddError");
        unsigned int testFlag = opensf::win32::CheckChain;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true) == testFlag) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "test after AddError");
        cache.AddError(*(c1.Thumbprint()), c1.CertContext(), testFlag); 
        cache.AddError(*(c2.Thumbprint()), c2.CertContext(), testFlag); 
        cache.AddError(*(c3.Thumbprint()), c3.CertContext(), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 3) << fatal;

        auto iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        auto masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "remove with 0");
        cache.TryRemoveError(*(c1.Thumbprint()), 0); 
        cache.TryRemoveError(*(c2.Thumbprint()), 0); 
        cache.TryRemoveError(*(c3.Thumbprint()), 0); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 3) << fatal;

        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "remove c1");
        cache.TryRemoveError(*(c1.Thumbprint()), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 2) << fatal;

        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "remove c3");
        cache.TryRemoveError(*(c3.Thumbprint()), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 1) << fatal;

        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "add c1 again");
        cache.AddError(*(c1.Thumbprint()), c1.CertContext(), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 2) << fatal;

        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "remove c1 c2 c3");
        cache.TryRemoveError(*(c1.Thumbprint()), testFlag); 
        cache.TryRemoveError(*(c2.Thumbprint()), testFlag); 
        cache.TryRemoveError(*(c3.Thumbprint()), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 0) << fatal;

        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;

        Trace.WriteInfo(TraceType, "remove c1 c2 c3 again should not cause any issue");
        cache.TryRemoveError(*(c1.Thumbprint()), testFlag); 
        cache.TryRemoveError(*(c2.Thumbprint()), testFlag); 
        cache.TryRemoveError(*(c3.Thumbprint()), testFlag); 

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 0) << fatal;

        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, false) == testFlag) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        expect(cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, false) == testFlag) << fatal;
    }

    void Cases::CrlOfflineErrCacheConcurrent()
    {
        auto& cache = CrlOfflineErrCache::GetDefault();
        cache.Test_Reset();
        KFinally([&] { cache.Test_Reset(); });

        auto cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.empty()) << fatal;

        InstallTestCertInScope c1;
        InstallTestCertInScope c2;
        InstallTestCertInScope c3;
        InstallTestCertInScope c4;
        InstallTestCertInScope c5;

        Trace.WriteInfo(TraceType, "add in parallel"); 
        const unsigned int testFlag = opensf::win32::CheckEndCert;
        const std::size_t thrCount = 12;
        atomic_uint64 completedThreads(0);
        AutoResetEvent allThreadsCompleted(false);
        for (std::size_t i = 0; i < thrCount; ++i)
        {
            Threadpool::Post([&, i]
            {
                if (i%2)
                {
                    cache.AddError(*(c1.Thumbprint()), c1.CertContext(), testFlag);
                    cache.AddError(*(c2.Thumbprint()), c2.CertContext(), testFlag); 
                    cache.AddError(*(c3.Thumbprint()), c3.CertContext(), testFlag); 
                }
                else
                {
                    cache.AddError(*(c4.Thumbprint()), c4.CertContext(), testFlag); 
                    std::this_thread::yield();
                    cache.AddError(*(c5.Thumbprint()), c5.CertContext(), testFlag); 
                }

                if ((++completedThreads) == thrCount)
                {
                    allThreadsCompleted.Set();
                }
            });
        }

        Trace.WriteInfo(TraceType, "wait for all add to complete"); 
        expect(allThreadsCompleted.WaitOne(TimeSpan::FromSeconds(6))) << fatal;

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 5) << fatal;

        auto iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c4.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;
        iter = cacheCopy.find(*(c5.Thumbprint()));
        expect(!(iter == cacheCopy.cend())) << fatal;

        auto masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c4.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c5.Thumbprint()), testFlag, true);
        expect(!(CrlOfflineErrCache::CrlCheckingEnabled(masked))) << fatal;

        Trace.WriteInfo(TraceType, "remove in parallel"); 
        completedThreads.store(0);
        for (std::size_t i = 0; i < thrCount; ++i)
        {
            Threadpool::Post([&, i]
            {
                if (i%2)
                {
                    cache.TryRemoveError(*(c1.Thumbprint()), testFlag);
                    cache.TryRemoveError(*(c3.Thumbprint()), testFlag);
                    cache.TryRemoveError(*(c5.Thumbprint()), testFlag);
                }
                else
                {
                    cache.TryRemoveError(*(c2.Thumbprint()), testFlag);
                    std::this_thread::yield();
                    cache.TryRemoveError(*(c4.Thumbprint()), testFlag);
                }

                if ((++completedThreads) == thrCount)
                {
                    allThreadsCompleted.Set();
                }
            });
        }

        Trace.WriteInfo(TraceType, "wait for all remove to complete"); 
        expect(allThreadsCompleted.WaitOne(TimeSpan::FromSeconds(6))) << fatal;

        cacheCopy = cache.Test_GetCacheCopy();
        expect(cacheCopy.size() == 0) << fatal;

        iter = cacheCopy.find(*(c1.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c2.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c3.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c4.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;
        iter = cacheCopy.find(*(c5.Thumbprint()));
        expect(iter == cacheCopy.cend()) << fatal;

        masked = cache.MaskX509CertChainFlags(*(c1.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c2.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c3.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c4.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
        masked = cache.MaskX509CertChainFlags(*(c5.Thumbprint()), testFlag, true);
        expect(CrlOfflineErrCache::CrlCheckingEnabled(masked)) << fatal;
    }

    void Cases::CryptoBitBlobTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        CryptoBitBlob bb;
        expect(bb.Data().size() == 0) << fatal;
        expect(bb.UnusedBits() == 0) << fatal;
        expect(bb == bb) << fatal;

        CryptoBitBlob bb2;
        expect(bb == bb2) << fatal;

        CryptoBitBlob bb3;
        expect(bb3.Initialize(L"11 22 33").IsSuccess()) << fatal;
        expect(bb3.UnusedBits() == 0) << fatal;
        expect(!(bb3 == bb)) << fatal;

        CryptoBitBlob bb4;
        expect(bb4.Initialize(L"112233").IsSuccess()) << fatal;
        expect(bb4.UnusedBits() == 0) << fatal;
        expect(bb3 == bb4) << fatal;

        CryptoBitBlob bb5;
        expect(bb5.Initialize(L"2233").IsSuccess()) << fatal;
        expect(bb5.UnusedBits() == 0) << fatal;
        expect(!(bb4 == bb5)) << fatal;
        expect(!(bb5 == bb)) << fatal;

        CryptoBitBlob bb6;
        expect(bb6.Initialize(L"112333").IsSuccess()) << fatal;
        expect(bb5.UnusedBits() == 0) << fatal;
        expect(!(bb6 == bb4)) << fatal;
        expect(!(bb6 == bb5)) << fatal;

        ByteBuffer buffer;
        expect(FabricSerializer::Serialize(&bb6, buffer).IsSuccess()) << fatal;

        CryptoBitBlob bb6d;
        expect(FabricSerializer::Deserialize(bb6d, buffer).IsSuccess()) << fatal;
        expect(bb6d == bb6) << fatal;

        ByteBuffer buffer2;
        expect(FabricSerializer::Serialize(&bb6d, buffer2).IsSuccess()) << fatal;
        expect(buffer == buffer2) << fatal;

#ifndef PLATFORM_UNIX

        InstallTestCertInScope cert1(L"CN=cert1.CryptoBitBlobTest");
        CryptoBitBlob bb7(cert1.CertContext()->pCertInfo->SubjectPublicKeyInfo.PublicKey);
        expect(bb7.Data().size() > 0) << fatal;
        expect(!(bb7 == bb6)) << fatal;

        ByteBuffer buffer3;
        expect(FabricSerializer::Serialize(&bb7, buffer3).IsSuccess()) << fatal;

        CryptoBitBlob bb7d;
        expect(FabricSerializer::Deserialize(bb7d, buffer3).IsSuccess()) << fatal;
        expect(bb7d == bb7) << fatal;

        ByteBuffer buffer4;
        expect(FabricSerializer::Serialize(&bb7d, buffer4).IsSuccess()) << fatal;
        expect(buffer3 == buffer4) << fatal;

        InstallTestCertInScope cert2(
            L"CN=cert2.CryptoBitBlobTest",
            nullptr,
            TimeSpan::FromMinutes(60),
            X509Default::StoreName(),
            L"cert2.CryptoBitBlobTest" /*non-default key container to generate a different key pair*/);

        CryptoBitBlob bb8(cert2.CertContext()->pCertInfo->SubjectPublicKeyInfo.PublicKey);
        expect(bb8 != bb7) << fatal;

        CryptoBitBlob bb9(bb7);
        expect(bb9 == bb7) << fatal;

        CryptoBitBlob bb10(std::move(bb7));
        expect(bb10.Data().size() > 0) << fatal;
        expect(bb10 != bb7) << fatal;
        expect(bb10 == bb9) << fatal;

        expect(bb9 != bb8) << fatal;
        bb9 = bb8;
        expect(bb9 == bb8) << fatal;

        bb10 = std::move(bb8);
        expect(bb10 == bb9) << fatal;
        expect(bb8 == bb) << fatal;
        expect(bb10 != bb8) << fatal;

        CryptoBitBlob bb11, bb12, bb13;
        auto err = bb11.InitializeAsSignatureHash(cert1.CertContext());
        expect(err.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "InitializeAsSignatureHash(cert1): {0}", bb11);
        err = bb12.InitializeAsSignatureHash(cert2.CertContext());
        expect(err.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "InitializeAsSignatureHash(cert2): {0}", bb12);

        expect(bb11 != bb12) << fatal;

        err = bb13.InitializeAsSignatureHash(cert1.CertContext());
        expect(err.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "InitializeAsSignatureHash(cert1): {0}", bb13);
        expect(bb11 == bb13) << fatal;

        X509FindValue::SPtr findValue;
        err = X509FindValue::Create(X509FindType::FindBySubjectName, L"GlobalSign", findValue);
        if (!err.IsSuccess()) return;

        // Load cert using given "X509FindValue" findValue
        CertContextUPtr hostCert;
        err = CryptoUtility::GetCertificate(
            X509Default::StoreLocation(),
            L"Root",
            findValue,
            hostCert);

        if (!err.IsSuccess()) return;

        CryptoBitBlob bb15;
        err = bb15.InitializeAsSignatureHash(hostCert.get());
        Trace.WriteInfo(TraceType, "InitializeAsSignatureHash(GlobalSign): {0}", bb15);
        expect(bb15.Data().size() > 20) << fatal; // SHA1 is deprecated, signature hash size should be larger
#endif

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"CryptoSuite"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
#ifdef PLATFORM_UNIX
        boost::ut::tag("manual") / "CryptoSuite/InstallPem"_test = [] { Cases().InstallPem(); };
        boost::ut::tag("manual") / "CryptoSuite/InstallCrtPrv"_test = [] { Cases().InstallCrtPrv(); };
#endif
        "CryptoSuite/PublicKey"_test = [] { Cases().PublicKey(); };
        "CryptoSuite/LoadCertificateByThumbprint"_test = [] { Cases().LoadCertificateByThumbprint(); };
        "CryptoSuite/LoadCertificateBySubjectName"_test = [] { Cases().LoadCertificateBySubjectName(); };
        "CryptoSuite/LoadCertificateByCommonName"_test = [] { Cases().LoadCertificateByCommonName(); };
        "CryptoSuite/MatchCountTest"_test = [] { Cases().MatchCountTest(); };
        "CryptoSuite/EncryptTestInternal"_test = [] { Cases().EncryptTestInternal(); };
        "CryptoSuite/EncryptTest"_test = [] { Cases().EncryptTest(); };
        "CryptoSuite/LoadCertificateByAltSubjectName"_test = [] { Cases().LoadCertificateByAltSubjectName(); };
#ifdef PLATFORM_UNIX
        "CryptoSuite/ValidPeriod"_test = [] { Cases().ValidPeriod(); };
#endif
#ifdef PLATFORM_UNIX
#else
        "CryptoSuite/EncryptTest_SetAlgorithm"_test = [] { Cases().EncryptTest_SetAlgorithm(); };
        "CryptoSuite/EncryptTest_CertFile"_test = [] { Cases().EncryptTest_CertFile(); };
        "CryptoSuite/CreateSelfSignedCertificate_Keyset"_test = [] { Cases().CreateSelfSignedCertificate_Keyset(); };
#endif
        "CryptoSuite/CrlOfflineErrCacheBasic"_test = [] { Cases().CrlOfflineErrCacheBasic(); };
        "CryptoSuite/CrlOfflineErrCacheOverflow"_test = [] { Cases().CrlOfflineErrCacheOverflow(); };
        "CryptoSuite/CrlOfflineErrCacheRemove"_test = [] { Cases().CrlOfflineErrCacheRemove(); };
        "CryptoSuite/CrlOfflineErrCacheConcurrent"_test = [] { Cases().CrlOfflineErrCacheConcurrent(); };
        "CryptoSuite/CryptoBitBlobTest"_test = [] { Cases().CryptoBitBlobTest(); };
    };
    }

    bool CryptoUtilityTest::CreateAndVerfiyCertificateThumbprint(std::wstring const subjectName, X509FindValue::SPtr findValue)
    {
        // create cert with given subjectName
        InstallTestCertInScope testCert(subjectName);

        // Get thumbprint of new certificate
        auto thumbprintStr = testCert.Thumbprint()->ToStrings().first;

        // Load certificate by FindValue and verify it is the same newly created certificate
        return VerfiyCertificateThumbprint(findValue, thumbprintStr);
    }

    bool CryptoUtilityTest::VerfiyCertificateThumbprint(
        X509FindValue::SPtr const & findValue,
        const std::wstring & expectedThumbprintStr,
        const std::wstring & x509Path)
    {
        // Load cert using given "X509FindValue" findValue
        CertContextUPtr loadedCert;
        auto error = CryptoUtility::GetCertificate(
            X509Default::StoreLocation(),
            x509Path.empty()? X509Default::StoreName() : x509Path, 
            findValue,
            loadedCert);

        expect(error.IsSuccess()) << "GetCertificate call" << fatal;
        expect(static_cast<bool>(loadedCert)) << "assert that loaded cert is not null" << fatal;
        return VerfiyCertificateThumbprint((CertContext*)loadedCert.get(), expectedThumbprintStr);
    }

    bool CryptoUtilityTest::VerfiyCertificateThumbprint(CertContext* loadedCert, const std::wstring expectedThumbprintStr)
    {
        Thumbprint loadedThumbprint;
        auto error = loadedThumbprint.Initialize(loadedCert);
        expect(error.IsSuccess()) << fatal;

        Thumbprint expectedThumbprint;
        error = expectedThumbprint.Initialize(expectedThumbprintStr);
        expect(error.IsSuccess()) << fatal;

        // Verify the certificate thumbprint matches.
        expect(loadedThumbprint == expectedThumbprint) << fatal;
        return true;
    }

    std::wstring CryptoUtilityTest::GetNewCommonName()
    {
        SYSTEMTIME st = Common::DateTimeInterop::ToSystemTime(DateTime::Now());
        std::wstring postfix;
        Common::StringWriter(postfix).Write("{0:04d}{1:02d}{2:02d}{3:02d}{4:02d}{5:02d}{6:03d}",
            st.wYear, st.wMonth, st.wDay,
            st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

        std::wstring commonName = TestCertCN + postfix;
        return commonName;
    }

#ifdef PLATFORM_UNIX
    void CryptoUtilityTest::InstallTest()
    {
        auto commonName = GetNewCommonName();
        auto subjectName = (L"CN=" + commonName);
        InstallTestCertInScope testCert(subjectName);

        auto thumbprintStr = testCert.Thumbprint()->PrimaryToString();
        X509FindValue::SPtr findValue;
        auto error = X509FindValue::Create(X509FindType::FindByThumbprint, thumbprintStr, findValue);
        expect(error.IsSuccess()) << fatal;
        expect(VerfiyCertificateThumbprint(findValue, thumbprintStr)) << fatal;

        error = X509FindValue::Create(X509FindType::FindBySubjectName, subjectName, findValue);
        expect(error.IsSuccess()) << fatal;
        expect(VerfiyCertificateThumbprint(findValue, thumbprintStr)) << fatal;

        PrivKeyContext privKey;
        
        LinuxCryptUtil cryptoUtil;
        auto corePfxPath = thumbprintStr;
        StringUtility::ToUpper(corePfxPath);
        long buflen = 16384;

        auto uid = geteuid();
        std::unique_ptr<char[]> buf(new char[buflen]);
        struct passwd pwbuf, *pwbufp;
        auto errorCode = getpwuid_r(uid, &pwbuf, buf.get(), buflen, &pwbufp);
        expect(errorCode == 0) << fatal;
        auto homeDirectory = StringUtility::Utf8ToUtf16(pwbufp->pw_dir);
        auto corePfxPathw = StringUtility::Utf16ToUtf8(Path::Combine(homeDirectory + L"/.dotnet/corefx/cryptography/x509stores/my", corePfxPath + L".pfx"));
        KFinally ([&corePfxPathw] { std::remove(corePfxPathw.c_str()); });
        error = cryptoUtil.InstallCoreFxCertificate(pwbufp->pw_name, testCert.X509ContextRef());
        expect(error.IsSuccess()) << fatal;
        error = cryptoUtil.ReadPrivateKey(corePfxPathw, privKey);
        expect(error.IsSuccess()) << fatal;

        auto x509Folder = SecurityConfig::GetConfig().X509Folder;
        SecurityConfig::GetConfig().X509Folder = "NoSuchFolder"; // Pollute default to test explicit loading path
        KFinally ([&x509Folder] { SecurityConfig::GetConfig().X509Folder = x509Folder; });

        auto const path = testCert.X509ContextRef().FilePath();
        std::wstring pathw;
        StringUtility::Utf8ToUtf16(path, pathw);
        error = X509FindValue::Create(X509FindType::FindByThumbprint, L"", findValue); //find value to match "anything"
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        expect(VerfiyCertificateThumbprint(findValue, thumbprintStr, pathw)) << fatal;

        error = X509FindValue::Create(X509FindType::FindBySubjectName, nullptr, findValue); //find value to match "anything"
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        expect(VerfiyCertificateThumbprint(findValue, thumbprintStr, pathw)) << fatal;

        auto const folderw = Path::GetDirectoryName(pathw);
        error = X509FindValue::Create(X509FindType::FindByThumbprint, thumbprintStr, findValue);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "test with explicit certificate folder {0} and find value {1}", folderw, *findValue);
        expect(VerfiyCertificateThumbprint(findValue, thumbprintStr, folderw)) << fatal;

        error = X509FindValue::Create(X509FindType::FindBySubjectName, subjectName, findValue);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "test with explicit certificate folder {0} and find value {1}", folderw, *findValue);
        expect(VerfiyCertificateThumbprint(findValue, thumbprintStr, folderw)) << fatal;
        Trace.WriteInfo(TraceType, "InstallTest completed");
    }
#endif
}
