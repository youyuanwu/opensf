#pragma once

#include <memory>

namespace Hosting2
{
    class SecurityUser;
    using SecurityUserSPtr = std::shared_ptr<SecurityUser>;
    class ProcessDescription;
    using ProcessDescriptionUPtr = std::unique_ptr<ProcessDescription>;
    class IProcessActivationContext;
    using IProcessActivationContextSPtr = std::shared_ptr<IProcessActivationContext>;
    class ProcessActivationContext;
    using ProcessActivationContextSPtr = std::shared_ptr<ProcessActivationContext>;
    class ProcessConsoleRedirector;
    using ProcessConsoleRedirectorSPtr = std::shared_ptr<ProcessConsoleRedirector>;
}
