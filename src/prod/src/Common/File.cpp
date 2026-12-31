// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTimeInterop.h"
import opensf.win32.scalars;
import opensf.win32.errors;
#include "Common/File.h"
#include "Common/ThreadRandom.h"
#include <cassert>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <grp.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pwd.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include "Common/DateTime.h"
#include "Common/Directory.h"
#include "Common/ErrorCodeValue.h"
#include "Common/FileReaderLock.h"
#include "Common/FileWriterLock.h"
#include "Common/Global.h"
#include "Common/macro.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/ProcessUtility.h"
#include "Common/SecurityUtility.h"
#include "Common/StringLiteral.h"
#include "Common/Throw.h"
#include "Common/TimeSpan.h"

import std;
import opensf.fabrictypes.internal;
import opensf.os.error;
import opensf.common.strings;
import opensf.common.tracing;

#if defined(PLATFORM_UNIX)
#include "Common/File.Linux.h"
#include <libgen.h>
#include <sys/stat.h>
#include <linux/limits.h>
#include <dirent.h>
#include <sys/file.h>
#include <sys/wait.h>

#include <libssh2.h>
#include <libssh2_sftp.h>
#include <arpa/inet.h>
#include <sys/fsuid.h>

Common::Global<std::map<int, unsigned int>> ErrnoToWindowsError(new std::map<int, unsigned int> {
        {0, opensf::win32::Success},
        {ENOENT, opensf::win32::PathNotFound},
        {ENAMETOOLONG, opensf::win32::FilenameExcedRange},
        {ENOTDIR, opensf::win32::PathNotFound},
        {EACCES, opensf::win32::AccessDenied},
        {EPERM, opensf::win32::AccessDenied},
        {EROFS, opensf::win32::AccessDenied},
        {EISDIR, opensf::win32::AccessDenied},
        {EEXIST, opensf::win32::AlreadyExists},
        {ENOTEMPTY, opensf::win32::DirNotEmpty},
        {EBADF, opensf::win32::InvalidHandle},
        {ENOMEM, opensf::win32::NotEnoughMemory},
        {EBUSY, opensf::win32::Busy},
        {ENOSPC, opensf::win32::DiskFull},
        {EDQUOT, opensf::win32::DiskFull},
        {ELOOP, opensf::win32::BadPathname},
        {EIO, opensf::win32::WriteFault},
        {ERANGE, opensf::win32::BadPathname}
});

bool GlobMatch(const char *str, const char *pat)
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
            for(int i = 0; i <= strlen(str); i++)
            {
                if (GlobMatch(str + i, pat + 1)) return true;
            }
            return false;

        default:
            return (*str == *pat && GlobMatch(str + 1, pat + 1));
    }
    return false;
}

DWORD FileGetLastErrorFromErrno(void)
{
    auto error = opensf::os::errno_code().value();
    auto it = ErrnoToWindowsError->find(error);
    return it == ErrnoToWindowsError->end() ? opensf::win32::GenFailure : it->second;
}

DWORD DirGetLastErrorFromErrno()
{
    return FileGetLastErrorFromErrno();
}

static std::string FileNormalizePath(LPCWSTR pathW)
{
    std::string pathA;
    if (!pathW)
    {
        opensf::os::set_last_error(opensf::win32::InvalidName);
        return pathA;
    }

    pathA = Common::StringUtility::Utf16ToUtf8(pathW);
    std::replace(pathA.begin(), pathA.end(), '\\', '/');
    while (pathA.back() == '/')
    {
        pathA.pop_back();
    }
    return pathA;
}

static int mkdir_r(std::string const & path)
{
    char tmp[PATH_MAX];

    snprintf(tmp, sizeof(tmp), "%s", path.c_str());

    char* dir = dirname((char*)tmp);
    std::size_t len = strlen(tmp);

    if(tmp[len - 1] != '/')
    {
        tmp[len] = '/';
        tmp[len + 1] = 0;
    }

    for(char* p = tmp + 1; *p; p++)
    {
        if (*p == '/')
        {
            *p = 0;
            DIR* dir = opendir(tmp);
            if (dir)
            {
                closedir(dir);
            }
            else if (opensf::os::errno_code() == std::errc::no_such_file_or_directory)
            {
                mkdir(tmp, S_IRWXU);
            }
            else
            {
                return -1;
            }
            *p = '/';
        }
    }
    return 0;
}

DWORD GetFileAttributesW(LPCWSTR lpFileName)
{
    DWORD attr = 0;
    if (lpFileName == NULL)
    {
        opensf::os::set_last_error(opensf::win32::PathNotFound);
        return opensf::win32::InvalidFileAttributes;
    }
    struct stat stat_data, lstat_data;
    std::string pathA = FileNormalizePath(lpFileName);

    if (stat(pathA.c_str(), &stat_data) != 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return opensf::win32::InvalidFileAttributes;
    }

    if (lstat(pathA.c_str(), &lstat_data) == 0)
    {
        attr |= Common::FileAttributes::ReparsePoint;
    }

    if ((stat_data.st_mode & S_IFMT) == S_IFDIR)
    {
        attr |= Common::FileAttributes::Directory;
    }
    else if ((stat_data.st_mode & S_IFMT) != S_IFREG)
    {
        opensf::os::set_last_error(opensf::win32::AccessDenied);
        return opensf::win32::InvalidFileAttributes;
    }

    if (attr == 0)
    {
        attr = Common::FileAttributes::Normal;
    }

    if ((stat_data.st_mode & S_IRUSR) && !(stat_data.st_mode & S_IWUSR))
    {
        attr |= Common::FileAttributes::ReadOnly;
    }

    return attr;
}

BOOL SetFileAttributesW(LPCWSTR lpFileName, DWORD dwFileAttributes)
{
    if (lpFileName == NULL)
    {
        opensf::os::set_last_error(opensf::win32::PathNotFound);
        return false;
    }
    struct stat stat_data;
    std::string pathA = FileNormalizePath(lpFileName);

    if (stat(pathA.c_str(), &stat_data) != 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }

    int mode = stat_data.st_mode;
    if (!(mode & S_IFREG) && !(mode & S_IFDIR))
    {
        opensf::os::set_last_error(opensf::win32::AccessDenied);
        return false;
    }

    if (dwFileAttributes & Common::FileAttributes::ReadOnly)
    {
        mode &= ~(S_IWUSR | S_IWGRP | S_IWOTH);
    }
    else if (mode & S_IRUSR)
    {
        mode |= S_IWUSR;
    }

    if (mode != stat_data.st_mode)
    {
        if (chmod(pathA.c_str(), mode) != 0)
        {
            opensf::os::set_last_error(FileGetLastErrorFromErrno());
            return false;
        }
    }
    return true;
}

BOOL CopyFileW(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName, BOOL bFailIfExists)
{
    std::string srcA = FileNormalizePath(lpExistingFileName);
    std::string destA = FileNormalizePath(lpNewFileName);

    int oflags = O_CREAT | O_WRONLY | O_TRUNC | O_CLOEXEC;
    int srcfd = open(srcA.c_str(), O_RDONLY | O_CLOEXEC);
    if (srcfd == -1)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }
    struct stat src_stat;
    if (fstat(srcfd, &src_stat) == -1)
    {
        DWORD error = FileGetLastErrorFromErrno();
        close(srcfd);
        opensf::os::set_last_error(error);
        return false;
    }

    int destfd = open(destA.c_str(), oflags, 0);
    if (destfd == -1)
    {
        DWORD error = FileGetLastErrorFromErrno();
        close(srcfd);
        opensf::os::set_last_error(error);
        return false;
    }

    if (flock(destfd, LOCK_EX | LOCK_NB) != 0 || fcntl(destfd, F_SETFD, 1) != 0)
    {
        DWORD error = FileGetLastErrorFromErrno();
        close(srcfd);
        close(destfd);
        opensf::os::set_last_error(error);
        return false;
    }

    // read and write
    char sbuf[4096], dbuf[4096];
    int bytesRead;
    while((bytesRead = read(srcfd, sbuf, sizeof(sbuf))) > 0) {
        int offset = 0, left = bytesRead;
        do
        {
            int written = write(destfd, sbuf + offset, left);
            if (written == -1) {
                DWORD error = FileGetLastErrorFromErrno();
                close(srcfd);
                close(destfd);
                opensf::os::set_last_error(error);
                return false;
            }
            else
            {
                left -= written;
                offset += written;
            }
        } while(left != 0);
    }
    close(srcfd);

    // IN_CLOSE_WRITE consumers must see the final permissions when they open the copy.
    int permissions = (S_IRWXU | S_IRWXG | S_IRWXO);
    if ((src_stat.st_mode & S_IRUSR) && !(src_stat.st_mode & S_IWUSR))
    {
        permissions &= ~(S_IWUSR | S_IWGRP | S_IWOTH);
    }
    if (fchmod(destfd, src_stat.st_mode & permissions) != 0)
    {
        DWORD error = FileGetLastErrorFromErrno();
        close(destfd);
        opensf::os::set_last_error(error);
        return false;
    }
    close(destfd);

    return true;
}

BOOL MoveFileExW(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName, DWORD dwFlags)
{
    std::string srcA = FileNormalizePath(lpExistingFileName);
    std::string destA = FileNormalizePath(lpNewFileName);

    struct stat lstat_data;
    if (lstat(srcA.c_str(), &lstat_data) == 0 && S_ISLNK(lstat_data.st_mode))
    {
        opensf::os::set_last_error(opensf::win32::PathNotFound);
        return false;
    }

    if (!(dwFlags & Common::MoveFileMode::ReplaceExisting))
    {
        if (srcA.compare(destA) != 0 && access(destA.c_str(), F_OK) == 0)
        {
            opensf::os::set_last_error(opensf::win32::AlreadyExists);
            return false;
        }
    }
    int result = rename(srcA.c_str(), destA.c_str());
    if ((result != 0) && (dwFlags & Common::MoveFileMode::ReplaceExisting))
    {
        auto error = opensf::os::errno_code();
        if ((error == std::errc::not_a_directory || error == std::errc::file_exists) && unlink(destA.c_str()) == 0)
        {
            result = rename(srcA.c_str(), destA.c_str());
        }
    }

    if (result != 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }
    return true;
}

BOOL DeleteFileW(LPCWSTR lpFileName)
{
    std::string fileA = FileNormalizePath(lpFileName);
    int result = unlink(fileA.c_str());
    if (result != 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
    }
    return (result == 0);
}

BOOL GetFileAttributesExW(LPCWSTR lpFileName, GET_FILEEX_INFO_LEVELS fInfoLevelId, LPVOID lpFileInformation)
{
    if (lpFileName == NULL)
    {
        opensf::os::set_last_error(opensf::win32::PathNotFound);
        return false;
    }
    LPWIN32_FILE_ATTRIBUTE_DATA attr_data = (LPWIN32_FILE_ATTRIBUTE_DATA)lpFileInformation;;
    struct stat stat_data;
    std::string pathA = FileNormalizePath(lpFileName);
    attr_data->dwFileAttributes = GetFileAttributesW(lpFileName);
    if (attr_data->dwFileAttributes == (DWORD)-1)
    {
        return false;
    }
    if (stat(pathA.c_str(), &stat_data) != 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }
    attr_data->ftCreationTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_ctime, stat_data.st_ctim.tv_nsec));
    attr_data->ftLastAccessTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_atime, stat_data.st_atim.tv_nsec));
    attr_data->ftLastWriteTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_mtime, stat_data.st_mtim.tv_nsec));
    attr_data->nFileSizeLow = (DWORD) stat_data.st_size;
    attr_data->nFileSizeHigh = (DWORD)(stat_data.st_size >> 32);
    return true;
}

HANDLE CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                          LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition,
                          DWORD dwFlagsAndAttributes, HANDLE hTemplateFile)
{
    if (lpFileName == NULL)
    {
        opensf::os::set_last_error(opensf::win32::PathNotFound);
        return opensf::win32::InvalidHandleValue;
    }
    std::string pathA = FileNormalizePath(lpFileName);

    std::map<DWORD, int> FlagMap = {
            {0, 0},
            {Common::FileAccess::Read, O_RDONLY},
            {Common::FileAccess::Write, O_WRONLY},
            {Common::FileAccess::ReadWrite, O_RDWR}
    };
    std::map<DWORD, int> FlagMapEx = {
            {Common::FileMode::Create, O_CREAT | O_TRUNC},
            {Common::FileMode::CreateNew, O_CREAT | O_EXCL},
            {Common::FileMode::Open, 0},
            {Common::FileMode::OpenOrCreate, O_CREAT},
            {Common::FileMode::Truncate, O_TRUNC}
    };
    if (FlagMap.find(dwDesiredAccess) == FlagMap.end() || FlagMapEx.find(dwCreationDisposition) == FlagMapEx.end())
    {
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return opensf::win32::InvalidHandleValue;
    }
    int oflags = FlagMap[dwDesiredAccess] | FlagMapEx[dwCreationDisposition] | O_CLOEXEC;

    if (dwFlagsAndAttributes & Common::FileAttributes::NoBuffering )
    {
        oflags |= O_DIRECT;
    }

    struct stat stat_data;
    if (stat(pathA.c_str(), &stat_data) == 0 && (stat_data.st_mode & S_IFDIR))
    {
        opensf::os::set_last_error(opensf::win32::AccessDenied);
        return opensf::win32::InvalidHandleValue;
    }

    int cflags = (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
    int fd = open(pathA.c_str(), oflags, cflags);

    if (fd < 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return opensf::win32::InvalidHandleValue;
    }

    int lock_mode = (dwShareMode == 0) ? LOCK_EX : LOCK_SH;
    if (flock(fd, lock_mode | LOCK_NB) != 0)
    {
        DWORD error = opensf::os::errno_code() == std::errc::operation_would_block
            ? opensf::win32::SharingViolation : FileGetLastErrorFromErrno();
        close(fd);
        opensf::os::set_last_error(error);
        return opensf::win32::InvalidHandleValue;
    }
    if (fcntl(fd, F_SETFD, 1) != 0)
    {
        DWORD error = FileGetLastErrorFromErrno();
        close(fd);
        opensf::os::set_last_error(error);
        return opensf::win32::InvalidHandleValue;
    }
    return (HANDLE)fd;
}

BOOL ReadFile(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPDWORD lpNumberOfBytesRead, LPOVERLAPPED lpOverlapped)
{
    if (NULL != lpNumberOfBytesRead)
    {
        *lpNumberOfBytesRead = 0;
    }
    else
    {
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return false;
    }

    if (opensf::win32::InvalidHandleValue == hFile)
    {
        opensf::os::set_last_error(opensf::win32::InvalidHandle);
        return false;
    }
    else if (NULL == lpBuffer)
    {
        opensf::os::set_last_error(opensf::win32::NoAccess);
        return false;
    }

    bool readSucceeded = false;
    while(true)
    {
        auto const res = read((int)hFile, lpBuffer, nNumberOfBytesToRead);
        if (res >= 0)
        {
            *lpNumberOfBytesRead = static_cast<DWORD>(res);
            readSucceeded = true;
            break;
        }
        else if (opensf::os::errno_code() != std::errc::interrupted)
        {
            opensf::os::set_last_error(FileGetLastErrorFromErrno());
            break;
        }
    }
    return readSucceeded;
}

BOOL WriteFile(HANDLE hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite, LPDWORD lpNumberOfBytesWritten, LPOVERLAPPED lpOverlapped)
{
    if (NULL != lpNumberOfBytesWritten) {
        *lpNumberOfBytesWritten = 0;
    }
    else {
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return false;
    }
    if (hFile == opensf::win32::InvalidHandleValue || hFile == 0) {
        opensf::os::set_last_error(opensf::win32::InvalidHandle);
        return false;
    }

    bool writeSucceeded = false;
    while (true) {
        auto const res = write((int)hFile, lpBuffer, nNumberOfBytesToWrite);
        if (res >= 0) {
            *lpNumberOfBytesWritten = static_cast<DWORD>(res);
            writeSucceeded = true;
            break;
        }
        else if (opensf::os::errno_code() != std::errc::interrupted) {
            opensf::os::set_last_error(FileGetLastErrorFromErrno());
            break;
        }
    }
    return writeSucceeded;
}

BOOL SetFilePointerEx(HANDLE hFile, LARGE_INTEGER liDistanceToMove, PLARGE_INTEGER lpNewFilePointer, DWORD dwMoveMethod)
{
    int seek_whence;
    switch (dwMoveMethod)
    {
    case Common::SeekOrigin::Begin: seek_whence = SEEK_SET; break;
    case Common::SeekOrigin::Current: seek_whence = SEEK_CUR; break;
    case Common::SeekOrigin::End: seek_whence = SEEK_END; break;
    default:
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return false;
    }

    auto const fd = static_cast<int>(reinterpret_cast<std::intptr_t>(hFile));
    off_t const seek_offset = liDistanceToMove.QuadPart;
    off_t const old_offset = lseek(fd, 0, SEEK_CUR);
    if (old_offset == -1)
    {
        opensf::os::set_last_error(opensf::win32::AccessDenied);
        return false;
    }
    if ((seek_whence == SEEK_SET && seek_offset < 0) || (seek_whence == SEEK_CUR && seek_offset < -old_offset))
    {
        opensf::os::set_last_error(opensf::win32::NegativeSeek);
        return false;
    }
    else if (seek_whence == SEEK_END && seek_offset < 0)
    {
        struct stat fileData;
        if (fstat(fd, &fileData) == -1)
        {
            opensf::os::set_last_error(opensf::win32::AccessDenied);
            return false;
        }
        if (seek_offset < -fileData.st_size)
        {
            opensf::os::set_last_error(opensf::win32::NegativeSeek);
            return false;
        }
    }
    auto const seek_res = lseek(fd, seek_offset, seek_whence);
    if (seek_res < 0)
    {
        opensf::os::set_last_error(opensf::win32::AccessDenied);
        return false;
    }
    if (lpNewFilePointer) lpNewFilePointer->QuadPart = seek_res;
    return true;
}

BOOL GetFileSizeEx(HANDLE hFile,PLARGE_INTEGER lpFileSize)
{
    if (opensf::win32::InvalidHandleValue == hFile)
    {
        opensf::os::set_last_error(opensf::win32::InvalidHandle);
        return false;
    }
    if (NULL == lpFileSize)
    {
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return false;
    }
    struct stat stat_data;
    if (fstat((int)hFile, &stat_data) != 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }
    lpFileSize->QuadPart = stat_data.st_size;
    opensf::os::set_last_error(0);
    return true;
}

BOOL SetEndOfFile(HANDLE hFile)
{
    if (opensf::win32::InvalidHandleValue == hFile)
    {
        opensf::os::set_last_error(opensf::win32::InvalidHandle);
        return false;
    }
    off_t curr = lseek((int)hFile, 0, SEEK_CUR);
    if (curr < 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }
    if (ftruncate((int)hFile, curr) != 0)
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }
    return true;
}

BOOL GetFileTime(HANDLE hFile, LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime)
{
    if (opensf::win32::InvalidHandleValue == hFile)
    {
        opensf::os::set_last_error(opensf::win32::InvalidHandle);
        return false;
    }
    struct stat stat_data;
    if ( fstat((int)hFile, &stat_data) != 0 )
    {
        opensf::os::set_last_error(FileGetLastErrorFromErrno());
        return false;
    }

    if (lpCreationTime)
    {
        *lpCreationTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_ctime, stat_data.st_ctim.tv_nsec));
    }
    if (lpLastWriteTime)
    {
        *lpLastWriteTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_mtime, stat_data.st_mtim.tv_nsec));
    }
    if (lpLastAccessTime)
    {
        *lpLastAccessTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_atime, stat_data.st_atim.tv_nsec));
    }
    return true;
}

BOOL FlushFileBuffers(HANDLE hFile)
{
    if (opensf::win32::InvalidHandleValue == hFile)
    {
        opensf::os::set_last_error(opensf::win32::InvalidHandle);
        return false;
    }
    BOOL succ = false;
    while(true)
    {
        if (fsync((int)hFile) == 0)
        {
            succ = true; break;
        }
        if (opensf::os::errno_code() != std::errc::interrupted)
        {
            opensf::os::set_last_error(FileGetLastErrorFromErrno());
        }
    };
    return succ;
}

#endif

namespace Common
{
    StringLiteral const TraceSource("File");

    //
    // *** FileFind (search helper)
    //

#if !defined(PLATFORM_UNIX)
    class File::FileFind : public File::IFileEnumerator
    {
        DENY_COPY(FileFind);

    public:

        FileFind(std::wstring const & pattern)
            : pattern_(pattern), handle_(INVALID_HANDLE_VALUE)
        { }

        FileFind(std::wstring && pattern)
            : pattern_(pattern), handle_(INVALID_HANDLE_VALUE)
        { }

        ~FileFind()
        {
            if (handle_ != INVALID_HANDLE_VALUE) { FindClose(handle_); }
        }

    public: // IFileEnumerator

        ErrorCode MoveNext() override
        {
            if (handle_ == INVALID_HANDLE_VALUE)
            {
                auto ntPath = Path::ConvertToNtPath(pattern_);
                handle_ = ::FindFirstFile(ntPath.c_str(), &data_);
                if (handle_ != INVALID_HANDLE_VALUE)
                {
                    return ErrorCodeValue::Success;
                }
            }
            else
            {
                if (::FindNextFile(handle_, &data_))
                {
                    return ErrorCodeValue::Success;
                }
            }

            return ErrorCode::FromWin32Error();
        }

        WIN32_FIND_DATA const & GetCurrent() override { return data_; }
        DWORD GetCurrentAttributes() override { return data_.dwFileAttributes; }
        std::wstring GetCurrentPath() override { return std::wstring(data_.cFileName); }

    private:
        std::wstring pattern_;
        HANDLE handle_;
        WIN32_FIND_DATA data_;
    };

#else

    class File::FileFind : public File::IFileEnumerator
    {
    DENY_COPY(FileFind);

    public:

        FileFind(std::wstring const & pattern)
                : pattern_(pattern), inited_(false), index_(0)
        { }

        FileFind(std::wstring && pattern)
                : pattern_(pattern), inited_(false), index_(0)
        { }

        ~FileFind()
        {
        }

    public: // IFileEnumerator

        ErrorCode MoveNext() override
        {
            if (!inited_)
            {
                inited_ = true;
                std::string pathA = FileNormalizePath(pattern_.c_str());
                char dirA[opensf::win32::MaxPath], patA[opensf::win32::MaxPath];
                memcpy(dirA, pathA.c_str(), pathA.length() + 1);
                memcpy(patA, pathA.c_str(), pathA.length() + 1);
                char *dir = dirname(dirA);
                char *pat = basename(patA);

                DIR *dp;
                if (0 ==(dp = opendir(dir))) {
                    return ErrorCode::FromWin32Error(opensf::win32::FileNotFound);
                }

                struct dirent entry;
                struct dirent *dptr = NULL;
                while (true) {
                    if (readdir_r(dp, &entry, &dptr) || !dptr) break;

                    std::string currentName(dptr->d_name);
                    std::string currentPath = std::string(dir) + "/" + currentName;
                    if (GlobMatch(currentName.c_str(), pat))
                    {
                        std::wstring currentNameW;
                        StringUtility::Utf8ToUtf16(currentName, currentNameW);

                        WIN32_FIND_DATA findData;
                        memset(&findData, 0, sizeof(findData));
                        memcpy(findData.cFileName, currentNameW.c_str(), (currentNameW.length() + 1) * sizeof(wchar_t));
                        struct stat stat_data;
                        if (stat(currentPath.c_str(), &stat_data) == 0) {
                            findData.dwFileAttributes = S_ISDIR(stat_data.st_mode) ? Common::FileAttributes::Directory : Common::FileAttributes::Normal;
                            findData.ftCreationTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_ctime, stat_data.st_ctim.tv_nsec));
                            findData.ftLastAccessTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_atime, stat_data.st_atim.tv_nsec));
                            findData.ftLastWriteTime = Common::DateTimeInterop::ToFileTime(Common::DateTime::FromUnixTime(stat_data.st_mtime, stat_data.st_mtim.tv_nsec));
                            findData.nFileSizeLow = (DWORD) stat_data.st_size;
                            findData.nFileSizeHigh = (DWORD) (stat_data.st_size >> 32);
                            fileList_.push_back(findData);
                        }
                    }
                }
                closedir(dp);
                if (fileList_.size() > 0) {
                    memcpy(&data_, fileList_.data(), sizeof(data_));
                    return ErrorCodeValue::Success;
                }
                else
                {
                    return ErrorCode::FromWin32Error(opensf::win32::FileNotFound);
                }
            }
            else
            {
                index_++;
                if (index_ < fileList_.size())
                {
                    memcpy(&data_, &(fileList_[index_]), sizeof(data_));
                    return ErrorCodeValue::Success;
                }
                else
                {
                    return ErrorCode::FromWin32Error(opensf::win32::NoMoreFiles);
                }
            }
        }

        WIN32_FIND_DATA const & GetCurrent() override { return data_; }
        DWORD GetCurrentAttributes() override { return data_.dwFileAttributes; }
        std::wstring GetCurrentPath() override { return std::wstring(data_.cFileName); }

    private:
        std::wstring pattern_;
        WIN32_FIND_DATA data_;

        bool inited_;
        int index_;
        std::vector<WIN32_FIND_DATA> fileList_;
    };

#endif

    //
    // ** File
    //

    File::File()
        : fileName_()
        , handle_(opensf::win32::InvalidHandleValue)
        , isHandleOwned_(false)
    {
    }

    File::File(File && other)
        : fileName_(std::move(other.fileName_))
        , handle_(std::move(other.handle_))
        , isHandleOwned_(std::move(other.isHandleOwned_))
    {
        other.handle_ = opensf::win32::InvalidHandleValue;
        other.isHandleOwned_ = false;
    }

    File::File(NativeHandle handle)
        : fileName_()
        , handle_(Common::CheckHandle(opensf::win32::InvalidHandleValue, handle, "handle"))
        // handle resource is owned by caller
        , isHandleOwned_(false)
    {
    }

    File & File::operator=(File && other)
    {
        if (this != &other)
        {
            fileName_ = std::move(other.fileName_);
            handle_ = Common::CheckHandle(opensf::win32::InvalidHandleValue, other.handle_, "other.handle_");
            isHandleOwned_ = other.isHandleOwned_;

            other.handle_ = opensf::win32::InvalidHandleValue;
            other.isHandleOwned_ = false;
        }

        return *this;
    }


    ErrorCode File::Open(std::wstring const & fname, FABRIC_FILE_MODE fileMode, FABRIC_FILE_ACCESS fileAccess, FABRIC_FILE_SHARE fileShare, ::HANDLE * fileHandle)
    {
        return Open(fname, fileMode, fileAccess, fileShare, FABRIC_FILE_ATTRIBUTES_NORMAL, fileHandle);
    }

    ErrorCode File::Open(std::wstring const & fname, FABRIC_FILE_MODE fileMode, FABRIC_FILE_ACCESS fileAccess, FABRIC_FILE_SHARE fileShare, FABRIC_FILE_ATTRIBUTES fileAttributes, ::HANDLE * fileHandle)
    {
        auto error = TryOpen(fname, FileMode::Enum(fileMode), FileAccess::Enum(fileAccess), FileShare::Enum(fileShare), FileAttributes::Enum(fileAttributes));
        if (!error.IsSuccess())
        {
            return error;
        }

#if !defined(PLATFORM_UNIX)
        ::DuplicateHandle(::GetCurrentProcess(), handle_, ::GetCurrentProcess(), fileHandle, 0, false, DUPLICATE_SAME_ACCESS);
#else
        *fileHandle = handle_;
#endif
        if (*fileHandle == opensf::win32::InvalidHandleValue)
        {
            return ErrorCode::FromWin32Error();
        }
        else
        {
            return error;
        }
    }

    //
    // !!! Don't do tracing in TryOpen, because the file may be a trace file, and it may lead to deadlock.
    // !!! [Windows 8 Bugs:207669] Microsoft.Fabric.Test hangs if text file tracing is enabled
    //
    ErrorCode File::TryOpen(std::wstring const & fname, FileMode::Enum mode, FileAccess::Enum access, FileShare::Enum share, FileAttributes::Enum attributes )
    {
        Close();
        fileName_ = fname;
        auto ntPath = Path::ConvertToNtPath(fname);
        handle_ = ::CreateFileW(ntPath.c_str(), access, share, nullptr, mode, attributes, nullptr);
        isHandleOwned_ = true;

        DWORD win32Error = opensf::win32::Success;
        if (handle_ == opensf::win32::InvalidHandleValue)
        {
            win32Error = opensf::os::last_error();
        }

        return ErrorCode::FromWin32Error(win32Error);
    }

    bool File::IsValid() const
    {
        return opensf::win32::InvalidHandleValue != handle_;
    }

    void File::Close()
    {
        if (opensf::win32::InvalidHandleValue != handle_)
        {
#if !defined(PLATFORM_UNIX)
            CHK_WBOOL( ::CloseHandle( handle_ ));
#else
            int res = close((int)handle_);
#endif

            handle_ = opensf::win32::InvalidHandleValue;
        }
    }

    ErrorCode File::Close2()
    {
        if (opensf::win32::InvalidHandleValue != handle_)
        {
#if !defined(PLATFORM_UNIX)
            if (!::CloseHandle(handle_))
            {
                return ErrorCode::FromWin32Error();
            }
#else
            close((int)handle_);
#endif

            handle_ = opensf::win32::InvalidHandleValue;
        }

        return ErrorCodeValue::Success;
    }

    void File::GetWriteTime(FILETIME & fileWriteTime)
    {
        Common::CheckHandle(opensf::win32::InvalidHandleValue, handle_, "handle_");

        CHK_WBOOL( ::GetFileTime( handle_, NULL, NULL, &fileWriteTime ));

        return;
    }

    ErrorCode File::GetLastWriteTime(std::wstring const & path, /* [out] */ DateTime & lastWriteTime)
    {
        WIN32_FILE_ATTRIBUTE_DATA fileAttributes;
        auto ntPath = Path::ConvertToNtPath(path);
        if (!::GetFileAttributesExW(ntPath.c_str(), GET_FILEEX_INFO_LEVELS::GetFileExInfoStandard, &fileAttributes))
        {
            auto error = opensf::os::last_error();
            Trace.WriteError(
                TraceSource,
                L"File.GetLastWriteTime",
                "GetFileAttributesEx failed with the following error {0}",
                error);
            return ErrorCode::FromWin32Error(error);
        }
        lastWriteTime = Common::DateTimeInterop::FromFileTime(fileAttributes.ftLastWriteTime);
        Trace.WriteInfo(
            TraceSource,
            L"File.GetLastWriteTime",
            "GetFileAttributesEx got file time {0} and set last writetime to {1}",
            fileAttributes.ftLastWriteTime.dwLowDateTime,
            lastWriteTime);
        return ErrorCodeValue::Success;
    }

    int File::ReadByte()
    {
        unsigned char value;
        DWORD bytesRead;
        CHK_WBOOL(::ReadFile(handle_, &value, 1, &bytesRead, nullptr));
        return bytesRead == 1 ? value : -1;
    }

    int File::TryRead(/* [out][byte_count(count)][bytes_written(return)] */ void* buffer, int count)
    {
        ::DWORD bytesRead = 0;
        if (!::ReadFile(handle_, buffer, count, &bytesRead, nullptr))
        {
            return 0;
        }

        return bytesRead;
    };

    ErrorCode File::TryRead2(/* [out][byte_count(count)][bytes_written(bytesRead)] */ void* buffer, int count, DWORD &bytesRead)
    {
        if (count == 0)
        {
            bytesRead = 0;
            return ErrorCodeValue::Success;
        }

        BOOL result = ::ReadFile(handle_, buffer, count, &bytesRead, nullptr);
        if (result)
        {
            return ErrorCodeValue::Success;
        }
        else
        {
            return ErrorCode::FromWin32Error();
        }
    };

    int File::TryWrite(/* [in][byte_count(count)] */ const void* buffer, int count)
    {
        ::DWORD bytesWritten = 0;
        ::WriteFile(handle_, buffer, (DWORD)count, &bytesWritten, nullptr);

        return bytesWritten;
    }

    ErrorCode File::TryWrite2(/* [in][byte_count(count)] */ const void* buffer, int count, DWORD & bytesWritten)
    {
        if(!WriteFile(handle_, buffer, (DWORD)count, &bytesWritten, nullptr))
        {
            return ErrorCode::FromWin32Error();
        }

        return ErrorCodeValue::Success;
    }

    ErrorCode File::GetAttributes(const std::wstring& path, FileAttributes::Enum & attribute)
    {
        ErrorCode error;
        auto ntPath = Path::ConvertToNtPath(path);
        ::DWORD result = ::GetFileAttributesW(ntPath.c_str());
        if (result == opensf::win32::InvalidFileAttributes)
        {
            error = ErrorCode::FromWin32Error();
            Trace.WriteWarning(
                TraceSource,
                L"File.GetAttributes",
                "GetAttributes failed with the following error {0} for the path:{1}",
                error,
                path);
        }

        attribute = FileAttributes::Enum(result);
        return error;
    }

    /*
     On Linux if you want to grant 777 permission to file/directory use method AllowAccessToAll.
    */
    ErrorCode File::SetAttributes(const std::wstring& path, FileAttributes::Enum fileAttributes)
    {
        ErrorCode error;
        auto ntPath = Path::ConvertToNtPath(path);
        if(!::SetFileAttributesW(ntPath.c_str(), fileAttributes))
        {
            error = ErrorCode::FromWin32Error();
        }

        return error;
    }

#if defined(PLATFORM_UNIX)
    /*
     Grants 777 permission to a file/directory.
    */
    ErrorCode File::AllowAccessToAll(const std::wstring& path)
    {
        auto ntPath = Path::ConvertToNtPath(path);
        LPCWSTR lpFileName = ntPath.c_str();
        if (lpFileName == NULL)
        {
            Trace.WriteError(
                TraceSource,
                L"File.AllowAccessToAll",
                "AllowAccessToAll Failed. Error:FileNotFound, path:{0}, ntPath:{1}",
                path,
                ntPath);
            opensf::os::set_last_error(opensf::win32::PathNotFound);
            return ErrorCode::FromWin32Error();
        }

        std::string pathA = FileNormalizePath(lpFileName);
        int result = chmod(pathA.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
        if (result != 0)
        {
            auto error = FileGetLastErrorFromErrno();
            Trace.WriteError(
                TraceSource,
                L"File.AllowAccessToAll",
                "AllowAccessToAll Failed. Error:{0}, path:{1}, lpFileName:{2}",
                result,
                path,
                lpFileName);
            opensf::os::set_last_error(error);
            return ErrorCode::FromWin32Error(error);
        }

        return ErrorCodeValue::Success;
    }
#endif

    ErrorCode File::RemoveReadOnlyAttribute(const std::wstring& path)
    {
        FileAttributes::Enum attributes;
        ErrorCode attribError = File::GetAttributes(path, attributes);

        if (attribError.IsSuccess())
        {
            bool isReadOnlySet = (attributes & FileAttributes::ReadOnly) != 0;
            if (isReadOnlySet)
            {
                attributes = FileAttributes::Enum(attributes & ~FileAttributes::ReadOnly);
                attribError = File::SetAttributes(path, attributes);
            }
        }

        return attribError;
    }

    ErrorCode File::Delete()
    {
        return File::Delete2(fileName_);
    }

    void File::Delete(
        const std::wstring& path,
        bool throwIfNotFound)
    {
        bool success = File::Delete(path, NOTHROW());
        if (!success)
        {
            ::DWORD status = opensf::os::last_error();

            if ((status != opensf::win32::FileNotFound &&
                status != opensf::win32::PathNotFound &&
                status != opensf::win32::InvalidName)||
                throwIfNotFound )
            {
                THROW_FMT(WinError(status), "Delete failed for file at '{0}'", path);
            }
        }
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

    ErrorCode File::Delete2( std::wstring const & path, bool const deleteReadonly)
    {
        bool success = File::Delete(path, NOTHROW(), deleteReadonly);
        if (!success)
        {
            return ErrorCode::FromWin32Error();
        }

        return ErrorCode::Success();
    }

    ErrorCode File::Replace(std::wstring const & replacedFileName, std::wstring const & replacementFileName, std::wstring const & backupFileName, bool ignoreMergeErrors)
    {
#ifdef PLATFORM_UNIX
        ignoreMergeErrors;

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
#else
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
#endif

        return ErrorCode::Success();
    }

    bool File::CreateHardLink(std::wstring const & fileName, std::wstring const & existingFileName)
    {
#ifdef PLATFORM_UNIX
        std::string fileNameUtf8;
        StringUtility::Utf16ToUtf8(fileName, fileNameUtf8);
        std::string existingFileNameUtf8;
        StringUtility::Utf16ToUtf8(existingFileName, existingFileNameUtf8);
        auto retval = link(existingFileNameUtf8.c_str(), fileNameUtf8.c_str());
        if (retval < 0)
        {
            auto err = opensf::os::errno_code().value();
            Trace.WriteWarning(
                TraceSource,
                "{0}: link({1}, {2}) failed: {3}",
                __func__,
                existingFileNameUtf8,
                fileNameUtf8,
                err);
        }

        return retval == 0;
#else
        auto ntPathFileName = Path::ConvertToNtPath(fileName);
        auto ntPathExistingFileName = Path::ConvertToNtPath(existingFileName);
        BOOL result = ::CreateHardLinkW(
            ntPathFileName.c_str(),
            ntPathExistingFileName.c_str(),
            0);

        return (result != 0);
#endif
    }

    std::shared_ptr<File::IFileEnumerator> File::Search(std::wstring && pattern)
    {
        return std::make_shared<FileFind>(std::move(pattern));
    }

    bool File::TryGetSize(/* [out] */ std::int64_t & size) const
    {
        return GetSize(size).IsSuccess();
    }

    ErrorCode File::GetSize(std::int64_t & size) const
    {
        ::LARGE_INTEGER length;
        if (GetFileSizeEx(handle_, &length) == 0)
        {
            size = 0;
            return ErrorCode::FromWin32Error();
        }

        size = length.QuadPart;
        return ErrorCode();
    }

    ErrorCode File::GetSize(std::wstring const & fname, /* [out] */ std::int64_t & size)
    {
        if (!File::Exists(fname))
        {
            Trace.WriteInfo(
                TraceSource, 
                "GetSize: file not found {0}",
                fname);

            size = 0;
            return ErrorCodeValue::Success;
        }

        File file;
        auto error = file.TryOpen(fname, FileMode::Open, FileAccess::Read, FileShare::Read);
        if (!error.IsSuccess()) 
        { 
            Trace.WriteWarning(
                TraceSource, 
                "failed to open {0}: {1}",
                fname,
                error);

            return error;
        }

        std::int64_t fileSize = 0;
        error = file.GetSize(fileSize);
        if (!error.IsSuccess()) 
        { 
            Trace.WriteWarning(
                TraceSource, 
                "failed to get file size {0}: {1}",
                fname,
                error);

            return error;
        }

        error = file.Close2();
        if (!error.IsSuccess()) 
        { 
            Trace.WriteWarning(
                TraceSource, 
                "failed to close {0}: {1}",
                fname,
                error);

            return error;
        }

        size = fileSize;

        return error;
    }

    std::int64_t File::size() const
    {
        std::int64_t size;
        CHK_WBOOL(TryGetSize(size));
        return size;
    }

#if !defined(PLATFORM_UNIX)
    void File::resize(std::int64_t position)
    {
        ::LARGE_INTEGER oldPosition, delta;
        delta.QuadPart = position;
        CHK_WBOOL(SetFilePointerEx(handle_, delta, &oldPosition, FILE_BEGIN));
        CHK_WBOOL(SetEndOfFile(handle_));
    }
#endif

    std::int64_t File::Seek(std::int64_t offset, Common::SeekOrigin::Enum origin)
    {
        ::LARGE_INTEGER newPosition, delta;
        delta.QuadPart = offset;

        CHK_WBOOL( SetFilePointerEx(handle_, delta, &newPosition, (int)origin) );
        return newPosition.QuadPart;
    }

    void File::Flush()
    {
        CHK_WBOOL( ::FlushFileBuffers(handle_) );
    }

#if !defined(PLATFORM_UNIX)
    ErrorCode File::FlushVolume(const WCHAR driveLetter)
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
#endif // !defined(PLATFORM_UNIX)


    ErrorCode File::Touch(std::wstring const & fileName)
    {
        File file;
        auto error = file.TryOpen(
            fileName, 
            FileMode::OpenOrCreate, 
            FileAccess::Write, 
            FileShare::None);

        if (!error.IsSuccess())
        {
            Trace.WriteWarning(
                TraceSource,
                "Failed to touch file '{0}': {1}",
                fileName,
                error);

            return error;
        }

        error = file.Close2();

        if (!error.IsSuccess())
        {
            Trace.WriteWarning(
                TraceSource,
                "Failed to close file after touch '{0}': {1}",
                fileName,
                error);
        }

        return error;
    }

    bool File::Exists(const std::wstring& path)
    {
        auto ntPath = Path::ConvertToNtPath(path);
        ::DWORD result = ::GetFileAttributesW(ntPath.c_str());

        if (result != opensf::win32::InvalidFileAttributes) {
            return (result & Common::FileAttributes::Directory) == 0; // not a directory
        }
        if (result == opensf::win32::FileNotFound)
            return false;
        if (result == opensf::win32::AccessDenied)
            return true;

        // CONSIDER: throwing exception on unknown failures
        return false;
    }

    ErrorCode File::Move( const std::wstring& SourceFile, const std::wstring& DestFile, bool throwIfFail)
    {
        //Log.Info.WriteLine("[FILE] Moving from <{0}> to <{1}>", SourceFile, DestFile);
#if defined(PLATFORM_UNIX)
        auto flag = 0;
#else
        auto flag = Common::MoveFileMode::WriteThrough;
#endif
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
        : file_handle_(opensf::win32::InvalidHandleValue),
        file_name_(fileName)
    {
        //
        // Open the file handle, marking the file to be deleted upon close.
        //
        auto ntPath = Path::ConvertToNtPath(fileName);
        file_handle_
            = CreateFileW(ntPath.c_str(), Common::FileAccess::All, Common::FileShare::ReadWriteDelete, NULL, Common::FileMode::OpenOrCreate, Common::FileAttributes::Temporary | Common::FileAttributes::DeleteOnClose, NULL);
        std::error_code err = opensf::os::last_error_code();
        system_error_if(file_handle_ == opensf::win32::InvalidHandleValue, err, "Cannot create temporary file at {0}", fileName);
    }

    temporary_file::~temporary_file()
    {
        if (file_handle_ != opensf::win32::InvalidHandleValue)
        {
#if !defined(PLATFORM_UNIX)
            if (!CloseHandle(file_handle_))
            {
                std::error_code err = opensf::os::last_error_code();
                FAIL_CODING_ERROR_FMT("Cannot close file handle of temp file at {0} because of {1}", file_name_, err);
            }
#else
            if (0 != close((int)file_handle_))
            {
                auto error = opensf::os::errno_code();
                FAIL_CODING_ERROR_FMT("Cannot close file handle of temp file at {0} because of {1}", file_name_, error.value());
            }
#endif
        }
    }

#if defined(PLATFORM_UNIX)
    class ScpSessionManagerSingleton
    {
        DENY_COPY(ScpSessionManagerSingleton)

    public:
        class ScpRequest
        {
            friend class ScpSessionManagerSingleton;

        private:
            std::string peer_;
            std::string src_;
            std::string dest_;
            std::string acct_;
            std::string passwd_;

            bool write_;

            std::binary_semaphore completed_{0};
            ErrorCode error_;
            std::size_t szCopied_;
            std::size_t szSrc_;

        public:
            ScpRequest(const std::string &peer, const std::string &acct, const std::string &passwd, const std::string &src, const std::string &dest, bool write)
            : peer_(peer), src_(src), dest_(dest), acct_(acct), passwd_(passwd), write_(write), error_(ErrorCodeValue::Success), szCopied_(0), szSrc_(0)
            {
            }

            void WaitForCompletion() { completed_.acquire(); }

            void SetCompleted() { completed_.release(); }

            ErrorCode GetError() { return error_; }

            std::size_t GetSrcSize() { return szSrc_; }

            std::size_t GetCopiedSize() { return szCopied_; }
        };

        class ScpWorker
        {
        public:
            explicit ScpWorker(std::shared_ptr<ScpRequest> const & first)
                : peerAddr_(first->peer_), account_(first->acct_), password_(first->passwd_)
            {
                queue_.push(first);
            }

            static std::shared_ptr<ScpWorker> Start(std::shared_ptr<ScpRequest> const & first)
            {
                auto worker = std::make_shared<ScpWorker>(first);
                // The manager may replace a closed worker before its thread finishes cleanup.
                std::thread(ScpWorkerThreadStart, worker).detach();
                return worker;
            }

            bool QueueWork(std::shared_ptr<ScpRequest> const & request)
            {
                {
                    std::lock_guard lock(queueLock_);
                    if (closed_) return false;
                    queue_.push(request);
                }
                ready_.notify_one();
                return true;
            }

        private:
            std::string peerAddr_;
            std::string account_;
            std::string password_;

            int errno_ = 0;
            bool closed_ = false;

            std::mutex queueLock_;
            std::condition_variable ready_;
            std::queue<std::shared_ptr<ScpRequest>> queue_;

            std::shared_ptr<ScpRequest> TakeNext()
            {
                std::unique_lock lock(queueLock_);
                if (!ready_.wait_for(lock, std::chrono::seconds(10), [this] { return !queue_.empty(); }))
                {
                    // Retire under the enqueue lock so a racing caller starts a new worker.
                    closed_ = true;
                    return {};
                }

                auto request = std::move(queue_.front());
                queue_.pop();
                return request;
            }

            static void ScpWorkerThreadCleanup(std::shared_ptr<ScpWorker> const & worker, LIBSSH2_SESSION *session, LIBSSH2_SFTP *sftp_session)
            {
                Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} is cleaning up with errno {1}.", worker->peerAddr_, worker->errno_);

                if (sftp_session)
                {
                    libssh2_sftp_shutdown(sftp_session);
                }

                if (session)
                {
                    worker->errno_ = libssh2_session_last_errno(session);
                    libssh2_session_disconnect(session, "Shutdown");
                    libssh2_session_free(session);
                }

                // clean up the queue
                std::lock_guard lock(worker->queueLock_);
                worker->closed_ = true;
                while (!worker->queue_.empty())
                {
                    auto pRequest = std::move(worker->queue_.front());
                    worker->queue_.pop();
                    pRequest->error_ = ErrorCodeValue::ObjectClosed;
                    pRequest->SetCompleted();
                }
            }

            static void ScpWorkerThreadStart(std::shared_ptr<ScpWorker> worker)
            {
                const char* ScpTmpFileSuffix = "._sftmp_";

                Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} Created.", worker->peerAddr_);

                struct addrinfo hints;
                struct addrinfo *peer, *peeriter;
                memset(&hints, 0, sizeof(struct addrinfo));
                hints.ai_family = AF_UNSPEC;
                hints.ai_socktype = SOCK_STREAM;
                int ret = getaddrinfo(worker->peerAddr_.c_str(), "ssh", &hints, &peer);
                if(0 != ret)
                {
                    worker->errno_ = opensf::os::errno_code().value();
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: getaddrinfo failed with error: {1}.", worker->peerAddr_, gai_strerror(ret));
                    return;
                }
                int sock = socket(AF_INET, SOCK_STREAM, 0);
                if(-1 == sock)
                {
                    worker->errno_ = opensf::os::errno_code().value();
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: socket failed with errno {1}.", worker->peerAddr_, worker->errno_);
                    return;
                }

                bool connected = false;
                struct sockaddr_in *sin;
                peeriter = peer;
                while (peeriter)
                {
                    sin = (struct sockaddr_in *) peeriter->ai_addr;
                    if (connect(sock, (struct sockaddr*)(sin), sizeof(struct sockaddr_in)) == 0)
                    {
                        connected = true;
                        break;
                    }
                    peeriter = peeriter->ai_next;
                }

                if (!connected)
                {
                    worker->errno_ = opensf::os::errno_code().value();
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: connect failed with errno {1}.", worker->peerAddr_, worker->errno_);
                    freeaddrinfo(peer);
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    return;
                }
                freeaddrinfo(peer);

                LIBSSH2_SESSION *session = libssh2_session_init();

                if (!session)
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ssh session initialization failed.");
                    worker->errno_ = ENOMEM;
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    return;
                }

                int rc = libssh2_session_handshake(session, sock);

                if (rc) {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: ssh session handshake failed with {1}.", worker->peerAddr_, rc);
                    ScpWorkerThreadCleanup(worker, session, 0);
                    return;
                }

                if (libssh2_userauth_password(session, worker->account_.c_str(), worker->password_.c_str()))
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: ssh authentication failed.", worker->peerAddr_);
                    ScpWorkerThreadCleanup(worker, session, 0);
                    return;
                }

                LIBSSH2_SFTP *sftp_session = libssh2_sftp_init(session);
                if (!sftp_session)
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: sftp session initialization failed.", worker->peerAddr_);
                    ScpWorkerThreadCleanup(worker, session, sftp_session);
                    return;
                }

                // process the queue items
                while (auto pRequest = worker->TakeNext())
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} is processing request: Src: {1}, Dest: {2}, Op: {3}",
                                    pRequest->peer_, pRequest->src_, pRequest->dest_,
                                    pRequest->write_ ? "Upload" : "Download");
                    if (pRequest->write_)
                    {
                        struct stat srcinfo;
                        if (stat(pRequest->src_.c_str(), &srcinfo) != 0)
                        {
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to stat source file {0}", pRequest->src_);
                            pRequest->error_.Overwrite(ErrorCodeValue::FileNotFound);
                            pRequest->SetCompleted();
                            continue;
                        }

                        pRequest->szSrc_ = srcinfo.st_size;

                        int srcfile = open(pRequest->src_.c_str(), O_RDONLY | O_CLOEXEC);
                        if (srcfile < 0) {
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to open source file {0}", pRequest->src_);
                            pRequest->error_.Overwrite(ErrorCodeValue::FileNotFound);
                            pRequest->SetCompleted();
                            continue;
                        }

                        std::string tmpdest = pRequest->dest_ + ScpTmpFileSuffix;
                        LIBSSH2_CHANNEL *channel = libssh2_scp_send(session, tmpdest.c_str(), srcinfo.st_mode & 0777, (unsigned long)srcinfo.st_size);
                        if (!channel)
                        {
                            close(srcfile);
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to open scp channel for {0}. {1}", tmpdest, libssh2_session_last_errno(session));
                            pRequest->error_.Overwrite(static_cast<ErrorCodeValue::Enum>(opensf::win32::FromWin32(opensf::win32::PathNotFound)));
                            pRequest->SetCompleted();
                            continue;
                        }

                        char buf[4096];
                        bool internal_failure = false;
                        std::size_t totalsize = 0;
                        do
                        {
                            ssize_t nread = read(srcfile, buf, sizeof(buf));
                            if (nread <= 0) {
                                if (nread < 0 && opensf::os::errno_code() == std::errc::interrupted) continue;
                                break;
                            }
                            char* ptr = buf;
                            do
                            {
                                rc = libssh2_channel_write(channel, ptr, nread);
                                if (rc < 0)
                                {
                                    Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to write scp channel. {0}", libssh2_session_last_errno(session));
                                    pRequest->error_.Overwrite(ErrorCodeValue::SendFailed);
                                    internal_failure = true;
                                    break;
                                }
                                else
                                {
                                    ptr += rc;
                                    nread -= rc;
                                    totalsize += rc;
                                    pRequest->szCopied_ += rc;
                                }
                            } while (nread);
                        } while (!internal_failure);

                        if (srcfile >= 0)
                        {
                            close(srcfile);
                        }

                        libssh2_channel_send_eof(channel);
                        libssh2_channel_wait_eof(channel);
                        libssh2_channel_wait_closed(channel);
                        libssh2_channel_free(channel);

                        if (libssh2_sftp_rename(sftp_session, tmpdest.c_str(), pRequest->dest_.c_str()))
                        {
                            pRequest->error_.Overwrite(ErrorCode::FromErrno(libssh2_sftp_last_error(sftp_session)));
                            pRequest->SetCompleted();
                            continue;
                        }
                        pRequest->SetCompleted();
                    }

                    else // if (pRequest->write_)
                    {
                        std::string tmpdest = pRequest->dest_ + ScpTmpFileSuffix;
                        int destfile = open(tmpdest.c_str(), O_CREAT | O_WRONLY | O_TRUNC | O_CLOEXEC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
                        if (destfile < 0) {
                            auto error = opensf::os::errno_code();
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to create tmp target file {0}. {1}", tmpdest, error.value());
                            pRequest->error_.Overwrite(ErrorCode::FromErrno(error.value()));
                            pRequest->SetCompleted();
                            continue;
                        }

                        struct stat srcinfo;
                        LIBSSH2_CHANNEL *channel = libssh2_scp_recv(session, pRequest->src_.c_str(), &srcinfo);

                        if (!channel)
                        {
                            close(destfile);
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to open scp channel for {0}. {1}", pRequest->src_, libssh2_session_last_errno(session));
                            pRequest->error_.Overwrite(static_cast<ErrorCodeValue::Enum>(opensf::win32::FromWin32(opensf::win32::PathNotFound)));
                            pRequest->SetCompleted();
                            continue;
                        }
                        pRequest->szSrc_ = srcinfo.st_size;

                        std::size_t got = 0;
                        char buf[4096];
                        while (got < srcinfo.st_size)
                        {
                            int amount = sizeof(buf);

                            if((srcinfo.st_size - got) < amount)
                            {
                                amount = (int)(srcinfo.st_size - got);
                            }

                            rc = libssh2_channel_read(channel, buf, amount);

                            if(rc > 0)
                            {
                                int remaining = rc;
                                char* ptr = buf;
                                do
                                {
                                    ssize_t nwrite = write(destfile, ptr, remaining);
                                    if (nwrite < 0)
                                    {
                                        auto error = opensf::os::errno_code();
                                        if (error == std::errc::interrupted) continue;
                                        Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to write file content");
                                        pRequest->error_.Overwrite(ErrorCode::FromErrno(error.value()));
                                        break;
                                    }
                                    else
                                    {
                                        remaining -= nwrite;
                                        ptr += nwrite;
                                        pRequest->szCopied_ += nwrite;
                                    }
                                } while (remaining != 0);
                            }
                            else if(rc < 0)
                            {
                                auto error = ErrorCode::FromErrno();
                                Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to read from scp channel {0}", libssh2_session_last_errno(session));
                                pRequest->error_.Overwrite(error);
                                break;
                            }
                            got += rc;
                        }

                        close(destfile);
                        if (rename(tmpdest.c_str(), pRequest->dest_.c_str()) != 0)
                        {
                            pRequest->error_.Overwrite(ErrorCode::FromErrno());
                        }

                        libssh2_channel_send_eof(channel);
                        libssh2_channel_wait_eof(channel);
                        libssh2_channel_wait_closed(channel);
                        pRequest->SetCompleted();

                        libssh2_channel_free(channel);
                    }
                }

                ScpWorkerThreadCleanup(worker, session, sftp_session);
                close(sock);

                Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} Exited.", worker->peerAddr_);
            }
        };

    private:
        friend Global<ScpSessionManagerSingleton> make_global<ScpSessionManagerSingleton>();
        ScpSessionManagerSingleton() = default;

    public:
        static ScpSessionManagerSingleton* GetSingleton()
        {
            static auto singleton = make_global<ScpSessionManagerSingleton>();
            static int rc = libssh2_init(0);
            assert(rc == 0);

            return singleton.get();
        }

        std::shared_ptr<ScpRequest> QueueWork(const std::string & peer, const std::string & acct, const std::string &passwd, const std::string & src, const std::string & dest, bool write)
        {
            auto request = std::make_shared<ScpRequest>(peer, acct, passwd, src, dest, write);
            std::lock_guard lock(apiLock_);
            auto & worker = workers_[peer + ":" + acct + ":" + passwd];
            if (!worker || !worker->QueueWork(request))
            {
                worker = ScpWorker::Start(request);
            }
            return request;
        }

    private:
        std::mutex apiLock_;
        std::map<std::string, std::shared_ptr<ScpWorker>> workers_;
    };

    ErrorCode File::Copy(const std::wstring& src, const std::wstring& dest, const std::wstring& acct, const std::wstring& pwd, bool overwrite)
    {
        bool isWrite = false;
        std::string peerA, acctA, pwdA;
        StringUtility::Utf16ToUtf8(acct, acctA);
        StringUtility::Utf16ToUtf8(pwd, pwdA);

        // for scp copy
        if(src.find(L":/")!=std::wstring::npos || dest.find(L":/")!=std::wstring::npos)
        {
            std::string srcA, destA;
            StringUtility::Utf16ToUtf8(src, srcA);
            StringUtility::Utf16ToUtf8(dest, destA);
            std::replace(srcA.begin(), srcA.end(), '\\', '/');
            std::replace(destA.begin(), destA.end(), '\\', '/');

            auto scpSeparatorPos = destA.find(":/");
            if(scpSeparatorPos == std::string::npos)
            {
                mkdir_r(destA);
            }
            else
            {
                peerA = destA.substr(0, scpSeparatorPos);
                destA = destA.substr(scpSeparatorPos + 1);
                isWrite = true;
            }

            if (!isWrite)
            {
                scpSeparatorPos = srcA.find(":/");
                if(scpSeparatorPos != std::string::npos)
                {
                    peerA = srcA.substr(0, scpSeparatorPos);
                    srcA = srcA.substr(scpSeparatorPos + 1);
                }
            }

            ScpSessionManagerSingleton *pScpSessionManager = ScpSessionManagerSingleton::GetSingleton();

            auto pRequest = pScpSessionManager->QueueWork(peerA, acctA, pwdA, srcA, destA, isWrite);
            pRequest->WaitForCompletion();
            ErrorCode err = pRequest->GetError();

            Trace.WriteInfo(TraceSource, L"SCPCopy", "Finish ScpCopy: src: {0}, dest: {1}, account: {2}, Ret: {3}, SrcSize: {4}, CopiedSize: {5}, Session Id: {6}. ",
                            src, dest, acct, pRequest->GetError(), pRequest->GetSrcSize(), pRequest->GetCopiedSize(), (int) syscall(__NR_gettid));

            return err;
        }
        else
        {
            return ErrorCodeValue::OperationFailed;
        }
    }
#endif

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

    ErrorCode File::MoveTransacted(const std::wstring& source, const std::wstring& destination, bool owerwrite)
    {
        bool isReadOnly = false;
#if defined(PLATFORM_UNIX)
        DWORD flag = 0;
#else
        DWORD flag = Common::MoveFileMode::WriteThrough;
#endif
        DWORD fileAttributes = opensf::win32::InvalidFileAttributes;
        std::wstring srcUncPath = Path::ConvertToNtPath(source);
        std::wstring destUncPath = Path::ConvertToNtPath(destination);
        if (owerwrite)
        {
            if (File::Exists(destination))
            {
                fileAttributes = ::GetFileAttributesW(destUncPath.c_str());
                if (fileAttributes == opensf::win32::InvalidFileAttributes)
                {
                    return ErrorCode::FromWin32Error(fileAttributes);
                }
                if (fileAttributes & Common::FileAttributes::ReadOnly)
                {
                    isReadOnly = true;
                    if (!::SetFileAttributesW(destUncPath.c_str(), fileAttributes & !Common::FileAttributes::ReadOnly))
                    {
                        return ErrorCode::FromWin32Error();
                    }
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
            if (!::SetFileAttributesW(destUncPath.c_str(), fileAttributes | Common::FileAttributes::ReadOnly))
            {
                return ErrorCode::FromWin32Error();
            }
        }
        return ErrorCodeValue::Success;
    }


    std::wstring File::GetTempFileNameW(std::wstring const& path)
    {
        std::wstring tempFileName;
        StringWriter writer(tempFileName);
        writer.Write(ThreadRandom::Next(std::numeric_limits<int>::max()));
        writer.Write("-");
        writer.Write(ProcessUtility::GetThreadId());

        return Path::Combine(path, tempFileName);
    }

    ErrorCode File::SafeCopy(
        const std::wstring & src,
        const std::wstring & dest,
        bool overwrite,
        bool shouldAcquireLock,
        Common::TimeSpan const timeout)
    {
        std::wstring path = Path::GetDirectoryName(dest);
        path = path.empty() ? Directory::GetCurrentDirectory() : path;
        if (!path.empty())
        {
            ErrorCode err = Directory::Create2(path);
            if (!err.IsSuccess())
            {
                Trace.WriteWarning(
                    TraceSource,
                    L"SafeCopy",
                    "Failed to create directory. Path:{0}, Error:{1}",
                    path,
                    err);
                return err;
            }
        }
        else
        {
            path = L".";
        }

        std::wstring tempFilePath = GetTempFileName(path);

        Trace.WriteNoise(
            TraceSource,
            L"SafeCopy",
            "Doing Safecopy from {0} to temp file {1} {2} overwrite. shouldAcquireLock: {3}",
            src,
            tempFilePath,
            overwrite ? L"with" : L"without",
            shouldAcquireLock);

        FileReaderLock srcLock(src);
        FileWriterLock cacheLock(tempFilePath), destLock(dest);
        if(shouldAcquireLock)
        {
            ErrorCode error = srcLock.Acquire(timeout);
            if(!error.IsSuccess())
            {
                return error;
            }

            error = cacheLock.Acquire(timeout);
            if(!error.IsSuccess())
            {
                return error;
            }

            error = destLock.Acquire(timeout);
            if(!error.IsSuccess())
            {
                return error;
            }
        }

        ErrorCode error = File::Copy(src, tempFilePath, overwrite);
        if (!error.IsSuccess())
        {
            auto err = File::Delete2(tempFilePath);
            if (!err.IsSuccess())
            {
                Trace.WriteInfo(
                    TraceSource,
                    L"SafeCopy",
                    "SafeCopy failed to clean up '{0}' after copy from '{1}' failed. Error: {2}",
                    tempFilePath,
                    src,
                    err);
            }

            return error;
        }

        error = File::MoveTransacted(tempFilePath, dest, overwrite);
        if (!error.IsSuccess())
        {
            auto err = File::Delete2(tempFilePath);
            if (!err.IsSuccess())
            {
                Trace.WriteInfo(
                    TraceSource,
                    L"SafeCopy",
                    "SafeCopy failed to clean up '{0}' after move to '{1}' failed. Error: {2}",
                    tempFilePath,
                    dest,
                    err);
            }
        }

        return error;
    }

    ErrorCode File::Echo(const std::wstring & src, const std::wstring & dest, Common::TimeSpan const timeout)
    {
        if (!File::Exists(dest))
        {
            Trace.WriteInfo(TraceSource, L"Echo", "Destination not found SafeCopy Started file {0} to {1}", src, dest);
            return File::SafeCopy(src, dest, true, true, timeout);
        }
        return ErrorCodeValue::Success;
    }   

    std::string File::GetFileAccessDiagnostics(std::string const & path)
    {
#ifdef PLATFORM_UNIX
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

#else

        path;
        return std::string();

#endif
    }
} // end namespace Common
