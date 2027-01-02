// Copyright (c) 2010 Microsoft Corporation
export module opensf.ktl.volume;
import std;
export import opensf.ktl.coroutines;

export class KVolumeNamespace
{
public:
    inline static constexpr wchar_t PathSeparatorChar = std::filesystem::path::preferred_separator;
    inline static constexpr const wchar_t* PathSeparator = PathSeparatorChar == L'\\' ? L"\\" : L"/";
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

    static ktl::StatusCode CreateFullyQualifiedName(/* [in] */ std::wstring_view directory, /* [in] */ std::wstring_view name, /* [out] */ std::wstring& result);

    // Keep the leading separator in relativePath, after any drive or UNC volume.
    static ktl::StatusCode SplitAndNormalizeObjectPath(/* [in] */ std::wstring_view path, /* [out] */ std::wstring& root, /* [out] */ std::wstring& relativePath);
    static ktl::StatusCode SplitObjectPathInPathAndFilename(
        /* [in] */ std::wstring_view path, /* [out] */ std::wstring& directory, /* [out] */ std::wstring& filename);

    // The SDK macro historically exported CreateDirectoryW. Keep both spellings
    // available to callers with or without the SDK macro.
    static ktl::StatusCode CreateDirectoryW(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
        /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent = nullptr);
    static ktl::StatusCode CreateDirectory(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
        /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent = nullptr)
    {
        return CreateDirectoryW(path, allocator, completion, parent);
    }
    static ktl::Awaitable<ktl::StatusCode> CreateDirectoryAsync(
        /* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode DeleteFileOrDirectory(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
        /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> DeleteFileOrDirectoryAsync(
        /* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode QueryDirectories(/* [in] */ std::wstring_view path, /* [out] */ NameArray& names, /* [in] */ KAllocator& allocator,
        /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> QueryDirectoriesAsync(
        /* [in] */ std::wstring_view path, /* [out] */ NameArray& names, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode QueryFiles(/* [in] */ std::wstring_view path, /* [out] */ NameArray& names, /* [in] */ KAllocator& allocator,
        /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> QueryFilesAsync(
        /* [in] */ std::wstring_view path, /* [out] */ NameArray& names, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode QueryFullFileAttributes(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
        /* [out] */ FileMetadata& result, /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> QueryFullFileAttributesAsync(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
        /* [out] */ FileMetadata& result, /* [in][optional] */ KAsyncContextBase* parent = nullptr);

    static ktl::StatusCode RenameFile(/* [in] */ std::wstring_view from, /* [in] */ std::wstring_view to, /* [in] */ bool overwrite,
        /* [in] */ KAllocator& allocator, /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent = nullptr);
    static ktl::Awaitable<ktl::StatusCode> RenameFileAsync(/* [in] */ std::wstring_view from, /* [in] */ std::wstring_view to, /* [in] */ bool overwrite,
        /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent = nullptr);
};
