#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "OsFileFixture.h"

import std;
import boost.ut;
import opensf.os;

namespace os = opensf::os;
namespace fs = std::filesystem;

int main()
{
    using namespace boost::ut;
    using opensf::tests::file_fixture;

    "NativePathsPreserveBackslashesWithoutChangingPortableDefaults"_test = []
    {
        fs::path name = R"(dir/file\name)";
        expect(os::native_path(name) == "dir/file/name");
        expect(os::native_path(name, os::path_format::native) == name);
    };

    "DriveLetterVolumeFlushIsUnsupported"_test = []
    {
        expect(os::flush_volume(L'C') == std::errc::operation_not_supported);
    };

    "FileAccessDiagnostics"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "data";
        auto diagnostics = os::file_access_diagnostics(test.path);
        expect(diagnostics.contains("fsuid=") && diagnostics.contains("fsgid="));
    };

    "DirectoryCreationAppliesModeBeforeUmask"_test = []
    {
        file_fixture test;
        auto mask = ::umask(0021);
        auto error = os::create_directory(test.path, fs::perms::all & ~fs::perms::others_write);
        ::umask(mask);
        expect(!error) << fatal;
        struct stat info{};
        expect(::stat(test.path.c_str(), &info) == 0 && (info.st_mode & 0777) == 0754);
    };

    "FileOpenWithPermissions"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {.access = os::file_access::write,
            .creation = os::file_creation::create_new, .permissions = fs::perms::owner_read | fs::perms::owner_write});
        expect(file.has_value()) << fatal;
        auto fd = static_cast<int>(file->native_handle());
        expect((::fcntl(fd, F_GETFL) & O_ACCMODE) == O_WRONLY);
        struct stat info{};
        expect(::fstat(fd, &info) == 0) << fatal;
        expect((info.st_mode & 0777) == 0600);
    };

    "FileChmod"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "a";
        expect(::chmod(test.path.c_str(), 0750) == 0) << fatal;
        expect(!os::set_file_attributes(test.path, true, 0)) << fatal;
        struct stat info{};
        expect(::stat(test.path.c_str(), &info) == 0 && (info.st_mode & 0777) == 0550);
        expect(!os::set_file_attributes(test.path, false, 0)) << fatal;
        expect(::stat(test.path.c_str(), &info) == 0 && (info.st_mode & 0777) == 0750);
        auto file = os::file::open(test.path);
        expect(file.has_value()) << fatal;
        std::byte value[1]{};
        expect(file->read_exact(value).has_value() && value[0] == std::byte{'a'});
    };

    "CopyPreservesPermissions"_test = []
    {
        file_fixture test;
        auto target = test.directory / "other";
        std::ofstream(test.path) << "data";
        expect(::chmod(test.path.c_str(), 0500) == 0) << fatal;
        expect(!os::file::copy(test.path, target, false)) << fatal;
        struct stat info{};
        expect(::stat(target.c_str(), &info) == 0 && (info.st_mode & 0777) == 0500);
    };

    "DuplicateDescriptorOutlivesFile"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "abc";
        int fd;
        {
            auto file = os::file::open(test.path);
            expect(file.has_value()) << fatal;
            auto duplicate = file->duplicate_handle();
            expect(duplicate.has_value()) << fatal;
            fd = static_cast<int>(*duplicate);
            expect(fd != file->native_handle());
        }
        expect(::fcntl(fd, F_GETFD) == FD_CLOEXEC);
        char value{};
        expect(::read(fd, &value, 1) == 1 && value == 'a');
        expect(::close(fd) == 0);
    };

    "CloseFailureDetachesDescriptor"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {os::file_access::write, os::file_creation::create_new});
        expect(file.has_value()) << fatal;
        expect(::close(static_cast<int>(file->native_handle())) == 0) << fatal;
        auto closed = file->close();
        expect(!closed && closed.error() == std::errc::bad_file_descriptor);
        expect(!file->is_open() && file->close().has_value());
    };

    "BlockAllocationPreservesLogicalSize"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {.access = os::file_access::read_write,
            .creation = os::file_creation::create_new, .permissions = fs::perms::owner_all, .write_through = true});
        expect(file.has_value()) << fatal;
        auto fd = static_cast<int>(file->native_handle());
        expect((::fcntl(fd, F_GETFL) & O_SYNC) == O_SYNC);
        expect(::fcntl(fd, F_GETFD) == FD_CLOEXEC);
        auto invalid = os::query_extents(*file, std::numeric_limits<std::int64_t>::max(), 1);
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
        expect(os::punch_hole(*file, 0, 0) == std::errc::invalid_argument);

        auto page = os::page_size();
        auto error = os::preallocate(*file, 2 * page);
        if (error == std::errc::operation_not_supported) { return; }
        expect(!error && file->size() == 0u) << fatal;
        std::vector<std::byte> data(2 * page, std::byte{42});
        expect(file->write_all(data).has_value()) << fatal;
        error = os::punch_hole(*file, 0, page);
        if (error == std::errc::operation_not_supported) { return; }
        expect(!error && file->size() == data.size()) << fatal;
        expect(file->seek(0, std::ios::beg) == 0u && file->read_exact(data).has_value()) << fatal;
        expect(data.front() == std::byte{} && data[page - 1] == std::byte{} && data[page] == std::byte{42});
    };

    "DirectFileTransfers"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "data";
        auto file = os::file::open(test.path, {.access = os::file_access::read_write, .direct_io = true,
            .write_through = true});
        if (!file && (file.error() == std::errc::invalid_argument || file.error() == std::errc::operation_not_supported))
        {
            return; // Some filesystems do not support O_DIRECT.
        }
        expect(file.has_value()) << fatal;
        auto flags = ::fcntl(static_cast<int>(file->native_handle()), F_GETFL);
        expect((flags & (O_DIRECT | O_SYNC)) == (O_DIRECT | O_SYNC));
        alignas(4096) std::array<std::byte, 4096> data{};
        auto invalid = file->read(std::span(data).subspan(1));
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
        auto unaligned = file->write_at(1, data);
        expect(!unaligned && unaligned.error() == std::errc::invalid_argument);
        data.back() = std::byte{42};
        expect(file->write_all(data).has_value()) << fatal;
        expect(file->seek(0, std::ios::beg) == 0u) << fatal;
        data.fill(std::byte{});
        expect(file->read_exact(data).has_value() && data.back() == std::byte{42});
    };
}
