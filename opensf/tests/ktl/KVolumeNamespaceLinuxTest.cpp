#include <fcntl.h>
#include <sys/stat.h>
#include "KtlTestDirectory.h"

import std;

namespace fs = std::filesystem;
using Volume = KVolumeNamespace;
using ktl::SyncAwait;

static void CheckNativeFiles(KAllocator& allocator)
{
    std::wstring path = LR"(dir/file\name)", filename, directory;
    KInvariant(Volume::SplitAndNormalizeObjectPath(path, path, filename) == STATUS_SUCCESS);
    KInvariant(path == L"/dir" && filename == LR"(/file\name)");
    KInvariant(Volume::SplitObjectPathInPathAndFilename(filename, directory, filename) == STATUS_SUCCESS);
    KInvariant(directory == L"/" && filename == LR"(file\name)");

    KtlTestDirectory root;
    auto file = root.file(u8"file\\name-\U0001f30d");
    std::ofstream(file) << "data";
    fs::create_directory(root.file("dir"));
    fs::create_directory_symlink("dir", root.file("link"));
    fs::create_symlink("missing", root.file("dangling"));
    Volume::NameArray names;
    KInvariant(SyncAwait(Volume::QueryFilesAsync(root.path(), names, allocator)) == STATUS_SUCCESS);
    KInvariant(names.size() == 1 && names[0] == L"file\\name-\U0001f30d");
    KInvariant(SyncAwait(Volume::QueryDirectoriesAsync(root.path(), names, allocator)) == STATUS_SUCCESS);
    KInvariant(names.size() == 1 && names[0] == L"dir");

    // Filesystems with wide timestamps can store dates beyond 64-bit Unix nanoseconds.
    timespec times[] = {{1'600'000'000, 123'456'789}, {10'000'000'000, 987'654'321}};
    KInvariant(utimensat(AT_FDCWD, file.c_str(), times, 0) == 0);
    struct stat native{};
    KInvariant(stat(file.c_str(), &native) == 0);
    Volume::FileMetadata info;
    KInvariant(SyncAwait(Volume::QueryFullFileAttributesAsync(root.path(file.filename()), allocator, info)) == STATUS_SUCCESS);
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
    KSynchronizer sync;
    KInvariant(Volume::QueryFullFileAttributes(root.path("link"), allocator, info, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS && info.isDirectory);
    KInvariant(SyncAwait(Volume::QueryFullFileAttributesAsync(root.path("dangling"), allocator, info))
        == STATUS_OBJECT_NAME_NOT_FOUND && info.isDirectory);
    KInvariant(SyncAwait(Volume::DeleteFileOrDirectoryAsync(root.path("link"), allocator))
        == STATUS_SUCCESS && fs::is_directory(root.file("dir")));
    std::ofstream(root.file("invalid-\xff")) << "data";
    KInvariant(SyncAwait(Volume::QueryFilesAsync(root.path(), names, allocator)) == STATUS_OBJECT_NAME_INVALID);
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    CheckNativeFiles(KtlSystem::GlobalNonPagedAllocator());
    KtlSystem::Shutdown();
}
