#pragma once

#if defined(PLATFORM_UNIX)
#include <openssl/types.h>
using CertContext = X509;
#else
#include <windows.h>
#include <wincrypt.h>
using CertContext = CERT_CONTEXT;
#endif

namespace Common
{
    using PCertContext = CertContext *;
#if defined(PLATFORM_UNIX)
    using PCCertContext = PCertContext;
#else
    using PCCertContext = CertContext const *;
#endif
}
