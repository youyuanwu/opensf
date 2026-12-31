// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/File.h"
#include "Common/Directory.h"
#include "Common/FileAdapters.h"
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
    namespace os = opensf::os;
    using FileAdapters::NativePath;
    StringLiteral const TraceSource("File");

    fs::path FileAdapters::NativePath(std::wstring const & path)
    {
        auto utf8 = StringUtility::Utf16ToUtf8(Path::ConvertToNtPath(path));
        while (utf8.size() > 1 && utf8.back() == '/') { utf8.pop_back(); }
        return fs::path(std::u8string_view(reinterpret_cast<char8_t const *>(utf8.data()), utf8.size()));
    }

    std::wstring FileAdapters::SfPath(fs::path const & path)
    {
        auto utf8 = path.u8string();
        return StringUtility::Utf8ToUtf16(std::string(reinterpret_cast<char const *>(utf8.data()), utf8.size()));
    }

    std::uint32_t FileAdapters::ToWin32Error(std::error_code error)
    {
        namespace win = opensf::win32;
        if (!error) { return win::Success; }
        error = os::normalize_system_error(error);
        if (error.category() == os::windows_error_code(0).category()) { return error.value(); }
        if (error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory) { return win::PathNotFound; }
        if (error == std::errc::filename_too_long) { return win::FilenameExcedRange; }
        if (error == std::errc::file_too_large) { return win::FileTooLarge; }
        if (error == std::errc::illegal_byte_sequence) { return win::NoUnicodeTranslation; }
        if (error == std::errc::permission_denied || error == std::errc::operation_not_permitted ||
            error == std::errc::read_only_file_system || error == std::errc::is_a_directory) { return win::AccessDenied; }
        if (error == std::errc::file_exists) { return win::AlreadyExists; }
        if (error == std::errc::directory_not_empty) { return win::DirNotEmpty; }
        if (error == std::errc::bad_file_descriptor) { return win::InvalidHandle; }
        if (error == std::errc::not_enough_memory) { return win::NotEnoughMemory; }
        if (error == std::errc::device_or_resource_busy) { return win::Busy; }
        if (error == std::errc::no_space_on_device) { return win::DiskFull; }
        if (error == std::errc::operation_would_block) { return win::SharingViolation; }
        if (error == std::errc::too_many_symbolic_link_levels || error == std::errc::result_out_of_range) { return win::BadPathname; }
        if (error == std::errc::io_error) { return win::WriteFault; }
        if (error == std::errc::invalid_argument) { return win::InvalidParameter; }
        return win::GenFailure;
    }

    static ErrorCode ToError(std::error_code error)
    {
        return ErrorCode::FromWin32Error(FileAdapters::ToWin32Error(error));
    }

    static ErrorCode ToReadError(std::error_code error)
    {
        return error == std::errc::io_error ? ErrorCode::FromWin32Error(opensf::win32::ReadFault) : ToError(error);
    }

    void File::ThrowError(ErrorCode const & error)
    {
        // Unwrap only HRESULTs produced from a Win32 code.
        auto hr = error.ToHResult();
        auto code = static_cast<std::uint16_t>(hr);
        throw std::system_error(os::windows_error_code(opensf::win32::FromWin32(code) == hr ? code : hr));
    }

    File::File() = default;
    File::File(NativeHandle handle) : file_(os::file::borrow(handle)) {}
    File::~File() = default;
    File::File(File &&) noexcept = default;
    File & File::operator=(File &&) noexcept = default;

    bool File::IsValid() const { return file_.is_open(); }
    File::NativeHandle File::GetHandle() const { return file_.native_handle(); }
    Result<File::NativeHandle> File::duplicate_handle() const { return file_.duplicate_handle().transform_error(ToError); }
    Result<void> File::close() { return file_.close().transform_error(ToError); }
    Result<std::uint64_t> File::size() const { return file_.size().transform_error(ToError); }
    Result<void> File::resize(std::int64_t length) { return file_.resize(length).transform_error(ToError); }
    Result<void> File::flush() { return file_.flush().transform_error(ToError); }

    Result<std::uint64_t> File::seek(std::int64_t offset, SeekOrigin::Enum origin)
    {
        std::ios_base::seekdir direction;
        switch (origin)
        {
        case SeekOrigin::Begin: direction = std::ios_base::beg; break;
        case SeekOrigin::Current: direction = std::ios_base::cur; break;
        case SeekOrigin::End: direction = std::ios_base::end; break;
        default: return std::unexpected(ErrorCodeValue::InvalidArgument);
        }
        auto position = file_.seek(offset, direction);
        if (!position && offset < 0 && position.error() == std::errc::invalid_argument)
        {
            return std::unexpected(ErrorCode::FromWin32Error(opensf::win32::NegativeSeek));
        }
        return position.transform_error(ToError);
    }

    File::SearchResults::SearchResults(std::wstring pattern) : pattern_(std::move(pattern)) {}

    ErrorCode File::SearchResults::Load()
    {
        auto search = NativePath(pattern_);
        auto pattern = search.filename();
        auto directory = search.has_parent_path() ? search.parent_path() : fs::path(".");
        std::error_code error;
        for (fs::directory_iterator it(directory, error); !error && it != fs::directory_iterator{}; it.increment(error))
        {
            if (!os::file_name_matches(it->path().filename(), pattern)) { continue; }
            FileProperties data;
            if (FileAdapters::ReadProperties(*it, data)) { entries_.push_back(std::move(data)); }
        }
        if (entries_.empty()) { return ErrorCode::FromWin32Error(opensf::win32::FileNotFound); }
        return ErrorCodeValue::Success;
    }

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

    Result<File> File::open(fs::path const & path, FileOpenOptions options)
    {
        os::file_options native;
        switch (options.mode)
        {
        case FileMode::Open: native.creation = os::file_creation::open_existing; break;
        case FileMode::Create: native.creation = os::file_creation::create_always; break;
        case FileMode::OpenOrCreate: native.creation = os::file_creation::open_or_create; break;
        case FileMode::CreateNew: native.creation = os::file_creation::create_new; break;
        case FileMode::Truncate: native.creation = os::file_creation::truncate_existing; break;
        default: return std::unexpected(ErrorCodeValue::InvalidArgument);
        }
        switch (options.access)
        {
        case FileAccess::None:
        case FileAccess::Read: native.access = os::file_access::read; break;
        case FileAccess::Write: native.access = os::file_access::write; break;
        case FileAccess::ReadWrite: native.access = os::file_access::read_write; break;
        case FileAccess::ReadAttributes: native.access = os::file_access::read_attributes; break;
        case FileAccess::Delete: native.access = os::file_access::remove; break;
        case FileAccess::All: native.access = os::file_access::all; break;
        default: return std::unexpected(ErrorCodeValue::InvalidArgument);
        }
        native.share = static_cast<os::file_share>(options.share);
        native.permissions = fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read | fs::perms::others_read;
        native.direct_io = (options.attributes & FileAttributes::NoBuffering) != 0;
        native.extra_attributes = options.attributes & ~FileAttributes::NoBuffering;
        auto opened = os::file::open(path, native);
        if (!opened) { return std::unexpected(ToError(opened.error())); }
        File file;
        file.fileName_ = FileAdapters::SfPath(path);
        file.file_ = std::move(*opened);
        return file;
    }

    Result<File> File::open(std::wstring const & path, FileOpenOptions options)
    {
        return open(NativePath(path), options);
    }

    Result<File> File::open(wchar_t const * path, FileOpenOptions options)
    {
        if (!path) { return std::unexpected(ErrorCodeValue::InvalidArgument); }
        return open(std::wstring(path), options);
    }

    std::expected<fs::file_status, std::error_code> FileAdapters::FileStatus(fs::path const & path)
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

    static DateTime ToDateTime(opensf::os::file_timestamp time)
    {
        auto elapsed = time.time_since_epoch();
        auto seconds = std::chrono::floor<std::chrono::seconds>(elapsed);
        auto remainder = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed - seconds);
        return DateTime::FromUnixTime(seconds.count(), remainder.count());
    }

    Result<DateTime> File::last_write_time() const
    {
        return file_.last_write_time().transform(ToDateTime).transform_error(ToError);
    }

    ErrorCode File::GetLastWriteTime(std::wstring const & path, DateTime & lastWriteTime)
    {
        auto native = NativePath(path);
        auto status = FileAdapters::FileStatus(native);
        if (!status) { return ToError(status.error()); }

        std::error_code error;
        auto time = fs::last_write_time(native, error);
        if (error) { return ToError(error); }

        lastWriteTime = ToDateTime(os::to_system_time(time));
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

    Result<std::size_t> File::read(std::span<std::byte> buffer)
    {
        return file_.read(buffer).transform_error(ToReadError);
    }

    Result<std::size_t> File::write(std::span<std::byte const> buffer)
    {
        return file_.write(buffer).transform_error(ToError);
    }

    Result<void> File::read_exact(std::span<std::byte> buffer)
    {
        return file_.read_exact(buffer).transform_error(ToReadError);
    }

    Result<void> File::write_all(std::span<std::byte const> buffer)
    {
        return file_.write_all(buffer).transform_error(ToError);
    }

    Result<std::wstring> File::read_utf16(bool skipBom)
    {
        static_assert(sizeof(wchar_t) == 2);
        auto length = size();
        if (!length) { return std::unexpected(length.error()); }
        if (*length % sizeof(wchar_t) || (skipBom && !*length))
        {
            return std::unexpected(ErrorCode::FromWin32Error(opensf::win32::NoUnicodeTranslation));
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
        Result<Buffer> ReadContents(std::filesystem::path const & path, FileShare::Enum share, std::size_t limit)
        {
            auto file = File::open(path, {.share = share, .attributes = FileAttributes::SequentialScan});
            if (!file) { return std::unexpected(file.error()); }
            auto size = file->size();
            if (!size) { return std::unexpected(size.error()); }
            Buffer result;
            if (*size > limit || *size > result.max_size())
            {
                return std::unexpected(ErrorCode::FromWin32Error(opensf::win32::FileTooLarge));
            }
            result.resize(static_cast<std::size_t>(*size));
            auto read = file->read_exact(std::as_writable_bytes(std::span(result)));
            if (!read) { return std::unexpected(read.error()); }
            return result;
        }
    }

    Result<std::vector<std::byte>> File::read_file(std::filesystem::path const & path, FileShare::Enum share)
    {
        return ReadContents<std::vector<std::byte>>(path, share, SIZE_MAX);
    }

    Result<std::vector<std::byte>> File::read_file(std::wstring const & path, FileShare::Enum share)
    {
        return read_file(NativePath(path), share);
    }

    Result<std::string> File::read_text(std::wstring const & path, std::size_t limit)
    {
        return ReadContents<std::string>(NativePath(path), FileShare::Read, limit);
    }

    Result<void> File::write_file(std::filesystem::path const & path, std::span<std::byte const> data)
    {
        auto file = open(path, {FileMode::Create, FileAccess::Write});
        if (!file) { return std::unexpected(file.error()); }
        auto written = file->write_all(data);
        if (!written) { return written; }
        return file->close();
    }

    Result<void> File::write_file(std::wstring const & path, std::span<std::byte const> data)
    {
        return write_file(NativePath(path), data);
    }

    static FileAttributes::Enum ToAttributes(os::file_metadata const & info)
    {
        auto flags = info.extra_attributes;
        if (info.type == fs::file_type::directory) { flags |= FileAttributes::Directory; }
        if (info.symlink) { flags |= FileAttributes::ReparsePoint; }
        if (info.read_only) { flags |= FileAttributes::ReadOnly; }
        return flags ? static_cast<FileAttributes::Enum>(flags) : FileAttributes::Normal;
    }

    bool FileAdapters::ReadProperties(fs::directory_entry const & entry, FileProperties & data)
    {
        auto info = os::metadata(entry.path());
        if (!info) { return false; }
        data = {SfPath(entry.path().filename()), ToAttributes(*info), info->size,
            ToDateTime(info->created), ToDateTime(info->accessed), ToDateTime(info->modified)};
        return true;
    }

    ErrorCode File::GetAttributes(std::wstring const & path, FileAttributes::Enum & attributes)
    {
        attributes = static_cast<FileAttributes::Enum>(std::numeric_limits<std::uint32_t>::max());
        auto info = os::metadata(NativePath(path));
        if (!info) { return ToError(info.error()); }
        if (info->type != fs::file_type::regular && info->type != fs::file_type::directory)
        {
            return ErrorCode::FromWin32Error(opensf::win32::AccessDenied);
        }
        attributes = ToAttributes(*info);
        return ErrorCodeValue::Success;
    }

    ErrorCode File::SetAttributes(std::wstring const & path, FileAttributes::Enum attributes)
    {
        return ToError(os::set_file_attributes(NativePath(path), (attributes & FileAttributes::ReadOnly) != 0,
            attributes & ~FileAttributes::ReadOnly));
    }

    ErrorCode File::AllowAccessToAll(std::wstring const & path)
    {
        std::error_code error;
        fs::permissions(NativePath(path), fs::perms::all, error);
        return ToError(error);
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

    bool File::Delete(std::wstring const & path, NOTHROW, bool deleteReadonly)
    {
        auto error = os::unlink_file(NativePath(path), deleteReadonly);
        if (error) { os::set_last_error(FileAdapters::ToWin32Error(error)); }
        return !error;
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

    Result<std::uint64_t> File::size(std::wstring const & path)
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
        if (!file) { return file.error(); }
        return file->close().error_or(ErrorCodeValue::Success);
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

    temporary_file::temporary_file(std::wstring const & fileName)
        : file_(File::require(os::file::temporary(NativePath(fileName)).transform_error(ToError)))
    {
    }

    ErrorCode File::Copy(std::wstring const & source, std::wstring const & destination, bool overwrite)
    {
        return ToError(os::file::copy(NativePath(source), NativePath(destination), overwrite));
    }

    ErrorCode File::Replace(std::wstring const & original, std::wstring const & replacement,
        std::wstring const & backup, bool ignoreMergeErrors)
    {
        auto target = NativePath(original);
        auto source = NativePath(replacement);
        for (auto const * path : {&target, &source})
        {
            std::error_code error;
            auto status = fs::symlink_status(*path, error);
            if (error) { return ToError(error); }
            if (!fs::is_regular_file(status)) { return ErrorCode::FromWin32Error(opensf::win32::PathNotFound); }
        }
        return ToError(os::replace_file(target, source, NativePath(backup), ignoreMergeErrors));
    }

    std::error_code FileAdapters::RenamePath(fs::path const & source, fs::path const & destination,
        bool overwrite, fs::file_type type)
    {
        std::error_code error;
        auto status = fs::symlink_status(source, error);
        if (error) { return error; }
        if (status.type() != type) { return std::make_error_code(std::errc::no_such_file_or_directory); }
        if (source == destination) { return {}; }
        if (!overwrite) { return os::rename_no_replace(source, destination); }
        error = os::rename_replace(source, destination);
        if (type == fs::file_type::directory && (error == std::errc::directory_not_empty || error == std::errc::file_exists))
        {
            // Publish the new tree before removing the old one.
            error = os::exchange_paths(source, destination);
            if (!error) { fs::remove_all(source, error); }
        }
        return error;
    }

    ErrorCode File::Move(std::wstring const & source, std::wstring const & destination, bool throwIfFail)
    {
        auto error = FileAdapters::RenamePath(NativePath(source), NativePath(destination), true, fs::file_type::regular);
        if (throwIfFail && error)
        {
            THROW_FMT(os::windows_error_code(FileAdapters::ToWin32Error(error)),
                "Move failed from '{0}' to '{1}'", source, destination);
        }
        return ToError(error);
    }

    ErrorCode File::MoveTransacted(std::wstring const & source, std::wstring const & destination, bool overwrite)
    {
        auto target = NativePath(destination);
        FileAttributes::Enum attributes = FileAttributes::None;
        if (overwrite)
        {
            std::error_code error;
            auto status = fs::symlink_status(target, error);
            if (error && error != std::errc::no_such_file_or_directory) { return ToError(error); }
            if (fs::is_regular_file(status))
            {
                auto result = GetAttributes(destination, attributes);
                if (!result.IsSuccess()) { return result; }
            }
        }
        auto error = FileAdapters::RenamePath(NativePath(source), target, overwrite, fs::file_type::regular);
        if (error) { return ToError(error); }
        if (attributes & FileAttributes::ReadOnly) { return SetAttributes(destination, attributes); }
        return ErrorCodeValue::Success;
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
