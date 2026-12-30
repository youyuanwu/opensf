// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif
import opensf.win32.certificates;
#include "Common/ByteBufferTypes.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/ScopedHeap.h"
#include "Common/X509FindType.h"
#include "Common/X509FindValue.h"

namespace Common 
{
    class FormatOptions;
    class TextWriter;

    class X509FindSubjectAltName : public Common::X509FindValue
    {
        DENY_COPY(X509FindSubjectAltName);

    public:
        typedef std::shared_ptr<X509FindSubjectAltName> SPtr;

        static ErrorCode Create(std::wstring const & nameTypeAndValue, /* [out] */ SPtr & result);
        static ErrorCode Create(CERT_ALT_NAME_ENTRY const & certAltName, /* [out] */ SPtr & result);

        X509FindSubjectAltName();

        ErrorCode Initialize(std::wstring const & nameTypeAndValue);
        ErrorCode Initialize(CERT_ALT_NAME_ENTRY const & certAltName);

        X509FindType::Enum Type() const override;
        void const * Value() const override;
        bool PrimaryValueEqualsTo(X509FindSubjectAltName const & other) const;

        void* PrimaryValueToPublicPtr(Common::ScopedHeap & heap) const override;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

    private:
        void OnWriteTo(Common::TextWriter & w, Common::FormatOptions const &) const override;
        bool EqualsTo(X509FindValue const & other) const override;

        CERT_ALT_NAME_ENTRY certAltName_;
        ByteBuffer nameBuffer_;
    };
}
