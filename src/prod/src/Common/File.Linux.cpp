// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/File.h"
#include "Common/File.Linux.h"
#include "Common/FilePlatform.h"
#include "Common/OperationFlags.h"
#include "Common/ProcessUtility.h"
#include "Common/SecurityUtility.h"
#include "Common/StringLiteral.h"
#include "Common/Throw.h"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <sys/file.h>
#include <sys/fsuid.h>
#include <sys/stat.h>
#include <unistd.h>

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.error;
import opensf.win32.errors;
import opensf.win32.records;

namespace Common
{
    namespace fs = std::filesystem;
    using FilePlatform::NativePath;
    StringLiteral const TraceSource("File");

    std::uint32_t FilePlatform::ToWin32Error(std::error_code error)
    {
        if (!error) { return opensf::win32::Success; }
        if (error.category() == opensf::os::windows_error_code(0).category()) { return error.value(); }
        switch (error.value())
        {
        case ENOENT: return opensf::win32::PathNotFound;
        case ENAMETOOLONG: return opensf::win32::FilenameExcedRange;
        case ENOTDIR: return opensf::win32::PathNotFound;
        case EACCES: return opensf::win32::AccessDenied;
        case EPERM: return opensf::win32::AccessDenied;
        case EROFS: return opensf::win32::AccessDenied;
        case EISDIR: return opensf::win32::AccessDenied;
        case EEXIST: return opensf::win32::AlreadyExists;
        case ENOTEMPTY: return opensf::win32::DirNotEmpty;
        case EBADF: return opensf::win32::InvalidHandle;
        case ENOMEM: return opensf::win32::NotEnoughMemory;
        case EBUSY: return opensf::win32::Busy;
        case ENOSPC: return opensf::win32::DiskFull;
        case EDQUOT: return opensf::win32::DiskFull;
        case ELOOP: return opensf::win32::BadPathname;
        case EIO: return opensf::win32::WriteFault;
        case ERANGE: return opensf::win32::BadPathname;
        default: return opensf::win32::GenFailure;
        }
    }

    fs::path FilePlatform::NativePath(std::wstring const & path)
    {
        auto value = StringUtility::Utf16ToUtf8(path);
        std::replace(value.begin(), value.end(), '\\', '/');
        while (value.size() > 1 && value.back() == '/') { value.pop_back(); }
        return value;
    }

    std::wstring FilePlatform::SfPath(fs::path const & path)
    {
        return StringUtility::Utf8ToUtf16(path.native());
    }

    FilePlatform::SystemTime FilePlatform::ToSystemTime(fs::file_time_type time)
    {
        return std::chrono::file_clock::to_sys(time);
    }

    bool FilePlatform::GlobMatch(const char *str, const char *pat)
    {
        if (!str || !pat) return false;

        if (*pat == 0) return (*str == 0);
        if (*str == 0)
        {
            //If your pattern is *foo* and str is foo then this case will handle this.
            while (*pat && *pat == '*')
            {
                pat++;
            }

            return (*pat == 0);
        }

        switch (*pat)
        {
            case '?':
                return (*str) ? GlobMatch(str + 1, pat + 1) : false;

            case '*':
                for(std::size_t i = 0; i <= std::strlen(str); i++)
                {
                    if (GlobMatch(str + i, pat + 1)) return true;
                }
                return false;

            default:
                return (*str == *pat && GlobMatch(str + 1, pat + 1));
        }
        return false;
    }

    static FileAttributes::Enum ToFileAttributes(bool directory, bool symlink, fs::perms permissions)
    {
        namespace attributes = Common::FileAttributes;
        unsigned int flags = directory ? attributes::Directory : attributes::None;
        if (symlink) { flags |= attributes::ReparsePoint; }
        if ((permissions & (fs::perms::owner_read | fs::perms::owner_write)) == fs::perms::owner_read)
        {
            flags |= attributes::ReadOnly;
        }
        return flags == attributes::None ? attributes::Normal : static_cast<attributes::Enum>(flags);
    }

    bool FilePlatform::ReadProperties(fs::directory_entry const & entry, FileProperties & data)
    {
        // Follow links for target metadata, but retain the link attribute itself.
        struct stat info;
        if (stat(entry.path().c_str(), &info) != 0) { return false; }
        std::error_code error;
        auto symlink = entry.is_symlink(error);
        if (error) { return false; }
        data.name = SfPath(entry.path().filename());
        data.attributes = ToFileAttributes(S_ISDIR(info.st_mode), symlink, static_cast<fs::perms>(info.st_mode));
        data.size = info.st_size;
        data.creationTime = DateTime::FromUnixTime(info.st_ctime, info.st_ctim.tv_nsec);
        data.lastAccessTime = DateTime::FromUnixTime(info.st_atime, info.st_atim.tv_nsec);
        data.lastWriteTime = DateTime::FromUnixTime(info.st_mtime, info.st_mtim.tv_nsec);
        return true;
    }

    ErrorCode File::SearchResults::Load()
    {
        auto search = NativePath(pattern_);
        auto pattern = search.filename();
        auto directory = search.has_parent_path() ? search.parent_path() : fs::path(".");
        std::error_code error;
        for (fs::directory_iterator it(directory, error); !error && it != fs::directory_iterator{}; it.increment(error))
        {
            if (!FilePlatform::GlobMatch(it->path().filename().c_str(), pattern.c_str())) { continue; }
            FileProperties data;
            if (FilePlatform::ReadProperties(*it, data)) { entries_.push_back(std::move(data)); }
        }
        if (entries_.empty()) { return ErrorCode::FromWin32Error(opensf::win32::FileNotFound); }
        return ErrorCodeValue::Success;
    }

    std::error_code FilePlatform::RenamePath(fs::path const & source, fs::path const & destination, bool overwrite, fs::file_type type)
    {
        std::error_code error;
        auto status = fs::symlink_status(source, error);
        if (error) { return error; }
        if (status.type() != type) { return std::make_error_code(std::errc::no_such_file_or_directory); }
        if (source == destination) { return {}; }
        if (!overwrite)
        {
            // An existence check followed by rename would race with another publisher.
            if (renameat2(AT_FDCWD, source.c_str(), AT_FDCWD, destination.c_str(), RENAME_NOREPLACE) != 0)
            {
                return opensf::os::errno_code();
            }
            return {};
        }

        fs::rename(source, destination, error);
        if (type == fs::file_type::directory &&
            (error == std::errc::directory_not_empty || error == std::errc::file_exists))
        {
            // Publish the new tree before removing the old one, even for nonempty destinations.
            if (renameat2(AT_FDCWD, source.c_str(), AT_FDCWD, destination.c_str(), RENAME_EXCHANGE) != 0)
            {
                return opensf::os::errno_code();
            }
            fs::remove_all(source, error);
        }
        return error;
    }

    namespace
    {
        template<class Operation>
        auto RetryInterrupted(Operation operation)
        {
            auto result = operation();
            while (result == -1 && opensf::os::errno_is(std::errc::interrupted))
            {
                result = operation();
            }
            return result;
        }
    }

    File::NativeHandle File::InvalidHandle() noexcept { return -1; }
    File::File(NativeHandle handle) : handle_(handle) {}
    bool File::IsValid() const { return handle_ >= 0; }

    File::Result<void> File::CloseNative(NativeHandle handle)
    {
        // Never retry close: another thread may already have reused this descriptor.
        if (::close(handle) != 0) { return std::unexpected(opensf::os::errno_code()); }
        return {};
    }

    File::Result<File::NativeHandle> File::duplicate_handle() const
    {
        auto duplicate = RetryInterrupted([&] { return fcntl(handle_, F_DUPFD_CLOEXEC, 3); });
        if (duplicate < 0) { return std::unexpected(opensf::os::errno_code()); }
        return duplicate;
    }

    // Opening a trace file can call this under the trace lock. Do not trace here.
    File::Result<File> File::open(std::filesystem::path const & path, FileOpenOptions options)
    {
        auto [mode, access, share, attributes] = options;
        int flags = O_CLOEXEC;
        switch (access)
        {
        case FileAccess::None:
        case FileAccess::Read: flags |= O_RDONLY; break;
        case FileAccess::Write: flags |= O_WRONLY; break;
        case FileAccess::ReadWrite: flags |= O_RDWR; break;
        default: return std::unexpected(opensf::os::windows_error_code(opensf::win32::InvalidParameter));
        }
        switch (mode)
        {
        case FileMode::Create:
        case FileMode::OpenOrCreate: flags |= O_CREAT; break;
        case FileMode::CreateNew: flags |= O_CREAT | O_EXCL; break;
        case FileMode::Open:
        case FileMode::Truncate: break;
        default: return std::unexpected(opensf::os::windows_error_code(opensf::win32::InvalidParameter));
        }
        if (attributes & FileAttributes::NoBuffering) { flags |= O_DIRECT; }

        auto fd = RetryInterrupted([&] { return ::open(path.c_str(), flags, 0644); });
        if (fd < 0) { return std::unexpected(opensf::os::errno_code()); }
        File file(fd);
        file.owned_ = true;
        struct stat info;
        if (fstat(fd, &info) != 0) { return std::unexpected(opensf::os::errno_code()); }
        if (S_ISDIR(info.st_mode)) { return std::unexpected(std::make_error_code(std::errc::permission_denied)); }

        int lock = share == FileShare::None ? LOCK_EX : LOCK_SH;
        if (RetryInterrupted([&] { return flock(fd, lock | LOCK_NB); }) != 0)
        {
            if (opensf::os::errno_is(std::errc::operation_would_block))
            {
                return std::unexpected(opensf::os::windows_error_code(opensf::win32::SharingViolation));
            }
            return std::unexpected(opensf::os::errno_code());
        }
        // O_TRUNC would destroy the old contents before the sharing check.
        if (mode == FileMode::Create || mode == FileMode::Truncate)
        {
            if ((flags & O_ACCMODE) == O_RDONLY)
            {
                // Linux allows O_RDONLY | O_TRUNC, but ftruncate requires a writable fd.
                // Resolve the locked file, not a pathname that another process may have replaced.
                std::error_code error;
                fs::resize_file("/proc/self/fd/" + std::to_string(fd), 0, error);
                if (error) { return std::unexpected(error); }
            }
            else if (RetryInterrupted([&] { return ftruncate(fd, 0); }) != 0)
            {
                return std::unexpected(opensf::os::errno_code());
            }
        }
        file.fileName_ = FilePlatform::SfPath(path);
        return file;
    }

    File::Result<DateTime> File::last_write_time() const
    {
        struct stat info;
        if (fstat(handle_, &info) != 0) { return std::unexpected(opensf::os::errno_code()); }
        return DateTime::FromUnixTime(info.st_mtime, info.st_mtim.tv_nsec);
    }

    File::Result<std::size_t> File::read(std::span<std::byte> buffer)
    {
        if (buffer.empty()) { return 0; }
        auto count = RetryInterrupted([&] { return ::read(handle_, buffer.data(), buffer.size()); });
        if (count < 0) { return std::unexpected(opensf::os::errno_code()); }
        return static_cast<std::size_t>(count);
    }

    File::Result<std::size_t> File::write(std::span<std::byte const> buffer)
    {
        if (buffer.empty()) { return 0; }
        auto count = RetryInterrupted([&] { return ::write(handle_, buffer.data(), buffer.size()); });
        if (count < 0) { return std::unexpected(opensf::os::errno_code()); }
        return static_cast<std::size_t>(count);
    }

    File::Result<std::uint64_t> File::size() const
    {
        struct stat info;
        if (fstat(handle_, &info) != 0) { return std::unexpected(opensf::os::errno_code()); }
        return info.st_size;
    }

    File::Result<void> File::resize(std::int64_t length)
    {
        if (RetryInterrupted([&] { return ftruncate(handle_, length); }) != 0)
        {
            return std::unexpected(opensf::os::errno_code());
        }
        return {};
    }

    File::Result<std::uint64_t> File::seek(std::int64_t offset, SeekOrigin::Enum origin)
    {
        int whence;
        switch (origin)
        {
        case SeekOrigin::Begin: whence = SEEK_SET; break;
        case SeekOrigin::Current: whence = SEEK_CUR; break;
        case SeekOrigin::End: whence = SEEK_END; break;
        default: return std::unexpected(opensf::os::windows_error_code(opensf::win32::InvalidParameter));
        }
        auto position = lseek(handle_, offset, whence);
        if (position < 0)
        {
            return std::unexpected(opensf::os::windows_error_code(
                offset < 0 && opensf::os::errno_is(std::errc::invalid_argument)
                    ? opensf::win32::NegativeSeek : opensf::win32::AccessDenied));
        }
        return position;
    }

    File::Result<void> File::flush()
    {
        if (RetryInterrupted([&] { return fsync(handle_); }) != 0)
        {
            return std::unexpected(opensf::os::errno_code());
        }
        return {};
    }

    ErrorCode File::GetAttributes(std::wstring const & path, FileAttributes::Enum & attributes)
    {
        attributes = static_cast<FileAttributes::Enum>(opensf::win32::InvalidFileAttributes);
        auto native = NativePath(path);
        auto status = FilePlatform::FileStatus(native);
        if (!status) { return ToError(status.error()); }

        std::error_code error;
        bool symlink = fs::is_symlink(native, error);
        if (error) { return ToError(error); }
        attributes = ToFileAttributes(fs::is_directory(*status), symlink, status->permissions());
        return ErrorCodeValue::Success;
    }

    ErrorCode File::SetAttributes(std::wstring const & path, FileAttributes::Enum attributes)
    {
        auto native = NativePath(path);
        auto status = FilePlatform::FileStatus(native);
        if (!status) { return ToError(status.error()); }

        auto permissions = status->permissions();
        if (attributes & FileAttributes::ReadOnly)
        {
            permissions &= ~(fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write);
        }
        else if ((permissions & fs::perms::owner_read) != fs::perms::none)
        {
            permissions |= fs::perms::owner_write;
        }
        if (permissions == status->permissions()) { return ErrorCodeValue::Success; }

        std::error_code error;
        fs::permissions(native, permissions, error);
        return ToError(error);
    }

    ErrorCode File::AllowAccessToAll(std::wstring const & path)
    {
        std::error_code error;
        fs::permissions(NativePath(path), fs::perms::all, error);
        return ToError(error);
    }

    bool File::Delete(std::wstring const & path, NOTHROW, bool)
    {
        // Unlike filesystem::remove, unlink cannot delete an empty directory.
        if (unlink(NativePath(path).c_str()) == 0) { return true; }
        opensf::os::set_last_error(FilePlatform::ToWin32Error(opensf::os::errno_code()));
        return false;
    }

    ErrorCode File::Replace(std::wstring const & replacedFileName, std::wstring const & replacementFileName, std::wstring const & backupFileName, bool)
    {
        std::wstring backupFileToUse = backupFileName.empty()? GetTempFileName() : backupFileName;
        auto err = Move(replacedFileName, backupFileToUse, false);
        if (!err.IsSuccess())
        {
            Trace.WriteError(
                TraceSource,
                "{0}: failed to move orignal file {1} to {2}",
                __func__,
                replacedFileName,
                backupFileToUse,
                err);

            return err;
        }

        err = Move(replacementFileName, replacedFileName, false);
        if (!err.IsSuccess())
        {
            Trace.WriteError(
                TraceSource,
                "{0}: failed to rename replacement file {1} to replaced file {2}",
                __func__,
                replacementFileName,
                replacedFileName,
                err);

            return err;
        }

        if (backupFileName.empty())
        {
            err = Delete2(backupFileToUse);
            if (!err.IsSuccess())
            {
                Trace.WriteWarning(
                    TraceSource,
                    "{0}: failed to delete temporary backup file {1}",
                    __func__,
                    backupFileToUse,
                    err);
            }
        }

        return ErrorCode::Success();
    }

    ErrorCode File::Move( const std::wstring& SourceFile, const std::wstring& DestFile, bool throwIfFail)
    {
        auto error = FilePlatform::RenamePath(NativePath(SourceFile), NativePath(DestFile),
            true, fs::file_type::regular);
        if (throwIfFail && error)
        {
            THROW_FMT(opensf::os::windows_error_code(FilePlatform::ToWin32Error(error)),
                "Move failed from '{0}' to '{1}'", SourceFile, DestFile);
        }
        return ToError(error);
    }

    temporary_file::temporary_file(std::wstring const & fileName)
    {
        file_ = File::require(File::open(fileName, {FileMode::CreateNew, FileAccess::ReadWrite,
            FileShare::ReadWriteDelete, FileAttributes::Temporary}));
    }

    temporary_file::~temporary_file()
    {
        auto name = NativePath(file_.FileName);
        auto fd = file_.GetHandle();
        struct stat opened, current;
        if (fstat(fd, &opened) == 0 && lstat(name.c_str(), &current) == 0 &&
            opened.st_dev == current.st_dev && opened.st_ino == current.st_ino)
        {
            unlink(name.c_str());
        }
    }

    ErrorCode File::Copy(std::wstring const & src, std::wstring const & dest, bool overwrite)
    {
        using Stream = std::unique_ptr<std::FILE, decltype(&std::fclose)>;
        Stream input(std::fopen(NativePath(src).c_str(), "rbe"), &std::fclose);
        if (!input) { return ToError(opensf::os::errno_code()); }
        struct stat source;
        if (fstat(fileno(input.get()), &source) != 0) { return ToError(opensf::os::errno_code()); }
        if (!S_ISREG(source.st_mode)) { return ErrorCodeValue::AccessDenied; }

        // copy_file cannot lock the destination before truncation or set its mode before IN_CLOSE_WRITE.
        int flags = O_WRONLY | O_CREAT | O_CLOEXEC | (overwrite ? 0 : O_EXCL);
        int fd = ::open(NativePath(dest).c_str(), flags, 0);
        if (fd < 0) { return ToError(opensf::os::errno_code()); }
        Stream output(fdopen(fd, "wb"), &std::fclose);
        if (!output)
        {
            auto error = opensf::os::errno_code();
            ::close(fd);
            return ToError(error);
        }
        if (flock(fd, LOCK_EX | LOCK_NB) != 0)
        {
            auto error = opensf::os::errno_code();
            if (error == std::errc::operation_would_block) { return ErrorCode::FromWin32Error(opensf::win32::SharingViolation); }
            return ToError(error);
        }
        struct stat target;
        if (fstat(fd, &target) != 0) { return ToError(opensf::os::errno_code()); }
        if (source.st_dev == target.st_dev && source.st_ino == target.st_ino)
        {
            return ErrorCode::FromWin32Error(opensf::win32::AlreadyExists);
        }
        if (ftruncate(fd, 0) != 0) { return ToError(opensf::os::errno_code()); }

        std::array<std::byte, 16 * 1024> buffer;
        for (;;)
        {
            auto count = std::fread(buffer.data(), 1, buffer.size(), input.get());
            if (std::ferror(input.get())) { return ToError(opensf::os::errno_code()); }
            if (!count) { break; }
            if (std::fwrite(buffer.data(), 1, count, output.get()) != count)
            {
                return ToError(opensf::os::errno_code());
            }
        }
        if (std::fflush(output.get()) != 0) { return ToError(opensf::os::errno_code()); }
        auto mode = source.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
        if ((mode & S_IRUSR) && !(mode & S_IWUSR)) { mode &= ~(S_IWGRP | S_IWOTH); }
        if (fchmod(fd, mode) != 0) { return ToError(opensf::os::errno_code()); }
        if (std::fclose(output.release()) != 0) { return ToError(opensf::os::errno_code()); }
        return ErrorCodeValue::Success;
    }

    ErrorCode File::MoveTransacted(const std::wstring& source, const std::wstring& destination, bool overwrite)
    {
        auto target = NativePath(destination);
        bool readOnly = false;
        if (overwrite)
        {
            std::error_code error;
            auto status = fs::symlink_status(target, error);
            if (error && error != std::errc::no_such_file_or_directory) { return ToError(error); }
            readOnly = fs::is_regular_file(status) && (ToFileAttributes(false, false, status.permissions()) & FileAttributes::ReadOnly);
        }

        auto error = FilePlatform::RenamePath(NativePath(source), target, overwrite, fs::file_type::regular);
        if (error) { return ToError(error); }
        if (readOnly) { return File::SetAttributes(destination, FileAttributes::ReadOnly); }
        return ErrorCodeValue::Success;
    }

    std::string File::GetFileAccessDiagnostics(std::string const & path)
    {
        std::string str;
        StringWriterA sw(str);
        auto fsuid = setfsuid(-1);
        sw.Write("fsuid={0}", fsuid);

        passwd pwd = {};
        if (SecurityUtility::GetPwByUid(fsuid, pwd) == 0)
        {
            sw.Write("/{0}", pwd.pw_name);
        }

        sw.Write(",");

        auto fsgid = setfsgid(-1);
        sw.Write("fsgid={0}", fsgid);

        group grp = {};
        if (SecurityUtility::GetGrByGid(fsgid, grp) == 0)
        {
            sw.Write("/{0}", grp.gr_name);
        }

        gid_t* groups = nullptr;
        auto groupCount = getgroups(0, groups);
        if (groupCount > 0)
        {
            auto sgrBuf = (gid_t*)malloc(groupCount*sizeof(gid_t));
            if (sgrBuf)
            {
                if (getgroups(groupCount, sgrBuf) > 0)
                {
                    sw.Write(",groups:{{{0}", sgrBuf[0]);
                    if (SecurityUtility::GetGrByGid(sgrBuf[0], grp) == 0)
                    {
                        sw.Write("/{0}", grp.gr_name);
                    }

                    for (int i = 1; i < groupCount; ++i)
                    {
                        sw.Write(",{0}", sgrBuf[i]);
                        if (SecurityUtility::GetGrByGid(sgrBuf[i], grp) == 0)
                        {
                            sw.Write("/{0}", grp.gr_name);
                        }
                    }

                    sw.Write("}");
                }
            }

        }

        std::vector<std::string> facl;
        if (ProcessUtility::GetStatusOutput(formatString("getfacl {0}", path), facl).IsSuccess() && !facl.empty())
        {
            sw.Write(",facl={{{0}", facl[0]);
            for (int i = 1; i < facl.size(); ++i)
            {
                if (!facl[i].empty())
                {
                    sw.Write(", {0}", facl[i]);
                }
            }
            sw.Write("}");
        }

        return str;
    }
}
