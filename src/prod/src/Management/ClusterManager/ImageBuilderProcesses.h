#pragma once

#include "Common/Handle.h"
#include "Common/ErrorCode.h"
#include <mutex>
#include <string>
#include <sys/types.h>
#include <vector>

namespace Management::ClusterManager
{
    class ImageBuilderProcesses
    {
    public:
        void Enable();
        bool IsEnabled() const;
        void Disable();
        void Abort(HANDLE process);

        Common::ErrorCode Start(std::wstring const & commandLine, std::vector<wchar_t> & environment,
            Common::HandleUPtr & process, pid_t & pid);
        void Finish(Common::HandleUPtr & process, pid_t pid, bool waitFailed);

        static DWORD const DisabledExitCode;
        static DWORD const AbortedExitCode;

    private:
        static void ReapAfterFailedWait(pid_t pid);

        // The waiting operation owns the handle until Finish removes it under this lock.
        mutable std::mutex lock_;
        bool enabled_ = false;
        std::vector<HANDLE> active_;
    };
}
