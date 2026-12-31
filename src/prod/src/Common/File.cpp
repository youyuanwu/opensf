// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/File.h"
#include "Common/Directory.h"
#include "Common/FilePlatform.h"
#include "Common/FileReaderLock.h"
#include "Common/FileWriterLock.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/ProcessUtility.h"
#include "Common/StringLiteral.h"
#include "Common/ThreadRandom.h"
#include "Common/Throw.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.error;
import opensf.win32.errors;

namespace Common
{
    namespace fs = std::filesystem;
    using FilePlatform::NativePath;
    StringLiteral const TraceSource("File");

    File::File() = default;
    File::~File() { close(); }

    File::File(File && other) noexcept
        : fileName_(std::move(other.fileName_))
        , handle_(std::exchange(other.handle_, InvalidHandle()))
        , owned_(std::exchange(other.owned_, false))
    {
    }

    File & File::operator=(File && other) noexcept
    {
        if (this != &other)
        {
            close();
            fileName_ = std::move(other.fileName_);
            handle_ = std::exchange(other.handle_, InvalidHandle());
            owned_ = std::exchange(other.owned_, false);
        }
        return *this;
    }

    File::NativeHandle File::GetHandle() const { return handle_; }

    File::Result<void> File::close()
    {
        auto handle = std::exchange(handle_, InvalidHandle());
        if (!std::exchange(owned_, false)) { return {}; }
        return CloseNative(handle);
    }

    ErrorCode File::ToError(std::error_code error)
    {
        return ErrorCode::FromWin32Error(FilePlatform::ToWin32Error(error));
    }

    File::SearchResults::SearchResults(std::wstring pattern) : pattern_(std::move(pattern)) {}

    ErrorCode File::SearchResults::MoveNext()
    {
        if (!initialized_)
        {
            initialized_ = true;
            // Snapshot before callers start moving or deleting entries.
            auto error = Load();
            if (!error.IsSuccess()) { return error; }
        }
        if (next_ == entries_.size()) { return ErrorCode::FromWin32Error(opensf::win32::NoMoreFiles); }
        ++next_;
        return ErrorCodeValue::Success;
    }

    File::SearchResults File::Search(std::wstring pattern)
    {
        return SearchResults(std::move(pattern));
    }

    File::Result<File> File::open(std::wstring const & path, FileOpenOptions options)
    {
        return open(NativePath(path), options);
    }

    File::Result<File> File::open(wchar_t const * path, FileOpenOptions options)
    {
        if (!path) { return std::unexpected(std::make_error_code(std::errc::invalid_argument)); }
        return open(std::wstring(path), options);
    }

    std::expected<fs::file_status, std::error_code> FilePlatform::FileStatus(fs::path const & path)
    {
        std::error_code error;
        auto status = fs::status(path, error);
        if (error) { return std::unexpected(error); }
        if (!fs::is_regular_file(status) && !fs::is_directory(status))
        {
            return std::unexpected(std::make_error_code(std::errc::permission_denied));
        }
        return status;
    }

    bool File::Exists(std::wstring const & path)
    {
        std::error_code error;
        return fs::is_regular_file(NativePath(path), error);
    }

    ErrorCode File::GetLastWriteTime(std::wstring const & path, DateTime & lastWriteTime)
    {
        auto native = NativePath(path);
        auto status = FilePlatform::FileStatus(native);
        if (!status) { return ToError(status.error()); }

        std::error_code error;
        auto time = fs::last_write_time(native, error);
        if (error) { return ToError(error); }

        auto unixTime = FilePlatform::ToSystemTime(time).time_since_epoch();
        auto seconds = std::chrono::floor<std::chrono::seconds>(unixTime);
        auto remainder = std::chrono::duration_cast<std::chrono::nanoseconds>(unixTime - seconds);
        lastWriteTime = DateTime::FromUnixTime(seconds.count(), remainder.count());
        return ErrorCodeValue::Success;
    }

    bool File::create_hard_link(std::wstring const & fileName, std::wstring const & existingFileName)
    {
        std::error_code error;
        fs::create_hard_link(NativePath(existingFileName), NativePath(fileName), error);
        if (error)
        {
            Trace.WriteWarning(TraceSource, "{0}: link({1}, {2}) failed: {3}", __func__, existingFileName, fileName, error.value());
        }
        return !error;
    }

    File::Result<void> File::read_exact(std::span<std::byte> buffer)
    {
        while (!buffer.empty())
        {
            auto count = read(buffer);
            if (!count) { return std::unexpected(count.error()); }
            if (*count == 0) { return std::unexpected(std::make_error_code(std::errc::io_error)); }
            buffer = buffer.subspan(*count);
        }
        return {};
    }

    File::Result<void> File::write_all(std::span<std::byte const> buffer)
    {
        while (!buffer.empty())
        {
            auto count = write(buffer);
            if (!count) { return std::unexpected(count.error()); }
            if (*count == 0) { return std::unexpected(std::make_error_code(std::errc::io_error)); }
            buffer = buffer.subspan(*count);
        }
        return {};
    }

    File::Result<std::wstring> File::read_utf16(bool skipBom)
    {
        static_assert(sizeof(wchar_t) == 2);
        auto length = size();
        if (!length) { return std::unexpected(length.error()); }
        if (*length % sizeof(wchar_t) || (skipBom && !*length))
        {
            return std::unexpected(std::make_error_code(std::errc::illegal_byte_sequence));
        }
        std::wstring text(*length / sizeof(wchar_t), L'\0');
        auto result = read_exact(std::as_writable_bytes(std::span(text)));
        if (!result) { return std::unexpected(result.error()); }
        if (skipBom) { text.erase(0, 1); }
        auto end = text.find(L'\0');
        if (end != std::wstring::npos) { text.resize(end); }
        return text;
    }

    namespace
    {
        template<class Buffer>
        File::Result<Buffer> ReadContents(std::filesystem::path const & path, FileShare::Enum share, std::size_t limit)
        {
            auto file = File::open(path, {.share = share, .attributes = FileAttributes::SequentialScan});
            if (!file) { return std::unexpected(file.error()); }
            auto size = file->size();
            if (!size) { return std::unexpected(size.error()); }
            Buffer result;
            if (*size > limit || *size > result.max_size())
            {
                return std::unexpected(std::make_error_code(std::errc::file_too_large));
            }
            result.resize(static_cast<std::size_t>(*size));
            auto read = file->read_exact(std::as_writable_bytes(std::span(result)));
            if (!read) { return std::unexpected(read.error()); }
            return result;
        }
    }

    File::Result<std::vector<std::byte>> File::read_file(std::filesystem::path const & path, FileShare::Enum share)
    {
        return ReadContents<std::vector<std::byte>>(path, share, SIZE_MAX);
    }

    File::Result<std::vector<std::byte>> File::read_file(std::wstring const & path, FileShare::Enum share)
    {
        return read_file(NativePath(path), share);
    }

    File::Result<std::string> File::read_text(std::wstring const & path, std::size_t limit)
    {
        return ReadContents<std::string>(NativePath(path), FileShare::Read, limit);
    }

    File::Result<void> File::write_file(std::filesystem::path const & path, std::span<std::byte const> data)
    {
        auto file = open(path, {FileMode::Create, FileAccess::Write});
        if (!file) { return std::unexpected(file.error()); }
        auto written = file->write_all(data);
        if (!written) { return written; }
        return file->close();
    }

    File::Result<void> File::write_file(std::wstring const & path, std::span<std::byte const> data)
    {
        return write_file(NativePath(path), data);
    }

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
            auto status = opensf::os::last_error();

            if ((status != opensf::win32::FileNotFound &&
                status != opensf::win32::PathNotFound &&
                status != opensf::win32::InvalidName)||
                throwIfNotFound )
            {
                THROW_FMT(WinError(status), "Delete failed for file at '{0}'", path);
            }
        }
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

    File::Result<std::uint64_t> File::size(std::wstring const & path)
    {
        if (!Exists(path)) { return 0; }
        auto file = open(path, {.share = FileShare::Read});
        if (!file) { return std::unexpected(file.error()); }
        auto length = file->size();
        if (!length) { return length; }
        auto closed = file->close();
        if (!closed) { return std::unexpected(closed.error()); }
        return length;
    }

    ErrorCode File::Touch(std::wstring const & fileName)
    {
        auto file = open(fileName, {FileMode::OpenOrCreate, FileAccess::Write});
        if (!file) { return ToError(file.error()); }
        return ToError(file->close());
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
        path = path.empty() ? Directory::GetCurrentDirectoryW() : path;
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

        std::wstring tempFilePath = GetTempFileNameW(path);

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

        ErrorCode error = File::Copy(src, tempFilePath, false);
        if (!error.IsSuccess())
        {
            if (error.IsWin32Error(opensf::win32::AlreadyExists)) { return error; }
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
}
