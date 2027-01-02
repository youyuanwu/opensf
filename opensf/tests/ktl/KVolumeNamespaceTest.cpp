#include "KtlTestDirectory.h"

import std;
import boost.ut;
import opensf.ktl.volume;

using boost::ut::expect;
using boost::ut::fatal;

namespace fs = std::filesystem;
using Volume = KVolumeNamespace;

static void CheckPaths()
{
    std::wstring directory, filename;
    expect(ktl::status::succeeded(Volume::CreateFullyQualifiedName(L"/", L"file", filename))) << fatal;
    expect(filename == L"/file") << fatal;
    expect(ktl::status::succeeded(Volume::CreateFullyQualifiedName(L"/dir/", L"name", filename))) << fatal;
    expect(filename == L"/dir/name") << fatal;
    expect(ktl::status::succeeded(Volume::SplitObjectPathInPathAndFilename(filename, directory, filename))) << fatal;
    expect(directory == L"/dir/" && filename == L"name") << fatal;
    expect(ktl::status::succeeded(Volume::SplitObjectPathInPathAndFilename(L"/", directory, filename))) << fatal;
    expect(directory == L"/" && filename.empty()) << fatal;
    expect(Volume::SplitObjectPathInPathAndFilename(std::wstring_view(L"file"), directory, filename)
        == ktl::status::invalid_parameter) << fatal;
    expect(directory.empty() && filename.empty()) << fatal;
    std::wstring path = L"/dir/file";
    expect(ktl::status::succeeded(Volume::SplitAndNormalizeObjectPath(path, directory, filename))) << fatal;
    expect(directory.empty() && filename == path) << fatal;
    path = L"dir/file";
    expect(ktl::status::succeeded(Volume::SplitAndNormalizeObjectPath(path, path, filename))) << fatal;
    expect(path == std::wstring(Volume::PathSeparator) + L"dir" && filename == L"/file") << fatal;
    expect(ktl::status::succeeded(Volume::SplitObjectPathInPathAndFilename(filename, directory, filename))) << fatal;
    expect(directory == L"/" && filename == L"file") << fatal;
    if (Volume::PathSeparatorChar == L'\\')
    {
        expect(Volume::SplitAndNormalizeObjectPath(LR"(C:\dir\file)", directory, filename) == ktl::status::success) << fatal;
        expect(directory == L"C:" && filename == LR"(\dir\file)") << fatal;
        expect(Volume::SplitAndNormalizeObjectPath(LR"(\\host\share\file)", directory, filename) == ktl::status::success) << fatal;
        expect(directory == LR"(\\host\share)" && filename == LR"(\file)") << fatal;
    }
}

static void CheckFiles(KAllocator& allocator)
{
    KtlTestDirectory root;
    auto dir = root.file("dir");
    auto file = root.file(u8"name-\U0001f30d");
    auto other = root.file("other");
    auto path = root.path();
    auto child = root.path("dir");
    KSynchronizer sync;
    expect(Volume::CreateDirectory(child, allocator, sync) == ktl::status::pending) << fatal;
    child.clear();
    expect(sync.WaitForCompletion() == ktl::status::success && fs::is_directory(dir)) << fatal;
    expect(ktl::SyncAwait(Volume::CreateDirectoryAsync(root.path("dir"), allocator))
        == ktl::status::object_name_collision) << fatal;
    std::ofstream(file) << "data";
    Volume::NameArray names;
    expect(Volume::QueryFiles(path, names, allocator, sync) == ktl::status::pending) << fatal;
    expect(sync.WaitForCompletion() == ktl::status::success) << fatal;
    expect(names.size() == 1 && names[0] == L"name-\U0001f30d") << fatal;
    expect(ktl::SyncAwait(Volume::QueryDirectoriesAsync(path, names, allocator)) == ktl::status::success) << fatal;
    expect(names.size() == 1 && names[0] == L"dir") << fatal;
    auto source = root.path(file.filename()), destination = root.path("other");
    Volume::FileMetadata info;
    expect(ktl::SyncAwait(Volume::QueryFullFileAttributesAsync(source, allocator, info)) == ktl::status::success) << fatal;
    expect(info.sizeBytes == 4 && !info.isDirectory) << fatal;
    expect(Volume::QueryFullFileAttributes(root.path("dir"), allocator, info, sync) == ktl::status::pending) << fatal;
    expect(sync.WaitForCompletion() == ktl::status::success && info.isDirectory) << fatal;
    expect(ktl::SyncAwait(Volume::QueryFullFileAttributesAsync(root.path("missing"),
        allocator, info)) == ktl::status::object_name_not_found) << fatal;
    expect(info.isDirectory) << fatal;
    expect(ktl::SyncAwait(Volume::QueryFilesAsync(source, names, allocator)) == ktl::status::not_a_directory) << fatal;
    expect(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(path, allocator)) == ktl::status::directory_not_empty) << fatal;
    std::ofstream(other) << "keep!";
    expect(ktl::SyncAwait(Volume::RenameFileAsync(source, destination, false, allocator))
        == ktl::status::object_name_collision) << fatal;
    expect(fs::file_size(other) == 5 && fs::exists(file)) << fatal;
    expect(Volume::RenameFile(source, destination, true, allocator, sync) == ktl::status::pending) << fatal;
    expect(sync.WaitForCompletion() == ktl::status::success && fs::file_size(other) == 4 && !fs::exists(file)) << fatal;
    expect(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(destination, allocator)) == ktl::status::success) << fatal;
    expect(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(destination, allocator)) == ktl::status::object_name_not_found) << fatal;
    expect(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(root.path("dir"), allocator)) == ktl::status::success) << fatal;
    expect(ktl::SyncAwait(Volume::QueryDirectoriesAsync(root.path("dir"), names, allocator))
        == OPENSF_TEST_MISSING_DIRECTORY_STATUS) << fatal;
    std::wstring invalid(path);
    invalid.append(L"\0suffix", 7);
    expect(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(invalid, allocator)) == ktl::status::object_path_invalid) << fatal;
    expect(Volume::CreateDirectory(L"\xd800", allocator, sync) == ktl::status::object_path_invalid) << fatal;
}

namespace
{
    const boost::ut::suite<"KVolumeNamespace"> tests = []
    {
        using boost::ut::operator""_test;
        "KVolumeNamespace/Paths"_test = [] { CheckPaths(); };
        "KVolumeNamespace/Files"_test = [] { CheckFiles(KtlSystem::GlobalNonPagedAllocator()); };
    };
}
