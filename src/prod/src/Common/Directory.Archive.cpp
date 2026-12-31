#include "Common/Directory.h"
#include "Common/File.h"
#include "Common/FileAdapters.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include <zip.h>

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.file;

namespace Common
{
    namespace
    {
        namespace fs = std::filesystem;
        namespace os = opensf::os;
        using FileAdapters::NativePath;
        using FileAdapters::ToError;
        using Archive = std::unique_ptr<zip_t, decltype(&zip_discard)>;

        std::string Utf8(std::u8string const & text)
        {
            return {reinterpret_cast<char const *>(text.data()), text.size()};
        }

        ErrorCode ZipError(zip_error_t * error)
        {
            return ErrorCode(ErrorCodeValue::OperationFailed, StringUtility::Utf8ToUtf16(zip_error_strerror(error)));
        }

        Result<Archive> OpenArchive(fs::path const & path, int flags)
        {
            int code;
            Archive archive(zip_open(Utf8(path.u8string()).c_str(), flags, &code), zip_discard);
            if (archive) { return archive; }

            zip_error_t error;
            zip_error_init_with_code(&error, code);
            auto result = ZipError(&error);
            zip_error_fini(&error);
            return std::unexpected(std::move(result));
        }

        ErrorCode AddEntry(zip_t * archive, fs::path const & root, fs::directory_entry const & entry)
        {
            std::error_code ec;
            auto type = entry.symlink_status(ec).type();
            if (ec) { return ToError(ec); }
            auto name = Utf8(entry.path().lexically_relative(root).generic_u8string());
            if (name.find_first_of("\\:") != std::string::npos) { return ErrorCodeValue::InvalidArgument; }

            if (type == fs::file_type::directory)
            {
                auto time = entry.last_write_time(ec);
                if (ec) { return ToError(ec); }
                auto mtime = std::chrono::system_clock::to_time_t(
                    std::chrono::time_point_cast<std::chrono::system_clock::duration>(os::to_system_time(time)));
                auto index = zip_dir_add(archive, name.c_str(), ZIP_FL_ENC_UTF_8);
                if (index < 0 || zip_file_set_mtime(archive, index, mtime, 0) < 0)
                {
                    return ZipError(zip_get_error(archive));
                }
            }
            else if (type == fs::file_type::regular)
            {
                // libzip streams the source at zip_close and takes its mtime from the file.
                auto source = zip_source_file(archive, Utf8(entry.path().u8string()).c_str(), 0, ZIP_LENGTH_TO_END);
                if (!source) { return ZipError(zip_get_error(archive)); }
                auto index = zip_file_add(archive, name.c_str(), source, ZIP_FL_ENC_UTF_8);
                if (index < 0)
                {
                    zip_source_free(source);
                    return ZipError(zip_get_error(archive));
                }
                if (zip_set_file_compression(archive, index, ZIP_CM_DEFLATE, 1) < 0)
                {
                    return ZipError(zip_get_error(archive));
                }
            }
            else { return ErrorCodeValue::InvalidArgument; }
            return ErrorCodeValue::Success;
        }

        ErrorCode WriteArchive(fs::path const & source, fs::path const & destination)
        {
            if (source.empty() || destination.empty()) { return ErrorCodeValue::InvalidArgument; }
            std::error_code ec;
            auto root = fs::canonical(source, ec);
            if (ec) { return ToError(ec); }
            fs::recursive_directory_iterator it(root, ec);
            if (ec) { return ToError(ec); }
            auto archive = OpenArchive(destination, ZIP_CREATE | ZIP_TRUNCATE);
            if (!archive) { return archive.error(); }
            auto handle = archive->get();
            if (zip_set_archive_flag(handle, ZIP_AFL_CREATE_OR_KEEP_FILE_FOR_EMPTY_ARCHIVE, 1) < 0)
            {
                return ZipError(zip_get_error(handle));
            }
            auto output = fs::weakly_canonical(destination, ec);
            if (ec) { return ToError(ec); }
            for (; it != fs::recursive_directory_iterator(); it.increment(ec))
            {
                if (it->path() == output) { continue; }
                auto error = AddEntry(handle, root, *it);
                if (!error.IsSuccess()) { return error; }
            }
            if (ec) { return ToError(ec); }
            if (zip_close(handle) < 0) { return ZipError(zip_get_error(handle)); }
            archive->release();
            return ErrorCodeValue::Success;
        }

        ErrorCode SetTime(fs::path const & path, std::time_t mtime)
        {
            auto time = std::chrono::system_clock::from_time_t(mtime);
            std::error_code ec;
            fs::last_write_time(path, os::to_file_time(
                std::chrono::time_point_cast<os::file_timestamp::duration>(time)), ec);
            return ToError(ec);
        }

        ErrorCode CopyEntry(zip_file_t * input, File & output)
        {
            std::array<std::byte, 64 * 1024> buffer;
            for (;;)
            {
                auto count = zip_fread(input, buffer.data(), buffer.size());
                if (count < 0) { return ZipError(zip_file_get_error(input)); }
                if (count == 0) { return ErrorCodeValue::Success; }
                auto written = output.write_all(std::span(buffer).first(count));
                if (!written) { return written.error(); }
            }
        }

        ErrorCode ExtractFile(zip_t * archive, zip_uint64_t index, fs::path const & path, std::time_t mtime)
        {
            std::unique_ptr<zip_file_t, decltype(&zip_fclose)> input(zip_fopen_index(archive, index, 0), zip_fclose);
            if (!input) { return ZipError(zip_get_error(archive)); }

            auto temp = NativePath(File::GetTempFileNameW(FileAdapters::SfPath(path.parent_path())));
            auto output = File::open(temp, {FileMode::CreateNew, FileAccess::Write});
            if (!output) { return output.error(); }
            auto error = CopyEntry(input.get(), *output);
            auto closed = output->close();
            if (error.IsSuccess() && !closed) { error = closed.error(); }
            if (error.IsSuccess()) { error = SetTime(temp, mtime); }
            if (error.IsSuccess()) { error = ToError(os::rename_replace(temp, path)); }
            if (!error.IsSuccess()) { os::unlink_file(temp, false); }
            return error;
        }

        Result<fs::path> EntryPath(fs::path const & destination, std::string name)
        {
            std::replace(name.begin(), name.end(), '\\', '/');
            if (name.empty() || name.front() == '/' || name.contains(':'))
            {
                return std::unexpected(ErrorCodeValue::InvalidArgument);
            }
            fs::path relative(std::u8string(name.begin(), name.end()));
            if (relative.filename() == "." || std::ranges::find(relative, fs::path("..")) != relative.end())
            {
                return std::unexpected(ErrorCodeValue::InvalidArgument);
            }

            auto path = destination;
            for (auto const & part : relative.parent_path())
            {
                if (part == ".") { continue; }
                path /= part;
                std::error_code ec;
                if (fs::create_directory(path, ec)) { continue; }
                if (ec) { return std::unexpected(ToError(ec)); }
                // Existing directories can be symlinks or Windows junctions.
                auto info = os::metadata(path);
                if (!info) { return std::unexpected(ToError(info.error())); }
                if (info->symlink) { return std::unexpected(ErrorCodeValue::InvalidDirectory); }
            }
            return path / relative.filename();
        }

        ErrorCode ReadArchive(fs::path const & source, fs::path const & destination)
        {
            auto archive = OpenArchive(source, ZIP_RDONLY);
            if (!archive) { return archive.error(); }
            auto handle = archive->get();
            auto count = zip_get_num_entries(handle, 0);
            if (count < 0) { return ZipError(zip_get_error(handle)); }

            std::error_code ec;
            fs::create_directories(destination, ec);
            if (ec) { return ToError(ec); }
            std::map<fs::path, std::time_t> directories;
            for (zip_int64_t i = 0; i < count; ++i)
            {
                zip_stat_t info;
                if (zip_stat_index(handle, i, 0, &info) < 0) { return ZipError(zip_get_error(handle)); }
                auto path = EntryPath(destination, info.name);
                if (!path) { return path.error(); }
                if (!path->has_filename())
                {
                    directories[path->parent_path()] = info.mtime;
                    continue;
                }
                auto error = ExtractFile(handle, i, *path, info.mtime);
                if (!error.IsSuccess()) { return error; }
            }
            // Creating children changes their parent's modification time.
            for (auto const & [path, time] : directories)
            {
                auto error = SetTime(path, time);
                if (!error.IsSuccess()) { return error; }
            }
            return ErrorCodeValue::Success;
        }

        ErrorCode ArchiveResult(ErrorCode error, unsigned int resource, std::wstring const & src, std::wstring const & dest)
        {
            if (error.IsSuccess()) { return error; }
            auto message = wformatString(StringResource::Get(resource), src, dest);
            message.append(L": ").append(error.Message.empty() ? error.ErrorCodeValueToString() : error.Message);
            Trace.WriteWarning(StringLiteral("Directory"), "{0}", message);
            return ErrorCode(ErrorCodeValue::OperationFailed, std::move(message));
        }
    }

    ErrorCode Directory::CreateArchive(std::wstring const & src, std::wstring const & dest)
    {
        return ArchiveResult(WriteArchive(NativePath(src), NativePath(dest)), IDS_COMMON_Zip_Failed, src, dest);
    }

    ErrorCode Directory::ExtractArchive(std::wstring const & src, std::wstring const & dest)
    {
        return ArchiveResult(ReadArchive(NativePath(src), NativePath(dest)), IDS_COMMON_Unzip_Failed, src, dest);
    }
}
