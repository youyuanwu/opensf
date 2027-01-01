// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <stddef.h>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#include <wincrypt.h>
#endif
#include "Common/ByteBufferTypes.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/RwLock.h"
#include "Common/SecureString.h"
#include "Common/StopwatchTime.h"
#include "Common/TextTraceComponent.h"
#include "Common/Thumbprint.h"
#include "Common/TimeSpan.h"
#include "Common/TraceTaskCodes.h"
#include "Common/Types.h"
#include "Common/X509Default.h"
#include "Common/X509FindValue.h"
#include "Common/X509Identity.h"
#include "Common/X509StoreLocation.h"

namespace Common
{
    class DateTime;

    class CryptoUtility : TextTraceComponent<TraceTaskCodes::Common>
    {
    public:
        static ErrorCode GetCertificate(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::shared_ptr<X509FindValue> const & findValue,
            /* [out] */ CertContextUPtr & certContext);

        static ErrorCode GetCertificate(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::uint32_t storeOpenFlag,
            std::shared_ptr<X509FindValue> const & findValue,
            /* [out] */ CertContextUPtr & certContext);

        static ErrorCode GetCertificate(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::shared_ptr<X509FindValue> const & findValue,
            /* [out] */ CertContexts & certContexts);

        static ErrorCode GetCertificate(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::uint32_t storeOpenFlag,
            std::shared_ptr<X509FindValue> const & findValue,
            /* [out] */ CertContexts & certContexts);

        static ErrorCode GetCertificate(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::wstring const & findType,
            std::wstring const & findValue,
            /* [out] */ CertContextUPtr & certContext);

        static ErrorCode GetCertificate(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::wstring const & findType,
            std::wstring const & findValue,
            /* [out] */ CertContexts & certContexts);

        static ErrorCode GetCertificate(
            std::wstring const & certFilePath,
            /* [out] */ CertContextUPtr & certContext);

        static ErrorCode GetCertificateChain(
            PCCertContext certContext,
            /* [out] */ CertChainContextUPtr & certChain);

        static ErrorCode GetCertificateIssuerPubKey(
            PCCertContext certContext,
            /* [out] */ X509Identity::SPtr & issuerPubKey);

        static bool IsCertificateSelfSigned(PCCERT_CHAIN_CONTEXT certChain);

        static bool GetCertificateIssuerChainIndex(PCCERT_CHAIN_CONTEXT certChain, size_t & issuerCertIndex);
        static PCCertContext GetCertificateIssuer(PCCERT_CHAIN_CONTEXT certChain);

        static Common::ErrorCode GetCertificateExpiration(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::shared_ptr<X509FindValue> const & findValue,
            /* [out] */ Common::DateTime & expiration);

        static Common::ErrorCode GetCertificateExpiration(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::wstring const & findType,
            std::wstring const & findValue,
            /* [out] */ Common::DateTime & expiration);

        static Common::ErrorCode GetCertificateExpiration(
            CertContextUPtr const & cert,
            /* [out] */ Common::DateTime & expiration);

        static Common::ErrorCode GetCertificateCommonName(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::shared_ptr<X509FindValue> const & findValue,
            /* [out] */ std::wstring & commonName);

        static Common::ErrorCode GetCertificateCommonName(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::wstring const & findType,
            std::wstring const & findValue,
            /* [out] */ std::wstring & commonName);

        static Common::ErrorCode GetCertificateCommonName(
            PCCertContext certContext,
            /* [out] */ std::wstring & commonName);

        static Common::ErrorCode GetCertificatePrivateKeyFileName(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::shared_ptr<X509FindValue> const & findValue,
            std::wstring & privateKeyFileName);

        static Common::ErrorCode GetCertificatePrivateKeyFileName(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::shared_ptr<X509FindValue> const & findValue,
            std::vector<std::wstring> & privateKeyFileName);

#if !defined(PLATFORM_UNIX)
        static Common::ErrorCode GetCertificateIssuerThumbprint(
            PCCERT_CONTEXT certContext,
            Thumbprint::SPtr & issuerThumbprint);
#endif

        static Common::ErrorCode CryptoUtility::GenerateExportableKey(
            std::wstring const & keyContainerName,
            /* [out] */ SecureString & key);

        static Common::ErrorCode CryptoUtility::GenerateExportableKey(
            std::wstring const & keyContainerName,
            bool fMachineKeyset,
            /* [out] */ SecureString & key);

        static Common::ErrorCode CryptoUtility::CreateCertFromKey(
            ByteBuffer const & buffer,
            std::wstring const & key,
            /* [out] */ Common::CertContextUPtr & cert);

        static Common::ErrorCode CryptoUtility::ImportCertKey(
            std::wstring const& keyContainerName,
            std::wstring const& key);

        static Common::ErrorCode CreateSelfSignedCertificate(
            std::wstring const & subjectName,
            std::wstring const & keyContainerName,
            /* [out] */ Common::CertContextUPtr & cert);

        static Common::ErrorCode CreateSelfSignedCertificate(
            std::wstring const & subjectName,
            std::wstring const & keyContainerName,
            bool fMachineKeyset,
            /* [out] */ Common::CertContextUPtr & cert);

        static Common::ErrorCode CreateSelfSignedCertificate(
            std::wstring const & subjectName,
            /* [out] */ Common::CertContextUPtr & cert);

        static Common::ErrorCode CreateSelfSignedCertificate(
            std::wstring const & subjectName,
            Common::DateTime expiration,
            /* [out] */ Common::CertContextUPtr & cert);

        static Common::ErrorCode CreateSelfSignedCertificate(
            std::wstring const & subjectName,
            const std::vector<std::wstring> *subjectAltNames,
            DateTime expiration,
            std::wstring const & keyContainerName,
            /* [out] */ CertContextUPtr & cert);

        static Common::ErrorCode CreateSelfSignedCertificate(
            std::wstring const & subjectName,
            const std::vector<std::wstring> *subjectAltNames,
            DateTime expiration,
            std::wstring const & keyContainerName,
            bool fMachineKeyset,
            /* [out] */ CertContextUPtr & cert);

        static Common::ErrorCode CreateSelfSignedCertificate(
            std::wstring const & subjectName,
            Common::DateTime expiration,
            std::wstring const & keyContainerName,
            /* [out] */ Common::CertContextUPtr & cert);

        static Common::ErrorCode InstallCertificate(
            CertContextUPtr & certContext,
            X509StoreLocation::Enum certificateStoreLocation = X509Default::StoreLocation(),
            std::wstring const & certificateStoreName = X509Default::StoreName());

        static Common::ErrorCode UninstallCertificate(
            X509StoreLocation::Enum certStoreLocation,
            std::wstring const & certStoreName,
            std::shared_ptr<X509FindValue> const & findValue,
            std::wstring const & keyContainerFilePath = L"");

        static Common::ErrorCode EncryptText(
            std::wstring const & plainText,
            std::wstring const & certThumbPrint,
            std::wstring const & certStoreName,
            X509StoreLocation::Enum certStoreLocation,
#if !defined(PLATFORM_UNIX)
            _In_opt_
#endif
            /* [in][optional] */ char const * algorithmOid,
            /* [out] */ std::wstring & encryptedText);

        static Common::ErrorCode EncryptText(
            std::wstring const & plainText,
            std::wstring const & certFilePath,
#if !defined(PLATFORM_UNIX)
            _In_opt_
#endif
            /* [in][optional] */ char const * algorithmOid,
            /* [out] */ std::wstring & encryptedText);

        static Common::ErrorCode EncryptText(
            std::wstring const & plainText,
            PCCertContext certContext,
#if !defined(PLATFORM_UNIX)
            _In_opt_
#endif
            /* [in][optional] */ char const * algorithmOid,
            /* [out] */ std::wstring & encryptedText);

        static Common::ErrorCode DecryptText(
            std::wstring const & encryptedText,
            /* [out] */ SecureString & decryptedText);

        static Common::ErrorCode DecryptText(
            std::wstring const & encryptedText,
            X509StoreLocation::Enum certStoreLocation,
            /* [out] */ SecureString & decryptedText);

        static Common::ErrorCode SignMessage(
            std::byte const* inputBuffer,
            size_t inputSize,
            char const* algOID,
            CertContextUPtr const & certContext,
            /* [out] */ ByteBuffer & signedMessage);

        static Common::ErrorCode SignMessage(
            std::wstring const & message,
            CertContextUPtr const & certContext,
            /* [out] */ ByteBuffer & signedMessage);

        #if !defined(PLATFORM_UNIX)
        static Common::ErrorCode VerifyEmbeddedSignature(std::wstring const & fileName);
        #endif

        static Common::ErrorCode CreateAndACLPasswordFile(std::wstring const & passwordFilePath, SecureString & password, std::vector<std::wstring> const & machineAccountNamesForACL);
        static Common::ErrorCode GenerateRandomString(/* [out] */ SecureString & password);
        static void Base64StringToBytes(std::wstring const & encryptedValue, ByteBuffer & buffer);
        static std::wstring BytesToBase64String(std::byte const* bytesToEncode, unsigned int length);
        static std::wstring CertToBase64String(CertContextUPtr const & cert);

    private:
        static bool IsBase64(wchar_t c);
        static Common::ErrorCode GetKnownFolderName(int csidl, std::wstring const & relativePath, std::wstring & folderName);

        #if !defined(PLATFORM_UNIX)
        static Common::ErrorCode GetCertificatePrivateKeyFileName(
            CertContextUPtr const & certContext, 
            std::wstring & privateKeyFileName);
        static Common::ErrorCode GetCertificateByExtension(
            HCERTSTORE certStore,
            std::shared_ptr<X509FindValue> const & findValue,
            PCCertContext pPrevCertContext,
            PCCertContext & pCertContext);
        #endif


        static const std::string BASE64_CHARS;

#if defined(PLATFORM_UNIX)

        static const char alphanum[];

        static ErrorCode GetAllCertificates(
            X509StoreLocation::Enum certificateStoreLocation,
            std::wstring const & certificateStoreName,
            std::uint32_t storeOpenFlag,
            /* [out] */ std::vector<std::string> & certFiles);

        static bool IsMatch(
            PCCertContext pcertContext,
            std::shared_ptr<X509FindValue> const & findValue);
#else
        static PCCertContext GetCertificateFromStore(
            HCERTSTORE certStore,
            std::shared_ptr<X509FindValue> const & findValue,
            PCCertContext pPrevCertContext);
#endif
    };

    class CrlOfflineErrCache : public std::enable_shared_from_this<CrlOfflineErrCache>
    {
    public:
        static CrlOfflineErrCache & GetDefault();
        CrlOfflineErrCache();

        static bool CrlCheckingEnabled(std::uint32_t certChainFlags);

        std::uint32_t MaskX509CertChainFlags(Thumbprint const & cert, std::uint32_t flags, bool shouldIgnoreCrlOffline) const;
        void AddError(Thumbprint const & cert, CertContext const* certContext, std::uint32_t certChainFlagsUsed);
        void TryRemoveError(Thumbprint const & cert, std::uint32_t certChainFlagsUsed);
        void Update(Thumbprint const & cert, CertContext const* certContext, std::uint32_t certChainFlagsUsed, bool onlyCrlOfflineEncountered, bool matched);

        using HealthReportCallback = std::function<void(size_t errCount, std::wstring const & description)>;
        void SetHealthReportCallback(HealthReportCallback const & callback);

        struct ErrorRecord
        {
            ErrorRecord(CertContext const * cert, std::uint32_t certChainFlagsUsed, StopwatchTime time);

            std::shared_ptr<const CertContext> certContext_;
            std::uint32_t certChainFlagsUsed_;
            StopwatchTime failureTime_;
        };

        using CacheMap = std::map<Thumbprint, ErrorRecord>;

        CacheMap Test_GetCacheCopy() const;
        void Test_Reset();
        void Test_CheckCrl(std::uint32_t certChainFlags, std::uint32_t & errorStatus);

    private:
        void PurgeExpired_LockHeld(StopwatchTime now);
        void GetHealthReport_LockHeld(size_t & errCount, std::wstring & description); 
        void ReportHealth_LockHeld(size_t errCount, std::wstring const & description);
        void CleanUp();
        void ScheduleCleanup();

        void RecheckCrl(Thumbprint const & thumbprint, ErrorRecord const & errorRecord);

        mutable RwLock lock_;
        CacheMap cache_;
        bool cleanupActive_ = false;
        HealthReportCallback healthReportCallback_;

        // Test only
        StopwatchTime testStartTime_;
        StopwatchTime testEndTime_;
    };

    class InstallTestCertInScope
    {
        DENY_COPY(InstallTestCertInScope)

    public:
        InstallTestCertInScope(
            std::wstring const & subjectName = L"", // a guid common name will be generated
            const std::vector<std::wstring> *subjectAltNames = nullptr, // No Alt name extension added if it is null or empty.
            TimeSpan expiration = DefaultCertExpiry(),
            std::wstring const & storeName = X509Default::StoreName(),
            std::wstring const & keyContainerName = L"",
            X509StoreLocation::Enum storeLocation = X509Default::StoreLocation());

        InstallTestCertInScope(
            bool install,
            std::wstring const & subjectName = L"", // a guid common name will be generated
            const std::vector<std::wstring> *subjectAltNames = nullptr, // No Alt name extension added if it is null or empty.
            TimeSpan expiration = DefaultCertExpiry(),
            std::wstring const & storeName = X509Default::StoreName(),
            std::wstring const & keyContainerName = L"",
            X509StoreLocation::Enum storeLocation = X509Default::StoreLocation());

        ~InstallTestCertInScope();

        ErrorCode Install();
        void Uninstall(bool deleteKeyContainer = true);
        void DisableUninstall();

        PCCertContext CertContext() const;

#ifdef PLATFORM_UNIX
        X509Context const & X509ContextRef() const;
#endif

        Thumbprint::SPtr const & Thumbprint() const;
        std::wstring const & SubjectName() const;
        std::wstring const & StoreName() const;
        X509StoreLocation::Enum StoreLocation() const;

        CertContextUPtr DetachCertContext();
        CertContextUPtr const & GetCertContextUPtr() const;

        static TimeSpan DefaultCertExpiry();

    private:
        std::wstring const subjectName_;
        std::wstring const storeName_;
        X509StoreLocation::Enum const storeLocation_;
        CertContextUPtr certContext_;
        std::wstring keyContainerFilePath_;
        Thumbprint::SPtr thumbprint_;
        bool uninstallOnDestruction_;
    };
}
