module;

#include <iterator>
#include <sstream>
#include <vector>
#include <winerror.h>
#include "Common/FabricComponent.h"
#include "Common/ProcessUtility.h"
#include "Common/Sid.h"
#include "Common/TextTraceWriter.h"
#include "Common/Threadpool.h"
#include "Hosting2/ProcessActivator.Linux.h"
#include "Hosting2/ProcessActivationContext.Linux.h"
#include "Hosting2/ProcessConsoleRedirector.Linux.h"
namespace ServiceModel { struct DriverOptionDescription; }
#include "Hosting2/ContainerConfigHelper.h"

export module opensf.hosting.process;

// Instantiate the activation operations' weak owner and cgroup trace before import.
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, std::wstring const &, Common::StringLiteral const &,
    std::wstring const &, int const &, int const &) const;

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

    inline constexpr uint32 ControlCExitCode = STATUS_CONTROL_C_EXIT;
    inline constexpr uint32 ControlCErrorCode = ERROR_CONTROL_C_EXIT;

    inline Common::ErrorCode OpenProcessForWait(
        uint32 processId, Common::HandleUPtr & process, bool queryInformation = false)
    {
        auto const access = SYNCHRONIZE | (queryInformation ? PROCESS_QUERY_INFORMATION : 0);
        return Common::ProcessUtility::OpenProcess(access, FALSE, processId, process);
    }

    inline uid_t UserIdFromSid(Common::Sid const & sid)
    {
        return sid.GetSubAuthority(SID_SUBAUTH_ARRAY_UID);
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
