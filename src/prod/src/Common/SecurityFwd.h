#pragma once

#include <memory>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif

namespace Common
{
    class AccessToken;
    class ProfileHandle;
    class SecurityDescriptor;
    class Sid;

    using AccessTokenSPtr = std::shared_ptr<AccessToken>;
    using AccessTokenUPtr = std::unique_ptr<AccessToken>;
    using ProfileHandleSPtr = std::shared_ptr<ProfileHandle>;
    using SecurityDescriptorSPtr = std::shared_ptr<SecurityDescriptor>;
    using SidSPtr = std::shared_ptr<Sid>;
    using SidUPtr = std::unique_ptr<Sid>;

#if defined(PLATFORM_UNIX)
    using SidPointer = void *;
#else
    using SidPointer = ::PSID;
#endif
}
