// Copyright (c) 2010 Microsoft Corporation
#pragma once
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class KVolumeNamespace
{
public:
    inline static constexpr const WCHAR* PathSeparator = L"/";
    inline static constexpr WCHAR PathSeparatorChar = L'/';
    using NameArray = std::vector<std::wstring>;
    using Completion = KAsyncContextBase::CompletionCallback;

    struct FileMetadata
    {
        // Keep the Unix epoch and libc++'s full filesystem timestamp range.
        using Timestamp = std::chrono::sys_time<std::chrono::file_clock::duration>;
        Timestamp lastAccess{};
        Timestamp lastWrite{};
        Timestamp lastChange{};
        std::uint64_t allocatedBytes = 0;
        std::uint64_t sizeBytes = 0;
        bool isDirectory = false;
    };

    static NTSTATUS CreateFullyQualifiedName(std::wstring_view directory, std::wstring_view name, std::wstring& result);

    // Linux has no volume prefix. Absolute paths are returned intact in relativePath.
    static NTSTATUS SplitAndNormalizeObjectPath(std::wstring_view path, std::wstring& root, std::wstring& relativePath);
    static NTSTATUS SplitObjectPathInPathAndFilename(
        std::wstring_view path, std::wstring& directory, std::wstring& filename);

    static NTSTATUS CreateDirectory(std::wstring_view path, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<NTSTATUS> CreateDirectoryAsync(
        std::wstring_view path, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static NTSTATUS DeleteFileOrDirectory(std::wstring_view path, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<NTSTATUS> DeleteFileOrDirectoryAsync(
        std::wstring_view path, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static NTSTATUS QueryDirectories(std::wstring_view path, NameArray& names, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<NTSTATUS> QueryDirectoriesAsync(
        std::wstring_view path, NameArray& names, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static NTSTATUS QueryFiles(std::wstring_view path, NameArray& names, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<NTSTATUS> QueryFilesAsync(
        std::wstring_view path, NameArray& names, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static NTSTATUS QueryFullFileAttributes(std::wstring_view path, KAllocator& allocator,
        FileMetadata& result, Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<NTSTATUS> QueryFullFileAttributesAsync(std::wstring_view path, KAllocator& allocator,
        FileMetadata& result, KAsyncContextBase* parent = nullptr);

    static NTSTATUS RenameFile(std::wstring_view from, std::wstring_view to, bool overwrite,
        KAllocator& allocator, Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<NTSTATUS> RenameFileAsync(std::wstring_view from, std::wstring_view to, bool overwrite,
        KAllocator& allocator, KAsyncContextBase* parent = nullptr);
};
