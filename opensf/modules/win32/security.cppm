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
    // SDK macros can be signed long on LP64. Keep mask operations unsigned and 32-bit.
    inline constexpr ACCESS_MASK ReadControl = READ_CONTROL;
    inline constexpr ACCESS_MASK WriteDac = WRITE_DAC;
    inline constexpr ACCESS_MASK TokenDuplicate = TOKEN_DUPLICATE;
    inline constexpr ACCESS_MASK GenericAll = GENERIC_ALL;
    inline constexpr ACCESS_MASK GenericRead = GENERIC_READ;
    inline constexpr ACCESS_MASK GenericWrite = GENERIC_WRITE;
    inline constexpr ACCESS_MASK GenericExecute = GENERIC_EXECUTE;
    inline constexpr ACCESS_MASK FileGenericRead = FILE_GENERIC_READ;
    inline constexpr ACCESS_MASK FileReadData = FILE_READ_DATA;
    inline constexpr ACCESS_MASK FileWriteData = FILE_WRITE_DATA;
    inline constexpr ACCESS_MASK FileAllAccess = FILE_ALL_ACCESS;
    inline constexpr ACCESS_MASK FileTraverse = FILE_TRAVERSE;
    inline constexpr ACCESS_MASK Synchronize = SYNCHRONIZE;
    inline constexpr ACCESS_MASK ProcessQueryLimitedInformation = PROCESS_QUERY_LIMITED_INFORMATION;
    inline constexpr auto GroupDomainId = SECURITY_LINUX_DOMAIN_GROUP_RID;
    inline constexpr auto UserDomainId = SECURITY_LINUX_DOMAIN_RID;
    inline constexpr auto UserIdIndex = SID_SUBAUTH_ARRAY_UID;
    inline constexpr auto DomainIndex = SID_SUBAUTH_ARRAY_DOMAIN;
    inline constexpr auto SubAuthorityCount = SID_SUBAUTH_ARRAY_SIZE;
    inline constexpr auto SidRevision = SID_REVISION;
    inline constexpr auto MaxSidSize = SECURITY_MAX_SID_SIZE;
    inline constexpr SID_IDENTIFIER_AUTHORITY LocalAuthority = SECURITY_LOCAL_SID_AUTHORITY;
}
