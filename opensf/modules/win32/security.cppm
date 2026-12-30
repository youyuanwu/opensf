module;

#include <winnt.h>

export module opensf.win32.security;

export using ::ACCESS_MASK;
export using ::ACL;
export using ::LSID;
export using ::PACL;
export using ::PLSID;
export using ::PSECURITY_DESCRIPTOR;
export using ::PSID;
export using ::SECURITY_DESCRIPTOR;
export using ::SECURITY_DESCRIPTOR_CONTROL;
export using ::SID;
export using ::SID_IDENTIFIER_AUTHORITY;
export using ::SID_NAME_USE;
export using enum ::SID_NAME_USE;
export using ::WELL_KNOWN_SID_TYPE;
export using enum ::WELL_KNOWN_SID_TYPE;

export namespace opensf::win32
{
    inline constexpr auto DebugPrivilege = SE_DEBUG_NAME;
    inline constexpr auto ReadControl = READ_CONTROL;
    inline constexpr auto WriteDac = WRITE_DAC;
    inline constexpr auto TokenDuplicate = TOKEN_DUPLICATE;
    inline constexpr auto GenericAll = GENERIC_ALL;
    inline constexpr auto GenericRead = GENERIC_READ;
    inline constexpr auto GenericWrite = GENERIC_WRITE;
    inline constexpr auto GenericExecute = GENERIC_EXECUTE;
    inline constexpr auto FileGenericRead = FILE_GENERIC_READ;
    inline constexpr auto FileReadData = FILE_READ_DATA;
    inline constexpr auto FileWriteData = FILE_WRITE_DATA;
    inline constexpr auto FileAllAccess = FILE_ALL_ACCESS;
    inline constexpr auto FileTraverse = FILE_TRAVERSE;
    inline constexpr auto Synchronize = SYNCHRONIZE;
    inline constexpr auto GroupDomainId = SECURITY_LINUX_DOMAIN_GROUP_RID;
    inline constexpr auto UserDomainId = SECURITY_LINUX_DOMAIN_RID;
    inline constexpr auto ProcessQueryLimitedInformation = PROCESS_QUERY_LIMITED_INFORMATION;
    inline constexpr auto UserIdIndex = SID_SUBAUTH_ARRAY_UID;
    inline constexpr auto DomainIndex = SID_SUBAUTH_ARRAY_DOMAIN;
    inline constexpr auto SubAuthorityCount = SID_SUBAUTH_ARRAY_SIZE;
    inline constexpr auto SidRevision = SID_REVISION;
    inline constexpr auto MaxSidSize = SECURITY_MAX_SID_SIZE;
    inline constexpr SID_IDENTIFIER_AUTHORITY LocalAuthority = SECURITY_LOCAL_SID_AUTHORITY;
}
