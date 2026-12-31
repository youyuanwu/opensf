// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/File.h"
#include "Common/FilePlatform.h"
#include "Common/DateTimeInterop.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"
#include "Common/Throw.h"
#include <windows.h>

import std;
import opensf.common.tracing;
import opensf.os.error;
import opensf.win32.errors;

namespace Common
{
    namespace fs = std::filesystem;
    StringLiteral const TraceSource("File");

    std::uint32_t FilePlatform::ToWin32Error(std::error_code error)
    {
        if (!error) { return opensf::win32::Success; }
        if (error.category() == std::system_category() || error.category() == opensf::os::windows_error_code(0).category())
        {
            return error.value();
        }
        if (error == std::errc::permission_denied) { return opensf::win32::AccessDenied; }
        return opensf::win32::GenFailure;
    }

    fs::path FilePlatform::NativePath(std::wstring const & path) { return Path::ConvertToNtPath(path); }
    std::wstring FilePlatform::SfPath(fs::path const & path) { return path.native(); }
    FilePlatform::SystemTime FilePlatform::ToSystemTime(fs::file_time_type time)
    {
        return std::chrono::clock_cast<std::chrono::system_clock>(time);
    }

    ErrorCode File::SearchResults::Load()
    {
        WIN32_FIND_DATAW data;
        auto handle = ::FindFirstFileW(Path::ConvertToNtPath(pattern_).c_str(), &data);
        if (handle == INVALID_HANDLE_VALUE) { return ErrorCode::FromWin32Error(); }
        std::unique_ptr<void, decltype(&::FindClose)> guard(handle, ::FindClose);
        do
        {
            entries_.push_back({
                data.cFileName,
                static_cast<FileAttributes::Enum>(data.dwFileAttributes),
                (static_cast<std::uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow,
                DateTimeInterop::FromFileTime(data.ftCreationTime),
                DateTimeInterop::FromFileTime(data.ftLastAccessTime),
                DateTimeInterop::FromFileTime(data.ftLastWriteTime)});
        } while (::FindNextFileW(handle, &data));
        if (::GetLastError() != ERROR_NO_MORE_FILES) { return ErrorCode::FromWin32Error(); }
        return ErrorCodeValue::Success;
    }

    File::NativeHandle File::InvalidHandle() noexcept { return INVALID_HANDLE_VALUE; }
    File::File(NativeHandle handle) : handle_(CheckHandle(InvalidHandle(), handle, "handle")) {}
    bool File::IsValid() const { return handle_ != InvalidHandle(); }

    File::Result<void> File::CloseNative(NativeHandle handle)
    {
        if (!::CloseHandle(handle)) { return std::unexpected(opensf::os::last_error_code()); }
        return {};
    }

    File::Result<File> File::open(std::filesystem::path const & path, FileOpenOptions options)
    {
        File file;
        file.fileName_ = path.native();
        file.handle_ = ::CreateFileW(Path::ConvertToNtPath(file.fileName_).c_str(), options.access, options.share, nullptr,
            options.mode, options.attributes, nullptr);
        if (!file.IsValid()) { return std::unexpected(opensf::os::last_error_code()); }
        file.owned_ = true;
        return file;
    }

    File::Result<File::NativeHandle> File::duplicate_handle() const
    {
        HANDLE duplicate;
        if (!::DuplicateHandle(::GetCurrentProcess(), handle_, ::GetCurrentProcess(), &duplicate, 0, false, DUPLICATE_SAME_ACCESS))
        {
            return std::unexpected(opensf::os::last_error_code());
        }
        return duplicate;
    }

    File::Result<DateTime> File::last_write_time() const
    {
        FILETIME time;
        if (!::GetFileTime(handle_, nullptr, nullptr, &time)) { return std::unexpected(opensf::os::last_error_code()); }
        return DateTimeInterop::FromFileTime(time);
    }

    File::Result<std::size_t> File::read(std::span<std::byte> buffer)
    {
        if (buffer.empty()) { return 0; }
        DWORD count;
        auto length = static_cast<DWORD>(std::min<std::size_t>(buffer.size(), MAXDWORD));
        if (!::ReadFile(handle_, buffer.data(), length, &count, nullptr))
        {
            return std::unexpected(opensf::os::last_error_code());
        }
        return static_cast<std::size_t>(count);
    }

    File::Result<std::size_t> File::write(std::span<std::byte const> buffer)
    {
        if (buffer.empty()) { return 0; }
        DWORD count;
        auto length = static_cast<DWORD>(std::min<std::size_t>(buffer.size(), MAXDWORD));
        if (!::WriteFile(handle_, buffer.data(), length, &count, nullptr))
        {
            return std::unexpected(opensf::os::last_error_code());
        }
        return static_cast<std::size_t>(count);
    }

    File::Result<std::uint64_t> File::size() const
    {
        LARGE_INTEGER length;
        if (!::GetFileSizeEx(handle_, &length)) { return std::unexpected(opensf::os::last_error_code()); }
        return length.QuadPart;
    }

    File::Result<void> File::resize(std::int64_t length)
    {
        FILE_END_OF_FILE_INFO info{};
        info.EndOfFile.QuadPart = length;
        if (!::SetFileInformationByHandle(handle_, FileEndOfFileInfo, &info, sizeof(info)))
        {
            return std::unexpected(opensf::os::last_error_code());
        }
        return {};
    }

    File::Result<std::uint64_t> File::seek(std::int64_t offset, SeekOrigin::Enum origin)
    {
        LARGE_INTEGER position, delta;
        delta.QuadPart = offset;
        if (!::SetFilePointerEx(handle_, delta, &position, static_cast<DWORD>(origin)))
        {
            return std::unexpected(opensf::os::last_error_code());
        }
        return position.QuadPart;
    }

    File::Result<void> File::flush()
    {
        if (!::FlushFileBuffers(handle_)) { return std::unexpected(opensf::os::last_error_code()); }
        return {};
    }

    ErrorCode File::GetAttributes(std::wstring const & path, FileAttributes::Enum & attributes)
    {
        auto result = ::GetFileAttributesW(Path::ConvertToNtPath(path).c_str());
        attributes = static_cast<FileAttributes::Enum>(result);
        if (result == INVALID_FILE_ATTRIBUTES) { return ErrorCode::FromWin32Error(); }
        return ErrorCodeValue::Success;
    }

    ErrorCode File::SetAttributes(std::wstring const & path, FileAttributes::Enum attributes)
    {
        if (!::SetFileAttributesW(Path::ConvertToNtPath(path).c_str(), attributes))
        {
            return ErrorCode::FromWin32Error();
        }
        return ErrorCodeValue::Success;
    }

    ErrorCode File::FlushVolume(wchar_t driveLetter)
    {
        if (driveLetter == NULL)
        {
            return ErrorCodeValue::ArgumentNull;
        }

        ErrorCode error(ErrorCodeValue::Success);
        std::wstring volumePath = L"\\\\.\\";
        volumePath.push_back(driveLetter);
        volumePath.push_back(L':');
        ::HANDLE volumeHandle = ::CreateFile(volumePath.c_str(), FILE_GENERIC_WRITE, Common::FileShare::ReadWrite, nullptr, Common::FileMode::Open, FILE_FLAG_OVERLAPPED, nullptr);

        if (volumeHandle == INVALID_HANDLE_VALUE)
        {
            error = ErrorCode::FromWin32Error();
            if (error.IsError(ErrorCodeValue::AccessDenied))
            {
                Trace.WriteError(
                    TraceSource,
                    "failed to obtain volume handle '{0}' due to permissions issue. Error {1}.",
                    volumePath.c_str(),
                    error);
            }
            else
            {
                Trace.WriteError(
                    TraceSource,
                    "failed to obtain volume handle '{0}' error {1}.",
                    volumePath.c_str(),
                    error);
            }

            return error;
        }

        BOOL result = ::FlushFileBuffers(volumeHandle);
        if (!result)
        {
            error = ErrorCode::FromWin32Error();
            Trace.WriteError(
                TraceSource,
                "FlushVolume failed to execute FlushFileBuffers on volume '{0}' handle '{1}' error {2}. This may be the result of a permissions issue.",
                volumePath.c_str(),
                volumeHandle,
                error);
        }

        if (!::CloseHandle(volumeHandle))
        {
            ErrorCode handleCloseError = ErrorCode::FromWin32Error();
            Trace.WriteError(
                TraceSource,
                "FlushVolume failed to CloseHandle on volume '{0}' handle '{1}' error {2}.",
                volumePath.c_str(),
                volumeHandle,
                handleCloseError);

            if (error.IsSuccess()) // Don't overwrite initial errorcode if previous call failed)
            {
                error = handleCloseError;
            }
        }

        return error;
    }

    bool File::Delete(std::wstring const & path, NOTHROW, bool const deleteReadonly)
    {
        if (deleteReadonly)
        {
            FileAttributes::Enum attributes;
            ErrorCode attribError = File::GetAttributes(path, attributes);
            bool isReadOnlySet = (attributes & FileAttributes::ReadOnly) != 0;
            if (attribError.IsSuccess() && isReadOnlySet)
            {
                attributes = FileAttributes::Enum(attributes & ~FileAttributes::ReadOnly);
                attribError = File::SetAttributes(path, attributes);
                if (!attribError.IsSuccess())
                {
                    Trace.WriteError(
                        TraceSource,
                        L"File.Delete",
                        "SetFileAttributes failed with the following error {0}",
                        attribError);
                }
            }
        }
        auto ntPath = Path::ConvertToNtPath(path);
        return (::DeleteFileW(ntPath.c_str()) != 0);
    }

    ErrorCode File::Replace(std::wstring const & replacedFileName, std::wstring const & replacementFileName, std::wstring const & backupFileName, bool ignoreMergeErrors)
    {
        auto ntPathReplacedFileName = Path::ConvertToNtPath(replacedFileName);
        auto ntPathReplacementFileName = Path::ConvertToNtPath(replacementFileName);
        std::wstring ntPathBackupFileName;
        if (backupFileName.length() != 0)
        {
            ntPathBackupFileName = Path::ConvertToNtPath(backupFileName);
        }

        BOOL success = ::ReplaceFileW(
            ntPathReplacedFileName.c_str(),
            ntPathReplacementFileName.c_str(),
            (backupFileName.length() == 0) ? NULL : ntPathBackupFileName.c_str(),
            ignoreMergeErrors ? REPLACEFILE_IGNORE_MERGE_ERRORS : 0,
            0,
            0);

        if (!success)
        {
            return ErrorCode::FromWin32Error();
        }

        return ErrorCode::Success();
    }

    ErrorCode File::Move( const std::wstring& SourceFile, const std::wstring& DestFile, bool throwIfFail)
    {
        auto flag = Common::MoveFileMode::WriteThrough;
        auto ntPathSourceFile = Path::ConvertToNtPath(SourceFile);
        auto ntPathDestFile = Path::ConvertToNtPath(DestFile);
        auto retval =  ::MoveFileExW(
            ntPathSourceFile.c_str(),
            ntPathDestFile.c_str(),
            Common::MoveFileMode::ReplaceExisting | flag);

        if (throwIfFail) CHK_WBOOL(retval);

        ErrorCode err;
        if (retval == false)
        {
            err = ErrorCode::FromWin32Error();
        }

        return err;
    }

    temporary_file::temporary_file(std::wstring const & fileName)
    {
        file_ = File::require(File::open(fileName, {FileMode::OpenOrCreate, FileAccess::All, FileShare::ReadWriteDelete,
            static_cast<FileAttributes::Enum>(FileAttributes::Temporary | FileAttributes::DeleteOnClose)}));
    }

    temporary_file::~temporary_file() = default;

    ErrorCode File::Copy(const std::wstring & src, const std::wstring & dest, bool overwrite)
    {
        BOOL result = ::CopyFileW(Path::ConvertToNtPath(src).c_str(), Path::ConvertToNtPath(dest).c_str(), !overwrite);
        if (result)
        {
            return ErrorCode::Success();
        }
        else
        {
            return ErrorCode::FromWin32Error();
        }
    }

    ErrorCode File::MoveTransacted(const std::wstring& source, const std::wstring& destination, bool overwrite)
    {
        bool isReadOnly = false;
        DWORD flag = Common::MoveFileMode::WriteThrough;
        FileAttributes::Enum fileAttributes = FileAttributes::None;
        std::wstring srcUncPath = Path::ConvertToNtPath(source);
        std::wstring destUncPath = Path::ConvertToNtPath(destination);
        if (overwrite)
        {
            if (File::Exists(destination))
            {
                auto error = File::GetAttributes(destination, fileAttributes);
                if (!error.IsSuccess()) { return error; }
                if (fileAttributes & Common::FileAttributes::ReadOnly)
                {
                    isReadOnly = true;
                    error = File::SetAttributes(destination, static_cast<FileAttributes::Enum>(fileAttributes & ~FileAttributes::ReadOnly));
                    if (!error.IsSuccess()) { return error; }
                }
                if (!File::Delete(destination, NOTHROW()))
                {
                    return ErrorCode::FromWin32Error();
                }
            }

            flag = flag | Common::MoveFileMode::ReplaceExisting;
        }

        if (!::MoveFileExW(srcUncPath.c_str(), destUncPath.c_str(), flag))
        {
            return ErrorCode::FromWin32Error();
        }

        if (isReadOnly)
        {
            return File::SetAttributes(destination, fileAttributes);
        }
        return ErrorCodeValue::Success;
    }

    std::string File::GetFileAccessDiagnostics(std::string const &)
    {
        return {};
    }
}
