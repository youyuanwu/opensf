module;

#include <cstdint>
#include "Common/ComponentImports.h"
#include <iterator>
#include <sstream>
#include <vector>
#include "Hosting2/ProcessActivator.Linux.h"
#include "Hosting2/ProcessActivationContext.Linux.h"
#include "Hosting2/ProcessConsoleRedirector.Linux.h"
namespace ServiceModel { struct DriverOptionDescription; }
#include "Hosting2/ContainerConfigHelper.h"

export module opensf.hosting.process;
import std;
import opensf.win32.errors;
import opensf.win32.security;

export namespace Common
{
    using ::Common::Handle;
    using ::Common::HandleUPtr;
    using ::Common::ProcessWait;
    using ::Common::ProcessWaitSPtr;
    using ::Common::Threadpool;
}

export namespace ServiceModel
{
    using ::ServiceModel::ResourceGovernancePolicyDescription;
    using ::ServiceModel::ServicePackageResourceGovernanceDescription;
}

export namespace Hosting2
{
    using ::Hosting2::ContainerConfigHelper;
    using ::Hosting2::ProcessActivationContext;
    using ::Hosting2::ProcessActivator;
    using ::Hosting2::ProcessConsoleRedirector;

    inline constexpr std::uint32_t ControlCExitCode = opensf::abi::ControlCStatus;
    inline constexpr std::uint32_t ControlCErrorCode = opensf::win32::ControlCExit;

    inline Common::ErrorCode OpenProcessForWait(
        std::uint32_t processId, Common::HandleUPtr & process, bool queryInformation = false)
    {
        auto const access = opensf::win32::Synchronize | (queryInformation ? opensf::abi::ProcessQueryInformation : 0);
        return Common::ProcessUtility::OpenProcess(access, false, processId, process);
    }

    inline uid_t UserIdFromSid(Common::Sid const & sid)
    {
        return sid.GetSubAuthority(opensf::win32::UserIdIndex);
    }

    inline std::vector<std::string> SplitProcessArguments(std::string const & arguments)
    {
        std::istringstream input(arguments);
        return {std::istream_iterator<std::string>(input), std::istream_iterator<std::string>()};
    }

    // The worker finishes reading these borrowed arguments before StartProcess returns.
    Common::ErrorCode StartProcess(
        char * filename, char ** argv, char ** envp, char * workdir, uid_t uid, bool detach,
        Common::ProcessWait::WaitCallback const & callback, pid_t & processId,
        ServiceModel::ResourceGovernancePolicyDescription const * resourceGovernance,
        ServiceModel::ServicePackageResourceGovernanceDescription const * packageGovernance,
        std::string const & cgroupName);
}
