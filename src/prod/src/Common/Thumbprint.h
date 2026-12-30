// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#if defined(PLATFORM_UNIX)
#include <opensf/crypto_blob.h>
#endif
#include "Common/CertificateTypes.h"
#include "Common/ErrorCode.h"
#include "Common/Win32Types.h"
#include "Common/X509FindType.h"
#include "Common/X509FindValue.h"
#include "Common/X509Identity.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;

    class Thumbprint : public X509FindValue, public X509Identity
    {
    public:
        typedef std::shared_ptr<Thumbprint> SPtr;
        static constexpr std::size_t DefaultHashSize = 20;

        static ErrorCode Create(std::wstring const & str, /* [out] */ SPtr & result);
        static ErrorCode Create(PCCertContext certContext, /* [out] */ SPtr & result);

        Thumbprint();
        Thumbprint(Thumbprint const & other);
        Thumbprint(Thumbprint && other);

        ErrorCode Initialize(std::wstring const & hashValue);
        ErrorCode Initialize(PCCertContext certContext);

        X509FindType::Enum Type() const override;
        void const * Value() const override; // returns address of CRYPT_HASH_BLOB
        unsigned char const * Hash() const;
        Win32ULong HashSizeInBytes() const;

        bool CertChainShouldBeVerified() const;

        bool PrimaryValueEqualsTo(Thumbprint const & other) const;
        Thumbprint & operator = (Thumbprint const & other);
        Thumbprint & operator = (Thumbprint && other);

        bool operator == (Thumbprint const & rhs) const;
        bool operator != (Thumbprint const & rhs) const;
        bool operator < (Thumbprint const & rhs) const;

        bool operator == (X509Identity const & rhs) const override; // override X509Identity
        bool operator < (X509Identity const & rhs) const override; // override X509Identity

        X509Identity::Type IdType() const override;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

    private:
        void SetBlobValue();
        void OnWriteTo(Common::TextWriter & w, Common::FormatOptions const &) const override;
        bool EqualsTo(X509FindValue const & other) const override; // override X509FindValue

        std::vector<unsigned char> buffer_;
#if defined(PLATFORM_UNIX)
        opensf_crypto_blob value_;
#else
        CRYPT_HASH_BLOB value_;
#endif
        bool certChainShouldBeVerified_;
    };
}
