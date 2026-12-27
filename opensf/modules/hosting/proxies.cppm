module;

#include "Hosting2/HostingPointers.h"

namespace Hosting2 { class ApplicationHostIsolationContext; }

export module opensf.hosting.proxies;

export namespace Hosting2
{
    ApplicationHostProxySPtr CreateInProcessHostProxy(
        HostingSubsystemHolder const & hostingHolder,
        std::wstring const & hostId,
        ApplicationHostIsolationContext const & isolationContext,
        CodePackageInstanceSPtr const & codePackageInstance);

    ApplicationHostProxySPtr CreateMultiPackageHostProxy(
        HostingSubsystemHolder const & hostingHolder,
        std::wstring const & hostId,
        ApplicationHostIsolationContext const & isolationContext,
        CodePackageInstanceSPtr const & codePackageInstance);
}
