#include <fcntl.h>
#include <sys/stat.h>
#include <ktl.h>

import std;

namespace fs = std::filesystem;
using Volume = KVolumeNamespace;

static void CheckPaths()
{
    std::wstring directory, filename;
    KInvariant(ktl::status::succeeded(Volume::CreateFullyQualifiedName(L"/", L"file", filename)));
    KInvariant(filename == L"/file");
    KInvariant(ktl::status::succeeded(Volume::CreateFullyQualifiedName(L"/dir/", L"name", filename)));
    KInvariant(filename == L"/dir/name");
    KInvariant(ktl::status::succeeded(Volume::SplitObjectPathInPathAndFilename(filename, directory, filename)));
    KInvariant(directory == L"/dir/" && filename == L"name");
    KInvariant(ktl::status::succeeded(Volume::SplitObjectPathInPathAndFilename(L"/", directory, filename)));
    KInvariant(directory == L"/" && filename.empty());
    KInvariant(Volume::SplitObjectPathInPathAndFilename(std::wstring_view(L"file"), directory, filename)
        == STATUS_INVALID_PARAMETER);
    KInvariant(directory.empty() && filename.empty());
    std::wstring path = L"/dir/file";
    KInvariant(ktl::status::succeeded(Volume::SplitAndNormalizeObjectPath(path, directory, filename)));
    KInvariant(directory.empty() && filename == path);
    path = LR"(dir/file\name)";
    KInvariant(ktl::status::succeeded(Volume::SplitAndNormalizeObjectPath(path, path, filename)));
    KInvariant(path == L"/dir" && filename == LR"(/file\name)");
    KInvariant(ktl::status::succeeded(Volume::SplitObjectPathInPathAndFilename(filename, directory, filename)));
    KInvariant(directory == L"/" && filename == LR"(file\name)");
}

static void CheckFiles(KAllocator& allocator)
{
    char temporary[] = "ktl-volume-XXXXXX";
    KInvariant(mkdtemp(temporary));
    fs::path root(temporary);
    KFinally([&] { fs::remove_all(root); });
    auto dir = root / "dir";
    auto file = root / "file\\name-\xf0\x9f\x8c\x8d";
    auto other = root / "other";
    auto path = Utf8To16(root.native());
    auto child = Utf8To16(dir.native());
    KSynchronizer sync;
    KInvariant(Volume::CreateDirectory(child, allocator, sync) == STATUS_PENDING);
    child.clear();
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS && fs::is_directory(dir));
    KInvariant(ktl::SyncAwait(Volume::CreateDirectoryAsync(Utf8To16(dir.native()), allocator))
        == STATUS_OBJECT_NAME_COLLISION);
    std::ofstream(file) << "data";
    fs::create_directory_symlink("dir", root / "link");
    fs::create_symlink("missing", root / "dangling");
    Volume::NameArray names;
    KInvariant(Volume::QueryFiles(path, names, allocator, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS);
    KInvariant(names.size() == 1 && names[0] == L"file\\name-\U0001f30d");
    KInvariant(ktl::SyncAwait(Volume::QueryDirectoriesAsync(path, names, allocator)) == STATUS_SUCCESS);
    KInvariant(names.size() == 1 && names[0] == L"dir");
    auto source = Utf8To16(file.native()), destination = Utf8To16(other.native());
    // Filesystems with wide timestamps can store dates beyond 64-bit Unix nanoseconds.
    timespec times[] = {{1'600'000'000, 123'456'789}, {10'000'000'000, 987'654'321}};
    KInvariant(utimensat(AT_FDCWD, file.c_str(), times, 0) == 0);
    struct stat native{};
    KInvariant(stat(file.c_str(), &native) == 0);
    Volume::FileMetadata info;
    KInvariant(ktl::SyncAwait(Volume::QueryFullFileAttributesAsync(source, allocator, info)) == STATUS_SUCCESS);
    KInvariant(info.sizeBytes == 4 && !info.isDirectory);
    KInvariant(info.allocatedBytes == static_cast<std::uint64_t>(native.st_blocks) * 512);
    auto matches = [](Volume::FileMetadata::Timestamp value, timespec expected)
    {
        auto seconds = std::chrono::floor<std::chrono::seconds>(value);
        return seconds.time_since_epoch().count() == expected.tv_sec &&
            (value - seconds).count() == expected.tv_nsec;
    };
    KInvariant(matches(info.lastAccess, native.st_atim));
    KInvariant(matches(info.lastWrite, native.st_mtim));
    KInvariant(matches(info.lastChange, native.st_ctim));
    KInvariant(Volume::QueryFullFileAttributes(Utf8To16((root / "link").native()), allocator, info, sync)
        == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS && info.isDirectory);
    KInvariant(ktl::SyncAwait(Volume::QueryFullFileAttributesAsync(Utf8To16((root / "dangling").native()),
        allocator, info)) == STATUS_OBJECT_NAME_NOT_FOUND);
    KInvariant(info.isDirectory);
    KInvariant(ktl::SyncAwait(Volume::QueryFilesAsync(source, names, allocator)) == STATUS_NOT_A_DIRECTORY);
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(path, allocator)) == STATUS_DIRECTORY_NOT_EMPTY);
    std::ofstream(other) << "keep!";
    KInvariant(ktl::SyncAwait(Volume::RenameFileAsync(source, destination, false, allocator))
        == STATUS_OBJECT_NAME_COLLISION);
    KInvariant(fs::file_size(other) == 5 && fs::exists(file));
    KInvariant(Volume::RenameFile(source, destination, true, allocator, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS && fs::file_size(other) == 4 && !fs::exists(file));
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(destination, allocator)) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(destination, allocator)) == STATUS_OBJECT_NAME_NOT_FOUND);
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(Utf8To16((root / "link").native()), allocator))
        == STATUS_SUCCESS && fs::is_directory(dir));
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(Utf8To16(dir.native()), allocator)) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(Volume::QueryDirectoriesAsync(Utf8To16(dir.native()), names, allocator))
        == STATUS_OBJECT_NAME_NOT_FOUND);
    std::wstring invalid(path);
    invalid.append(L"\0suffix", 7);
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(invalid, allocator)) == STATUS_OBJECT_PATH_INVALID);
    KInvariant(Volume::CreateDirectory(L"\xd800", allocator, sync) == STATUS_OBJECT_PATH_INVALID);
    std::ofstream(root / "invalid-\xff") << "data";
    KInvariant(ktl::SyncAwait(Volume::QueryFilesAsync(path, names, allocator)) == STATUS_OBJECT_NAME_INVALID);
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    CheckPaths();
    CheckFiles(allocator);
    KtlSystem::Shutdown();
}
