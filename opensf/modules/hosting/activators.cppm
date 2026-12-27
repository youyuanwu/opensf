module;

#include <memory>

namespace Hosting2
{
    class ApplicationHostCodePackageActivator;
    class InProcessApplicationHost;
    class SingleCodePackageApplicationHost;
}

export module opensf.hosting.activators;

export namespace Hosting2
{
    std::shared_ptr<ApplicationHostCodePackageActivator> CreateCodePackageActivator(InProcessApplicationHost & host);
    std::shared_ptr<ApplicationHostCodePackageActivator> CreateCodePackageActivator(SingleCodePackageApplicationHost & host);
}
