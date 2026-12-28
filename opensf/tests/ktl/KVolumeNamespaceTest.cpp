#include <filesystem>
#include <fstream>
#include <ktl.h>

namespace fs = std::filesystem;
using Volume = KVolumeNamespace;

static void CheckPaths(KAllocator& allocator)
{
    KWString directory(allocator), filename(allocator);
    KInvariant(NT_SUCCESS(Volume::CreateFullyQualifiedName(L"/", L"file", filename)));
    KInvariant(filename.AsView() == L"/file");
    KInvariant(NT_SUCCESS(Volume::CreateFullyQualifiedName(L"/dir/", L"name", filename)));
    KInvariant(filename.AsView() == L"/dir/name");
    KInvariant(NT_SUCCESS(Volume::SplitObjectPathInPathAndFilename(allocator, filename, directory, filename)));
    KInvariant(directory.AsView() == L"/dir/" && filename.AsView() == L"name");
    KInvariant(NT_SUCCESS(Volume::SplitObjectPathInPathAndFilename(allocator, L"/", directory, filename)));
    KInvariant(directory.AsView() == L"/" && filename.AsView().empty());
    KInvariant(Volume::SplitObjectPathInPathAndFilename(allocator, std::wstring_view(L"file"), directory, filename)
        == STATUS_INVALID_PARAMETER);
    KInvariant(directory.AsView().empty() && filename.AsView().empty());
    KWString path(allocator, L"/dir/file");
    KInvariant(NT_SUCCESS(Volume::SplitAndNormalizeObjectPath(path, directory, filename)));
    KInvariant(directory.AsView().empty() && filename.AsView() == path.AsView());
}

static void CheckFiles(KAllocator& allocator)
{
    char temporary[] = "ktl-volume-XXXXXX";
    KInvariant(mkdtemp(temporary));
    fs::path root(temporary);
    KFinally([&] { fs::remove_all(root); });
    auto dir = root / "dir";
    auto file = root / "file-\xf0\x9f\x8c\x8d";
    auto other = root / "other";
    KWString path(allocator, Utf8To16(root.native()).c_str());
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
    Volume::NameArray names(allocator);
    KInvariant(Volume::QueryFiles(path, names, allocator, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS);
    KInvariant(names.Count() == 1 && names[0].AsView() == L"file-\U0001f30d");
    KInvariant(ktl::SyncAwait(Volume::QueryDirectoriesAsync(path, names, allocator)) == STATUS_SUCCESS);
    KInvariant(names.Count() == 1 && names[0].AsView() == L"dir");
    auto source = Utf8To16(file.native()), destination = Utf8To16(other.native());
    FILE_NETWORK_OPEN_INFORMATION info{};
    KInvariant(ktl::SyncAwait(Volume::QueryFullFileAttributesAsync(source, allocator, info)) == STATUS_SUCCESS);
    KInvariant(info.EndOfFile.QuadPart == 4 && info.FileAttributes == FILE_ATTRIBUTE_NORMAL);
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
    std::wstring invalid(path.AsView());
    invalid.append(L"\0suffix", 7);
    KInvariant(ktl::SyncAwait(Volume::DeleteFileOrDirectoryAsync(invalid, allocator)) == STATUS_OBJECT_PATH_INVALID);
    KInvariant(Volume::CreateDirectory(L"\xd800", allocator, sync) == STATUS_OBJECT_PATH_INVALID);
    std::ofstream(root / "invalid-\xff") << "data";
    KInvariant(ktl::SyncAwait(Volume::QueryFilesAsync(path, names, allocator)) == STATUS_OBJECT_NAME_INVALID);
}

int main()
{
    if (!NT_SUCCESS(KtlSystem::Initialize())) { return 1; }
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    CheckPaths(allocator);
    CheckFiles(allocator);
    KtlSystem::Shutdown();
}
