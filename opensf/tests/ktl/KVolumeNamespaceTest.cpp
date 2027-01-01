#include "KtlTestDirectory.h"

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
    path = L"dir/file";
    KInvariant(ktl::status::succeeded(Volume::SplitAndNormalizeObjectPath(path, path, filename)));
    KInvariant(path == std::wstring(Volume::PathSeparator) + L"dir" && filename == L"/file");
    KInvariant(ktl::status::succeeded(Volume::SplitObjectPathInPathAndFilename(filename, directory, filename)));
    KInvariant(directory == L"/" && filename == L"file");
    if (Volume::PathSeparatorChar == L'\\')
    {
        KInvariant(Volume::SplitAndNormalizeObjectPath(LR"(C:\dir\file)", directory, filename) == STATUS_SUCCESS);
        KInvariant(directory == L"C:" && filename == LR"(\dir\file)");
        KInvariant(Volume::SplitAndNormalizeObjectPath(LR"(\\host\share\file)", directory, filename) == STATUS_SUCCESS);
        KInvariant(directory == LR"(\\host\share)" && filename == LR"(\file)");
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
    KInvariant(Volume::CreateDirectory(child, allocator, sync) == STATUS_PENDING);
    child.clear();
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS && fs::is_directory(dir));
    KInvariant(ktl::SyncAwait(Volume::CreateDirectoryAsync(root.path("dir"), allocator))
        == STATUS_OBJECT_NAME_COLLISION);
    std::ofstream(file) << "data";
    Volume::NameArray names;
    KInvariant(Volume::QueryFiles(path, names, allocator, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS);
    KInvariant(names.size() == 1 && names[0] == L"name-\U0001f30d");
    KInvariant(ktl::SyncAwait(Volume::QueryDirectoriesAsync(path, names, allocator)) == STATUS_SUCCESS);
    KInvariant(names.size() == 1 && names[0] == L"dir");
    auto source = root.path(file.filename()), destination = root.path("other");
    Volume::FileMetadata info;
    KInvariant(ktl::SyncAwait(Volume::QueryFullFileAttributesAsync(source, allocator, info)) == STATUS_SUCCESS);
    KInvariant(info.sizeBytes == 4 && !info.isDirectory);
    KInvariant(Volume::QueryFullFileAttributes(root.path("dir"), allocator, info, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS && info.isDirectory);
    KInvariant(ktl::SyncAwait(Volume::QueryFullFileAttributesAsync(root.path("missing"),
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
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(root.path("dir"), allocator)) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(Volume::QueryDirectoriesAsync(root.path("dir"), names, allocator))
        == OPENSF_TEST_MISSING_DIRECTORY_STATUS);
    std::wstring invalid(path);
    invalid.append(L"\0suffix", 7);
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(invalid, allocator)) == STATUS_OBJECT_PATH_INVALID);
    KInvariant(Volume::CreateDirectory(L"\xd800", allocator, sync) == STATUS_OBJECT_PATH_INVALID);
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    CheckPaths();
    CheckFiles(allocator);
    KtlSystem::Shutdown();
}
