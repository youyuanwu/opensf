#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>
#include "Common/DateTime.h"
#include "Common/Directory.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "Common/ScpFileTransfer.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.strings;
import opensf.os.environment;
import opensf.win32.errors;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;
    using Common::Directory;
    using Common::File;
    using Common::Path;
    using Common::StringUtility;
    namespace attributes = Common::FileAttributes;
    namespace fs = std::filesystem;

    struct TestDirectory
    {
        fs::path original = fs::current_path();
        fs::path root;

        TestDirectory()
        {
            char directory[] = "directory-XXXXXX";
            expect(::mkdtemp(directory) != nullptr) << fatal;
            root = original / directory;
        }

        ~TestDirectory()
        {
            std::error_code error;
            fs::current_path(original, error);
            expect(!error);
            fs::remove_all(root, error);
            expect(!error);
        }
    };

    const boost::ut::suite<"NativeDirectory"> tests = []
    {
        "NativeDirectory/LexicalPaths"_test = []
        {
            expect(Path::GetFullPath(L"/app.v1/file.xml") == L"/app.v1/file.xml");
            expect(Path::GetFullPath(L"/missing/../\u4e2d/./\U0001f30d//") == L"/\u4e2d/\U0001f30d");
            expect(Path::GetFullPath(L"/../../") == L"/");
            expect(Path::GetFullPath(L"//server/share/./dir/../file") == L"//server/share/file");
            expect(Path::GetFullPath(L"C:/dir/../file") == L"C:/file");
            expect(Path::GetFullPath(L".") == Directory::GetCurrentDirectory());
            expect(Path::NormalizePathSeparators(L"  //server///share//") == L"//server/share");
            expect(Path::Combine(L"parent", L"/child") == L"parent//child");
        };

        "NativeDirectory/ExtensionsStayInFilename"_test = []
        {
            std::wstring package = L"/store.v1/package";
            expect(Path::GetExtension(package).empty());
            Path::AddSfpkgExtension(package);
            expect(package == L"/store.v1/package.sfpkg");
            std::string key = "C:\\keys.v2\\client";
            Path::ChangeExtension(key, "pem");
            expect(key == "C:\\keys.v2\\client.pem");
            expect(Path::GetFileNameWithoutExtension(key) == "client");
            expect(Path::GetFileName(L"file:package.xml") == L"package.xml");
            expect(Path::GetExtension(L".hidden") == L".hidden");
        };

        "NativeDirectory/RegularFilePaths"_test = []
        {
            TestDirectory test;
            auto file = test.root / "\xe4\xb8\xad";
            std::ofstream(file) << "content";
            fs::create_symlink(file, test.root / "alias");
            expect(Path::IsRegularFile(file.native()));
            expect(Path::IsRegularFile(StringUtility::Utf8ToUtf16(file.native())));
            expect(Path::IsRegularFile((test.root / "alias").native()));
            expect(!Path::IsRegularFile(test.root.native()));
            fs::remove(file);
            expect(!Path::IsRegularFile((test.root / "alias").native()));
        };

        "NativeDirectory/ConfiguredTempPath"_test = []
        {
            auto previous = opensf::os::getenv("TMPDIR");
            auto configured = "/tmp/" + std::string(1100, 'a') + "/\xe4\xb8\xad";
            expect(!opensf::os::setenv("TMPDIR", configured)) << fatal;
            std::wstring path;
            auto result = Path::GetTempPath(path);
            auto restore = previous ? opensf::os::setenv("TMPDIR", *previous) : opensf::os::unsetenv("TMPDIR");
            expect(!restore) << fatal;
            expect(result.IsSuccess());
            expect(path == StringUtility::Utf8ToUtf16(configured) + L"/");
        };

        "NativeDirectory/DescriptorOwnership"_test = []
        {
            TestDirectory test;
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            auto owner = File::require(File::open(root + L"/first", {Common::FileMode::CreateNew, Common::FileAccess::ReadWrite}));
            expect(owner.write_all(std::as_bytes(std::span("abc", 3))).has_value()) << fatal;
            File borrowed(owner.GetHandle());
            expect(borrowed.close().has_value() && !borrowed.IsValid());
            expect(owner.size() == 3);

            auto other = File::require(File::open(root + L"/second", {Common::FileMode::CreateNew}));
            other = std::move(owner);
            expect(!owner.IsValid() && other.size() == 3);
            expect(File::open(root + L"/second").has_value()) << fatal;
            File moved(std::move(other));
            expect(!other.IsValid() && moved.size() == 3);
            expect(File::Delete2(root + L"/first").IsSuccess()) << fatal;
            std::byte byte[1]{};
            expect(moved.seek(0, Common::SeekOrigin::Begin) == 0 && moved.read(byte) == 1 && byte[0] == std::byte{'a'});
        };

        "NativeDirectory/ExactAndPartialTransfers"_test = []
        {
            TestDirectory test;
            auto path = test.root / "data";
            std::vector<std::byte> data{std::byte{'a'}, std::byte{}, std::byte{'b'}};
            expect(File::write_file(path, data).has_value()) << fatal;
            expect(File::read_file(path) == data);
            auto name = StringUtility::Utf8ToUtf16(path.native());
            expect(File::read_text(name, 3) == std::string("a\0b", 3));
            auto limited = File::read_text(name, 2);
            expect(!limited && limited.error() == std::errc::file_too_large);

            auto file = File::open(path);
            expect(file.has_value()) << fatal;
            std::byte buffer[4]{};
            expect(file->read(buffer) == 3 && file->read(buffer) == 0);
            expect(file->seek(0, Common::SeekOrigin::Begin) == 0) << fatal;
            auto shortRead = file->read_exact(buffer);
            expect(!shortRead && shortRead.error() == std::errc::io_error);
            expect(file->read_exact({}).has_value());
            expect(file->close().has_value());
            expect(!file->read(buffer) && !file->write_all(data));
            expect(File::write_file(name, {}).has_value()) << fatal;
            expect(File::read_file(name) == std::vector<std::byte>{});
        };

        "NativeDirectory/ResizeAndUtf16"_test = []
        {
            TestDirectory test;
            auto path = test.root / "data";
            expect(File::size(StringUtility::Utf8ToUtf16(path.native())) == 0u);
            auto file = File::open(path, {Common::FileMode::Create, Common::FileAccess::ReadWrite});
            expect(file.has_value()) << fatal;
            std::wstring text = L"\ufeff\u03a9B";
            expect(file->write_all(std::as_bytes(std::span(text))).has_value()) << fatal;
            expect(file->resize(4).has_value() && file->size() == 4u);
            expect(file->seek(0, Common::SeekOrigin::Current) == 6u);
            expect(file->seek(0, Common::SeekOrigin::Begin) == 0u) << fatal;
            expect(file->read_utf16(true) == L"\u03a9");
            expect(file->resize(3).has_value()) << fatal;
            auto malformed = file->read_utf16(false);
            expect(!malformed && malformed.error() == std::errc::illegal_byte_sequence);
        };

        "NativeDirectory/ExportedHandleOutlivesFile"_test = []
        {
            TestDirectory test;
            std::ofstream(test.root / "data") << "abc";
            auto path = StringUtility::Utf8ToUtf16((test.root / "data").native());
            int fd;
            {
                auto file = File::open(path, {.share = Common::FileShare::Read});
                expect(file.has_value()) << fatal;
                fd = File::require(file->duplicate_handle());
                expect(fd != file->GetHandle());
            }
            expect(fcntl(fd, F_GETFD) == FD_CLOEXEC);
            char value{};
            expect(read(fd, &value, 1) == 1 && value == 'a');
            expect(close(fd) == 0);
        };

        "NativeDirectory/FailedOpenPreservesContents"_test = []
        {
            TestDirectory test;
            std::ofstream(test.root / "data") << "abc";
            auto path = StringUtility::Utf8ToUtf16((test.root / "data").native());
            auto owner = File::open(path);
            expect(owner.has_value()) << fatal;
            auto writer = File::open(path, {Common::FileMode::Create, Common::FileAccess::Write});
            expect(File::ToError(writer).IsWin32Error(opensf::win32::SharingViolation));
            expect(!writer && owner->size() == 3);
            owner->close();
            auto reader = File::open(path, {Common::FileMode::Truncate, Common::FileAccess::Read});
            expect(reader.has_value()) << fatal;
            expect(reader->size() == 0 && !reader->write(std::as_bytes(std::span("x", 1))));
        };

        "NativeDirectory/TemporaryFileKeepsReplacement"_test = []
        {
            TestDirectory test;
            auto path = StringUtility::Utf8ToUtf16((test.root / "tmp").native());
            {
                Common::temporary_file temporary(path);
                fs::rename(test.root / "tmp", test.root / "moved");
                std::ofstream(test.root / "tmp") << "replacement";
            }
            expect(File::Exists(path));
        };

        "NativeDirectory/ScpRejectsLocalCopy"_test = []
        {
            TestDirectory test;
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            std::ofstream(test.root / "source") << "data";
            auto result = Common::ScpFileTransfer::Copy(root + L"/source", root + L"/target", L"", L"");
            expect(result.IsError(Common::ErrorCodeValue::OperationFailed));
            expect(!fs::exists(test.root / "target"));
        };

        "NativeDirectory/CopyProtectsExistingFiles"_test = []
        {
            TestDirectory test;
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            auto source = root + L"/source";
            auto target = root + L"/target";
            std::ofstream(test.root / "source") << std::string(40000, 'x');
            std::ofstream(test.root / "target") << "old";
            fs::create_hard_link(test.root / "source", test.root / "alias");

            expect(File::Copy(source, target).IsWin32Error(opensf::win32::AlreadyExists));
            expect(File::Copy(source, root + L"/alias", true).IsWin32Error(opensf::win32::AlreadyExists));
            expect(fs::file_size(test.root / "source") == 40000u);
            auto locked = File::open(target);
            expect(locked.has_value()) << fatal;
            expect(File::Copy(source, target, true).IsWin32Error(opensf::win32::SharingViolation));
            locked->close();
            std::string contents;
            std::ifstream(test.root / "target") >> contents;
            expect(contents == "old");

            fs::permissions(test.root / "source", fs::perms::owner_read | fs::perms::owner_exec);
            expect(File::Copy(source, target, true).IsSuccess()) << fatal;
            std::ifstream(test.root / "target") >> contents;
            expect(contents == std::string(40000, 'x'));
            expect(fs::status(test.root / "target").permissions() == (fs::perms::owner_read | fs::perms::owner_exec));
        };

        "NativeDirectory/MoveFailurePreservesTarget"_test = []
        {
            TestDirectory test;
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            auto source = root + L"/source";
            auto target = root + L"/target";
            std::ofstream(test.root / "source") << "new";
            std::ofstream(test.root / "target") << "old";
            expect(File::MoveTransacted(root + L"/missing", target, true).IsWin32Error(opensf::win32::PathNotFound));
            expect(File::MoveTransacted(source, target, false).IsWin32Error(opensf::win32::AlreadyExists));
            std::string contents;
            std::ifstream(test.root / "target") >> contents;
            expect(contents == "old");
            fs::create_symlink("missing", test.root / "link");
            expect(File::MoveTransacted(source, root + L"/link", false).IsWin32Error(opensf::win32::AlreadyExists));
            expect(fs::is_symlink(test.root / "link") && File::Exists(source));
        };

        "NativeDirectory/CopyAndRenameTree"_test = []
        {
            TestDirectory test;
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            auto source = root + L"/source";
            auto target = root + L"/target";
            fs::create_directories(test.root / "source/sub");
            fs::create_directory(test.root / "target");
            std::ofstream(test.root / "source/sub/item") << "new";
            std::ofstream(test.root / "source/item.ReaderLock") << "lock";
            std::ofstream(test.root / "target/old") << "old";
            expect(Directory::Copy(source, source + L"/sub/nested", true).IsError(Common::ErrorCodeValue::InvalidDirectory));
            expect(!Directory::Exists(source + L"/sub/nested"));
            expect(Directory::Copy(source, target, false).IsSuccess()) << fatal;
            expect(File::Exists(target + L"/sub/item") && !File::Exists(target + L"/item.ReaderLock"));
            expect(Directory::Rename(source, target, false).IsWin32Error(opensf::win32::AlreadyExists));
            expect(!Directory::Rename(root + L"/missing", target, true).IsSuccess());
            expect(File::Exists(target + L"/old"));
            expect(Directory::Rename(source, target, true).IsSuccess()) << fatal;
            expect(!Directory::Exists(source) && !File::Exists(target + L"/old"));
            expect(File::Exists(target + L"/sub/item"));
        };

        "NativeDirectory/RemoveOnlyRequestedEntries"_test = []
        {
            TestDirectory test;
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            fs::create_directory(test.root / "tree");
            fs::create_directory(test.root / "outside");
            std::ofstream(test.root / "outside/item") << "keep";
            fs::create_directory_symlink("../outside", test.root / "tree/link");
            expect(Directory::Delete(root + L"/tree", false).IsWin32Error(opensf::win32::DirNotEmpty));
            expect(fs::is_symlink(test.root / "tree/link"));
            expect(Directory::Delete(root + L"/tree", true).IsSuccess());
            expect(!Directory::Delete(root + L"/outside/item", true).IsSuccess());
            expect(File::Exists(root + L"/outside/item"));
            expect(File::Delete2(root + L"/outside/item").IsSuccess());
            expect(!File::Delete2(root + L"/outside").IsSuccess());
            expect(Directory::Delete(root + L"/outside", false).IsSuccess());
        };

        "NativeDirectory/UnicodeCurrentPath"_test = []
        {
            TestDirectory test;
            auto nested = StringUtility::Utf8ToUtf16(test.root.filename().native()) + L"\\\u4e2d\\\U0001f30d\\";
            Directory::Create(nested);
            expect(Directory::Create2(nested).IsSuccess()) << fatal;
            Directory::SetCurrentDirectory(nested);
            expect(Directory::GetCurrentDirectory() == StringUtility::Utf8ToUtf16(fs::current_path().native()));
            expect(Directory::Exists(L"/"));
            expect(!Directory::Exists(L""));
            expect(Directory::Create2(L"").IsError(Common::ErrorCodeValue::InvalidDirectory));
        };

        "NativeDirectory/SearchAndLinks"_test = []
        {
            TestDirectory test;
            auto const & root = test.root;
            fs::create_directory(root / "sub");
            std::ofstream(root / "sub" / "a.txt") << "data";
            fs::create_directory_symlink("sub", root / "link");
            fs::create_symlink("sub/a.txt", root / "b.txt");
            auto path = StringUtility::Utf8ToUtf16(root.native());
            expect(!Directory::IsSymbolicLink(path + L"/sub"));
            expect(Directory::IsSymbolicLink(path + L"/link/"));
            expect(Directory::Exists(path + L"/link"));
            expect(!Directory::Exists(path + L"/b.txt"));
            expect(Directory::Create2(path + L"/sub/a.txt").IsWin32Error(opensf::win32::AlreadyExists));
            bool exists = true;
            expect(Directory::Exists(path + L"/missing", exists).IsWin32Error(opensf::win32::PathNotFound));
            expect(!exists);
            auto files = Directory::Find(path, L"?.txt", 0, true);
            expect(files.size() == 1u && files.front() == path + L"/sub/a.txt");
            auto search = File::Search(path + L"\\*.txt");
            expect(search.MoveNext().IsSuccess()) << fatal;
            expect(search.GetCurrentPath() == L"b.txt");
            expect(search.GetCurrentAttributes() == attributes::ReparsePoint);
            expect(search.GetCurrent().size == 4u);
            expect(search.MoveNext().IsWin32Error(opensf::win32::NoMoreFiles));
            expect(File::Search(path + L"/*.bin").MoveNext().IsWin32Error(opensf::win32::FileNotFound));
        };

        "NativeDirectory/PortableFileProperties"_test = []
        {
            TestDirectory test;
            auto path = test.root / "\xe4\xb8\xad.dat";
            std::ofstream(path) << "x";
            constexpr std::uint64_t length = (std::uint64_t{1} << 32) + 7;
            fs::resize_file(path, length);
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            auto name = root + L"/\u4e2d.dat";
            Common::DateTime modified;
            expect(File::GetLastWriteTime(name, modified).IsSuccess()) << fatal;
            auto files = Directory::FindWithFileProperties(root, L"*.dat", 1, false);
            expect(files.size() == 1u && files.contains(name)) << fatal;
            auto const & properties = files.at(name);
            expect(properties.name == L"\u4e2d.dat" && properties.size == length);
            expect(properties.lastWriteTime == modified);
            expect(properties.creationTime.IsValid() && properties.lastAccessTime.IsValid());

            auto search = File::Search(root + L"/*.dat");
            expect(search.MoveNext().IsSuccess()) << fatal;
            fs::remove(path);
            expect(search.GetCurrent().size == length && search.GetCurrent().lastWriteTime == modified);
        };

        "NativeDirectory/FileAttributes"_test = []
        {
            TestDirectory test;
            auto file = test.root / "file";
            std::ofstream(file) << "data";
            fs::create_symlink("file", test.root / "link");
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            auto path = root + L"\\file";
            auto link = root + L"/link";
            expect(File::Exists(link) && !File::Exists(root));
            attributes::Enum value;
            expect(File::GetAttributes(root, value).IsSuccess() && value == attributes::Directory);
            expect(File::GetAttributes(path, value).IsSuccess() && value == attributes::Normal);
            expect(File::GetAttributes(link, value).IsSuccess() && value == attributes::ReparsePoint);

            using fs::perms;
            auto retained = perms::owner_read | perms::owner_exec | perms::group_read;
            fs::permissions(file, retained | perms::owner_write | perms::group_write | perms::others_write);
            expect(File::SetAttributes(link, attributes::ReadOnly).IsSuccess()) << fatal;
            expect(fs::status(file).permissions() == retained);
            expect(File::GetAttributes(link, value).IsSuccess() && value == (attributes::ReparsePoint | attributes::ReadOnly));
            auto search = File::Search(root + L"/file");
            expect(search.MoveNext().IsSuccess() && search.GetCurrentAttributes() == attributes::ReadOnly);
            expect(File::RemoveReadOnlyAttribute(path).IsSuccess()) << fatal;
            expect(fs::status(file).permissions() == (retained | perms::owner_write));
            fs::remove(file);
            expect(!File::Exists(link));
            expect(File::GetAttributes(link, value).IsWin32Error(opensf::win32::PathNotFound));
        };

        "NativeDirectory/LastWriteTime"_test = []
        {
            TestDirectory test;
            auto file = test.root / "time";
            std::ofstream(file) << "data";
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            auto path = root + L"/time";
            namespace chrono = std::chrono;
            auto timestamp = chrono::sys_seconds{chrono::seconds{-1}} + chrono::nanoseconds{123456789};
            fs::last_write_time(file, chrono::file_clock::from_sys(timestamp));
            fs::last_write_time(test.root, chrono::file_clock::from_sys(timestamp + chrono::seconds{2}));
            Common::DateTime result;
            expect(File::GetLastWriteTime(path, result).IsSuccess()) << fatal;
            expect(result == Common::DateTime::FromUnixTime(-1, 123456789));
            expect(Directory::GetLastWriteTime(root, result).IsSuccess()) << fatal;
            expect(result == Common::DateTime::FromUnixTime(1, 123456789));
            fs::remove(file);
            expect(File::GetLastWriteTime(path, result).IsWin32Error(opensf::win32::PathNotFound));
            expect(result == Common::DateTime::FromUnixTime(1, 123456789));
        };

        "NativeDirectory/OverwriteReadOnlyFile"_test = []
        {
            TestDirectory test;
            std::ofstream(test.root / "source") << "new";
            std::ofstream(test.root / "target") << "old";
            fs::permissions(test.root / "target", fs::perms::owner_read);
            auto root = StringUtility::Utf8ToUtf16(test.root.native());
            expect(File::MoveTransacted(root + L"/source", root + L"/target", true).IsSuccess()) << fatal;
            std::string contents;
            std::ifstream(test.root / "target") >> contents;
            expect(contents == "new");
            expect((fs::status(test.root / "target").permissions() & fs::perms::owner_write) == fs::perms::none);
        };
    };
}
