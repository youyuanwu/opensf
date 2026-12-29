#pragma once

#include "Common/Handle.h"
#include "Common/ErrorCode.h"
#include "Common/NativeHandle.h"
#include "Common/Win32Types.h"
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
        void Abort(Common::NativeHandle process);

        Common::ErrorCode Start(std::wstring const & commandLine, std::vector<wchar_t> & environment,
            Common::HandleUPtr & process, pid_t & pid);
        void Finish(Common::HandleUPtr & process, pid_t pid, bool waitFailed);

        static Common::Win32ULong const DisabledExitCode;
        static Common::Win32ULong const AbortedExitCode;

    private:
        static void ReapAfterFailedWait(pid_t pid);

        // The waiting operation owns the handle until Finish removes it under this lock.
        mutable std::mutex lock_;
        bool enabled_ = false;
        std::vector<Common::NativeHandle> active_;
    };
}
