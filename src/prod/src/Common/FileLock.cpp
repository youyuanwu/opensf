// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FileLock.h"
#include "Common/Environment.h"
#include "Common/File.h"
#include "Common/FileAdapters.h"
#include "Common/Path.h"
#include "Common/TimeoutHelper.h"

import std;
import opensf.common.tracing;
import opensf.os.file;
import opensf.os.process;
import opensf.win32.errors;

namespace Common
{
    struct FileLockState
    {
        opensf::os::file lock;
        File marker;
    };

    namespace
    {
        namespace os = opensf::os;
        namespace fs = std::filesystem;

        std::wstring LockPath(std::wstring const & path)
        {
            // Keep the adjacent lock names shared with managed ImageStore on Windows.
            if (os::supports_delete_sharing()) { return path + L".ReaderLock"; }
            auto folder = Path::Combine(Environment::GetObjectFolder(), L"file.lock");
            return Path::Combine(folder, Path::IsPathRooted(path) ? path.substr(1) : path) + L".RWLock";
        }

        std::wstring MarkerPath(std::wstring const & path, std::wstring const & lockPath)
        {
            return os::supports_delete_sharing() ? path + L".WriterLock" : lockPath + L".WriteInProgress";
        }

        Result<os::file> AcquireFile(std::wstring const & path, bool reader, bool direct, TimeSpan timeout)
        {
            TimeoutHelper timer(timeout);
            auto native = FileAdapters::NativePath(path);
            if (!os::supports_delete_sharing() && native.has_parent_path())
            {
                std::error_code error;
                fs::create_directories(native.parent_path(), error);
                if (error) { return std::unexpected(FileAdapters::ToError(error)); }
            }

            os::file_options options{
                .access = reader ? os::file_access::read : os::file_access::write,
                .creation = os::file_creation::open_or_create,
                .lock = reader ? os::file_lock::shared : os::file_lock::exclusive,
                .share = reader || direct ? os::file_share::read : os::file_share::none,
                .permissions = fs::perms::owner_read | fs::perms::owner_write |
                               fs::perms::group_read | fs::perms::group_write};

            using namespace std::chrono_literals;
            auto delay = 1ms;
            for (;;)
            {
                // open() applies try_lock before returning the owning handle.
                auto opened = os::file::open(native, options);
                if (opened) { return std::move(*opened); }
                auto error = opened.error();
                if (error != std::errc::resource_unavailable_try_again && error != std::errc::no_lock_available &&
                    FileAdapters::ToWin32Error(error) != opensf::win32::SharingViolation)
                {
                    return std::unexpected(FileAdapters::ToError(error));
                }

                auto remaining = timer.GetRemainingTime();
                if (remaining <= TimeSpan::Zero) { break; }
                using Ticks = std::chrono::duration<std::int64_t, std::ratio<1, TimeSpan::TicksPerSecond>>;
                std::this_thread::sleep_for(std::min(Ticks(remaining.get_Ticks()), Ticks(delay)));
                if (timer.IsExpired) { break; }
                delay = std::min(delay * 2, 100ms);
            }

            return std::unexpected(!direct && os::supports_delete_sharing()
                ? ErrorCodeValue::SharingAccessLockViolation : ErrorCodeValue::Timeout);
        }
    }

    template<bool IsReaderLock>
    FileLock<IsReaderLock>::FileLock(std::wstring const & path)
        : path_(LockPath(path)), markerPath_(MarkerPath(path, path_))
    {
    }

    template<bool IsReaderLock>
    FileLock<IsReaderLock>::FileLock(std::wstring const & path, DirectLock)
        : path_(path)
    {
    }

    template<bool IsReaderLock>
    FileLock<IsReaderLock>::~FileLock()
    {
        Release();
    }

    template<bool IsReaderLock>
    ErrorCode FileLock<IsReaderLock>::Acquire(TimeSpan timeout)
    {
        if (state_) { return ErrorCodeValue::Success; }
        auto acquired = AcquireFile(path_, IsReaderLock, markerPath_.empty(), timeout);
        if (!acquired) { return acquired.error(); }
        auto state = std::make_unique<FileLockState>();
        state->lock = std::move(*acquired);

        if constexpr (IsReaderLock)
        {
            if (File::Exists(markerPath_)) { return ErrorCodeValue::CorruptedImageStoreObjectFound; }
        }
        else if (!markerPath_.empty())
        {
            auto marker = File::open(markerPath_, {FileMode::OpenOrCreate, FileAccess::Write});
            if (!marker) { return marker.error(); }
            state->marker = std::move(*marker);
        }
        else if (os::supports_delete_sharing())
        {
            std::wstring machine;
            Environment::GetMachineName(machine);
            auto owner = wformatString("machine={0},pid={1}", machine, os::process_id());
            if (!state->lock.write_all(std::as_bytes(std::span(owner))))
            {
                Trace.WriteWarning("FileLock", "Failed to write owner information to {0}", path_);
            }
        }

        state_ = std::move(state);
        return ErrorCodeValue::Success;
    }

    template<bool IsReaderLock>
    bool FileLock<IsReaderLock>::Release()
    {
        auto state = std::move(state_);
        if (!state) { return false; }
        bool success = true;
        if (state->marker.IsValid())
        {
            // Remove the marker while readers are still excluded.
            success = state->marker.close().has_value() && File::Delete2(markerPath_).IsSuccess();
            if (!success) { Trace.WriteWarning("FileLock", "Failed to remove writer marker {0}", markerPath_); }
        }
        auto closed = state->lock.close();
        // POSIX waiters may still hold the old inode. Unlinking it would split the lock.
        if (os::supports_delete_sharing()) { File::Delete2(path_); }
        return success && closed.has_value();
    }

    template<bool IsReaderLock>
    std::wstring FileLock<IsReaderLock>::Test_GetWriteInProgressMarkerPath(std::wstring const & path)
    {
        return MarkerPath(path, LockPath(path));
    }

    template class FileLock<true>;
    template class FileLock<false>;
}
