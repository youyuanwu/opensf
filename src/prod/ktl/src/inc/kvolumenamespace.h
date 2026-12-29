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
    inline static constexpr const wchar_t* PathSeparator = L"/";
    inline static constexpr wchar_t PathSeparatorChar = L'/';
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

    static ktl::StatusCode CreateFullyQualifiedName(std::wstring_view directory, std::wstring_view name, std::wstring& result);

    // Linux has no volume prefix. Absolute paths are returned intact in relativePath.
    static ktl::StatusCode SplitAndNormalizeObjectPath(std::wstring_view path, std::wstring& root, std::wstring& relativePath);
    static ktl::StatusCode SplitObjectPathInPathAndFilename(
        std::wstring_view path, std::wstring& directory, std::wstring& filename);

    // The SDK macro historically exported CreateDirectoryW. Keep both spellings
    // available regardless of whether windows.h was included before ktl.h.
    static ktl::StatusCode CreateDirectoryW(std::wstring_view path, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
#pragma push_macro("CreateDirectory")
#undef CreateDirectory
    static ktl::StatusCode CreateDirectory(std::wstring_view path, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr)
    {
        return CreateDirectoryW(path, allocator, completion, parent);
    }
#pragma pop_macro("CreateDirectory")
    static ktl::Awaitable<ktl::StatusCode> CreateDirectoryAsync(
        std::wstring_view path, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode DeleteFileOrDirectory(std::wstring_view path, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> DeleteFileOrDirectoryAsync(
        std::wstring_view path, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode QueryDirectories(std::wstring_view path, NameArray& names, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> QueryDirectoriesAsync(
        std::wstring_view path, NameArray& names, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode QueryFiles(std::wstring_view path, NameArray& names, KAllocator& allocator,
        Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> QueryFilesAsync(
        std::wstring_view path, NameArray& names, KAllocator& allocator, KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode QueryFullFileAttributes(std::wstring_view path, KAllocator& allocator,
        FileMetadata& result, Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> QueryFullFileAttributesAsync(std::wstring_view path, KAllocator& allocator,
        FileMetadata& result, KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode RenameFile(std::wstring_view from, std::wstring_view to, bool overwrite,
        KAllocator& allocator, Completion completion, KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> RenameFileAsync(std::wstring_view from, std::wstring_view to, bool overwrite,
        KAllocator& allocator, KAsyncContextBase* parent = nullptr);
};
