module;

#include "Common/ProcessWait.h"

namespace ServiceModel
{
    struct ResourceGovernancePolicyDescription;
    struct ServicePackageResourceGovernanceDescription;
}

export module opensf.hosting.process;

export namespace Hosting2
{
    // The worker finishes reading these borrowed arguments before StartProcess returns.
    Common::ErrorCode StartProcess(
        char * filename, char ** argv, char ** envp, char * workdir, uid_t uid, bool detach,
        Common::ProcessWait::WaitCallback const & callback, pid_t & processId,
        ServiceModel::ResourceGovernancePolicyDescription const * resourceGovernance,
        ServiceModel::ServicePackageResourceGovernanceDescription const * packageGovernance,
        std::string const & cgroupName);
}
