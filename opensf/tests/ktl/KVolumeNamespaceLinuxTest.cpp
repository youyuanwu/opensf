#include <fcntl.h>
#include <sys/stat.h>
#include "KtlTestDirectory.h"

import std;
import boost.ut;
import opensf.ktl.volume;

using boost::ut::expect;
using boost::ut::fatal;

namespace fs = std::filesystem;
using Volume = KVolumeNamespace;
using ktl::SyncAwait;

static void CheckNativeFiles(KAllocator& allocator)
{
    std::wstring path = LR"(dir/file\name)", filename, directory;
    expect(Volume::SplitAndNormalizeObjectPath(path, path, filename) == ktl::status::success) << fatal;
    expect(path == L"/dir" && filename == LR"(/file\name)") << fatal;
    expect(Volume::SplitObjectPathInPathAndFilename(filename, directory, filename) == ktl::status::success) << fatal;
    expect(directory == L"/" && filename == LR"(file\name)") << fatal;

    KtlTestDirectory root;
    auto file = root.file(u8"file\\name-\U0001f30d");
    std::ofstream(file) << "data";
    fs::create_directory(root.file("dir"));
    fs::create_directory_symlink("dir", root.file("link"));
    fs::create_symlink("missing", root.file("dangling"));
    Volume::NameArray names;
    expect(SyncAwait(Volume::QueryFilesAsync(root.path(), names, allocator)) == ktl::status::success) << fatal;
    expect(names.size() == 1 && names[0] == L"file\\name-\U0001f30d") << fatal;
    expect(SyncAwait(Volume::QueryDirectoriesAsync(root.path(), names, allocator)) == ktl::status::success) << fatal;
    expect(names.size() == 1 && names[0] == L"dir") << fatal;

    // Filesystems with wide timestamps can store dates beyond 64-bit Unix nanoseconds.
    timespec times[] = {{1'600'000'000, 123'456'789}, {10'000'000'000, 987'654'321}};
    expect(utimensat(AT_FDCWD, file.c_str(), times, 0) == 0) << fatal;
    struct stat native{};
    expect(stat(file.c_str(), &native) == 0) << fatal;
    Volume::FileMetadata info;
    expect(SyncAwait(Volume::QueryFullFileAttributesAsync(root.path(file.filename()), allocator, info)) == ktl::status::success) << fatal;
    expect(info.allocatedBytes == static_cast<std::uint64_t>(native.st_blocks) * 512) << fatal;
    auto matches = [](Volume::FileMetadata::Timestamp value, timespec expected)
    {
        auto seconds = std::chrono::floor<std::chrono::seconds>(value);
        return seconds.time_since_epoch().count() == expected.tv_sec &&
            (value - seconds).count() == expected.tv_nsec;
    };
    expect(matches(info.lastAccess, native.st_atim)) << fatal;
    expect(matches(info.lastWrite, native.st_mtim)) << fatal;
    expect(matches(info.lastChange, native.st_ctim)) << fatal;
    KSynchronizer sync;
    expect(Volume::QueryFullFileAttributes(root.path("link"), allocator, info, sync) == ktl::status::pending) << fatal;
    expect(sync.WaitForCompletion() == ktl::status::success && info.isDirectory) << fatal;
    expect(SyncAwait(Volume::QueryFullFileAttributesAsync(root.path("dangling"), allocator, info))
        == ktl::status::object_name_not_found && info.isDirectory) << fatal;
    expect(SyncAwait(Volume::DeleteFileOrDirectoryAsync(root.path("link"), allocator))
        == ktl::status::success && fs::is_directory(root.file("dir"))) << fatal;
    std::ofstream(root.file("invalid-\xff")) << "data";
    expect(SyncAwait(Volume::QueryFilesAsync(root.path(), names, allocator)) == ktl::status::object_name_invalid) << fatal;
}

namespace
{
    const boost::ut::suite<"KVolumeNamespaceLinux"> tests = []
    {
        using boost::ut::operator""_test;
        "KVolumeNamespaceLinux/NativeFiles"_test = [] { CheckNativeFiles(KtlSystem::GlobalNonPagedAllocator()); };
    };
}
