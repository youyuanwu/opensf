module;

#include <wincrypt.h>

export module opensf.win32.certificates;

export using ::CERT_ALT_NAME_ENTRY;
export using ::CERT_RDN;
export using ::CERT_RDN_ATTR;
export using ::CRYPT_BIT_BLOB;
export using ::CRYPT_DATA_BLOB;
export using ::CRYPT_HASH_BLOB;
export using ::PCERT_ALT_NAME_ENTRY;
export using ::PCERT_NAME_BLOB;

export namespace opensf::win32
{
    inline constexpr auto CommonNameOid = szOID_COMMON_NAME;
    inline constexpr auto Sha1RsaOid = szOID_RSA_SHA1RSA;
    inline constexpr auto ReadOnlyStore = CERT_STORE_READONLY_FLAG;
    inline constexpr auto LegacySubjectAltNameOid = szOID_SUBJECT_ALT_NAME;
    inline constexpr auto SubjectAltNameOid = szOID_SUBJECT_ALT_NAME2;
    inline constexpr auto ClientAuthOid = szOID_PKIX_KP_CLIENT_AUTH;
    inline constexpr auto ServerAuthOid = szOID_PKIX_KP_SERVER_AUTH;
    inline constexpr auto RdnAnyType = CERT_RDN_ANY_TYPE;
    inline constexpr auto DnsName = CERT_ALT_NAME_DNS_NAME;
    inline constexpr auto UnicodeRdnAttributes = CERT_UNICODE_IS_RDN_ATTRS_FLAG;
    inline constexpr auto CheckEndCert = CERT_CHAIN_REVOCATION_CHECK_END_CERT;
    inline constexpr auto CheckChain = CERT_CHAIN_REVOCATION_CHECK_CHAIN;
    inline constexpr auto CheckChainExcludeRoot = CERT_CHAIN_REVOCATION_CHECK_CHAIN_EXCLUDE_ROOT;
    inline constexpr auto CheckCacheOnly = CERT_CHAIN_REVOCATION_CHECK_CACHE_ONLY;
}
