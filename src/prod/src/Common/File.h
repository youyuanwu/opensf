// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <system_error>
#include <utility>
#include <vector>
#include "Common/ErrorCode.h"
#include "Common/FileRecordsFwd.h"
#include "Common/SeekOrigin.h"
#include "Common/macro.h"
#include "Common/TimeSpan.h"

import opensf.fabrictypes.internal;

#if defined(PLATFORM_UNIX)
#pragma push_macro("GetTempFileName")
#undef GetTempFileName
#endif

namespace Common
{
    class DateTime;
    struct NOTHROW;

    namespace FileMode {
        enum Enum {
    // UNDONE:  Append,
            Create = FABRIC_FILE_MODE_CREATE_ALWAYS,
            CreateNew = FABRIC_FILE_MODE_CREATE_NEW,
            Open = FABRIC_FILE_MODE_OPEN_EXISTING,
            OpenOrCreate = FABRIC_FILE_MODE_OPEN_ALWAYS,
            Truncate = FABRIC_FILE_MODE_TRUNCATE_EXISTING
        };
    };

    namespace FileAccess {
        enum Enum {
            None = 0,
            Read = FABRIC_FILE_ACCESS_READ,
            ReadAttributes = 0x80,
            ReadWrite = FABRIC_FILE_ACCESS_READ_WRITE,
            Write = FABRIC_FILE_ACCESS_WRITE,
            Delete = 0x00010000,
            All = 0x10000000
        };
    };

    namespace MoveFileMode {
        enum Enum {
            ReplaceExisting = 0x1,
            CopyAllowed = 0x2,
            WriteThrough = 0x8
        };
    };

    namespace FileAttributes {
        enum Enum
        {
            None = 0,

            ReadOnly = FABRIC_FILE_ATTRIBUTES_READONLY,
            Hidden = FABRIC_FILE_ATTRIBUTES_HIDDEN,
            System = FABRIC_FILE_ATTRIBUTES_SYSTEM,
            Directory = FABRIC_FILE_ATTRIBUTES_DIRECTORY,
            Archive = FABRIC_FILE_ATTRIBUTES_ARCHIVE,
            Device = FABRIC_FILE_ATTRIBUTES_DEVICE,
            Normal = FABRIC_FILE_ATTRIBUTES_NORMAL,
            Temporary = FABRIC_FILE_ATTRIBUTES_TEMPORARY,
            SparseFile = FABRIC_FILE_ATTRIBUTES_SPARSE_FILE,
            ReparsePoint = FABRIC_FILE_ATTRIBUTES_REPARSE_POINT,
            Compressed = FABRIC_FILE_ATTRIBUTES_COMPRESSED,
            Offline = FABRIC_FILE_ATTRIBUTES_OFFLINE,
            NotContentIndexed = FABRIC_FILE_ATTRIBUTES_NOT_CONTENT_INDEXED,
            Encrypted = FABRIC_FILE_ATTRIBUTES_ENCRYPTED,
            FirstPipeInstance = FABRIC_FILE_ATTRIBUTES_FIRST_PIPE_INSTANCE,
            OpenNoRecall = FABRIC_FILE_ATTRIBUTES_OPEN_NO_RECALL,
            OpenReparsePoint = FABRIC_FILE_ATTRIBUTES_OPEN_REPARSE_POINT,
            SessionAware = FABRIC_FILE_ATTRIBUTES_SESSION_AWARE,
            PosixSemantics = FABRIC_FILE_ATTRIBUTES_POSIX_SEMANTICS,
            BackupSemantics = FABRIC_FILE_ATTRIBUTES_BACKUP_SEMANTICS,
            DeleteOnClose = FABRIC_FILE_ATTRIBUTES_DELETE_ON_CLOSE,
            SequentialScan = FABRIC_FILE_ATTRIBUTES_SEQUENTIAL_SCAN,
            RandomAccess = FABRIC_FILE_ATTRIBUTES_RANDOM_ACCESS,
            NoBuffering = FABRIC_FILE_ATTRIBUTES_NO_BUFFERING,
            Overlapped = FABRIC_FILE_ATTRIBUTES_OVERLAPPED,
            WriteThrough = FABRIC_FILE_ATTRIBUTES_WRITE_THROUGH,
        };
    };

    namespace FileShare {
        enum Enum
        {
            None = 0,
            Read = FABRIC_FILE_SHARE_READ,
        
            // Allows subsequent opening of the file for writing. If this flag is not
            // specified, any request to open the file for writing (by this process or
            // another process) will fail until the file is closed.
            /// <include file='doc\FileShare.uex' path='docs/doc[@for="FileShare.Write"]/*' />
            Write = FABRIC_FILE_SHARE_WRITE,
        
            // Allows subsequent opening of the file for writing or reading. If this flag
            // is not specified, any request to open the file for writing or reading (by
            // this process or another process) will fail until the file is closed.
            ReadWrite = FABRIC_FILE_SHARE_READ_WRITE,

            // Open the file, but allow someone else to delete the file.
            Delete = FABRIC_FILE_SHARE_DELETE,

            ReadWriteDelete = ReadWrite | Delete,
        };
    };

    struct FileOpenOptions
    {
        FileMode::Enum mode = FileMode::Open;
        FileAccess::Enum access = FileAccess::Read;
        FileShare::Enum share = FileShare::None;
        FileAttributes::Enum attributes = FileAttributes::None;
    };

    class File
    {
        File(const File&) = delete;
        File& operator = (const File&) = delete;

    public:
#if defined(PLATFORM_UNIX)
        using NativeHandle = int;
#else
        using NativeHandle = ::HANDLE;
#endif
        File();

        File(File &&);

        // Borrows an existing handle. Only open() creates an owning File.
        explicit File(NativeHandle handle);

        File& operator = (File &&);

        template<class T>
        using Result = std::expected<T, std::error_code>;

        static Result<File> open(std::filesystem::path const & path, FileOpenOptions options = {});
        static Result<File> open(std::wstring const & path, FileOpenOptions options = {});
        static Result<File> open(wchar_t const * path, FileOpenOptions options = {});
        Result<void> close();
        Result<NativeHandle> duplicate_handle() const;
        Result<DateTime> last_write_time() const;
        Result<std::uint64_t> size() const;
        // SF treats a missing path as an empty file for size queries.
        static Result<std::uint64_t> size(std::wstring const & path);
        Result<void> resize(std::int64_t length);
        Result<std::uint64_t> seek(std::int64_t offset, SeekOrigin::Enum origin);
        Result<void> flush();

        // A successful partial transfer reports its count; zero from read means EOF.
        Result<std::size_t> read(std::span<std::byte> buffer);
        Result<std::size_t> write(std::span<std::byte const> buffer);
        Result<void> read_exact(std::span<std::byte> buffer);
        Result<void> write_all(std::span<std::byte const> buffer);
        Result<std::wstring> read_utf16(bool skipBom);

        static Result<std::vector<std::byte>> read_file(std::filesystem::path const & path, FileShare::Enum share = FileShare::Read);
        static Result<std::vector<std::byte>> read_file(std::wstring const & path, FileShare::Enum share = FileShare::Read);
        static Result<std::vector<std::byte>> read_file(wchar_t const * path, FileShare::Enum share = FileShare::Read)
        {
            return read_file(std::wstring(path), share);
        }
        static Result<std::string> read_text(std::wstring const & path, std::size_t limit = SIZE_MAX);
        static Result<void> write_file(std::filesystem::path const & path, std::span<std::byte const> data);
        static Result<void> write_file(std::wstring const & path, std::span<std::byte const> data);
        static Result<void> write_file(wchar_t const * path, std::span<std::byte const> data)
        {
            return write_file(std::wstring(path), data);
        }

        static ErrorCode ToError(std::error_code error);

        template<class T>
        static ErrorCode ToError(Result<T> const & result)
        {
            return result ? ErrorCode::Success() : ToError(result.error());
        }

        template<class T>
        static T require(Result<T> result)
        {
            if (!result) { throw std::system_error(result.error()); }
            return *std::move(result);
        }

        __declspec(property(get=get_FileName)) std::wstring const & FileName;
        std::wstring const & get_FileName() const { return fileName_; }

        bool IsValid() const;

        static ErrorCode GetAttributes(const std::wstring& path, FileAttributes::Enum & attributes);
        static ErrorCode SetAttributes(const std::wstring& path, FileAttributes::Enum fileAttributes);
        static ErrorCode RemoveReadOnlyAttribute(const std::wstring& path);
#if defined(PLATFORM_UNIX)
        static ErrorCode AllowAccessToAll(const std::wstring& path);
#endif

        ~File();

        // Borrowed until this file is closed or reopened.
        NativeHandle GetHandle() const;

        static std::wstring GetTempFileNameW(std::wstring const& path = L"");
#if defined(PLATFORM_UNIX)
        static std::wstring GetTempFileName(std::wstring const & path = L"") { return GetTempFileNameW(path); }
#endif

        static ErrorCode Copy(
            const std::wstring& sourceFileName,
            const std::wstring& destFileName,
            bool overwrite = false);

#if defined(PLATFORM_UNIX)
        static ErrorCode Copy(
                const std::wstring& sourceFileName,
                const std::wstring& destFileName,
                const std::wstring& accountName,
                const std::wstring& password,
                bool overwrite = false);
#endif

        static ErrorCode SafeCopy(
            const std::wstring& sourceFileName,
            const std::wstring& destFileName,
            bool overWrite = false,
            bool shouldAcquireLock = true,
            Common::TimeSpan const timeout = TimeSpan::Zero);

        ErrorCode Delete();

        static void Delete( std::wstring const & path, bool throwIfNotFound = true );

        static bool Delete(std::wstring const & path, NOTHROW, bool const deleteReadonly = false);

        static ErrorCode Delete2( std::wstring const & path, bool const deleteReadonly = false);

        static ErrorCode Replace(std::wstring const & replacedFileName, std::wstring const & replacementFileName, std::wstring const & backupFileName, bool ignoreMergeErrors);

        static ErrorCode Move( const std::wstring& SourceFile, const std::wstring& DestFilei, bool throwIfFail = true);

        static ErrorCode MoveTransacted(const std::wstring & src, const std::wstring & dest, bool overwrite);

        static ErrorCode Echo(const std::wstring & src, const std::wstring & dest, Common::TimeSpan const timeout = TimeSpan::Zero);

        static ErrorCode GetLastWriteTime(std::wstring const & path, /* [out] */ DateTime & lastWriteTime);

        static bool Exists(const std::wstring& path);

        static bool CreateHardLink(std::wstring const & fileName, std::wstring const & existingFileName);

#if !defined(PLATFORM_UNIX)
        static ErrorCode FlushVolume(const WCHAR driveLetter);
#endif

        static ErrorCode Touch(std::wstring const & fileName);

        static std::string GetFileAccessDiagnostics(std::string const & path);

    public:

        class SearchResults
        {
        public:
            explicit SearchResults(std::wstring pattern);
            ~SearchResults();
            ErrorCode MoveNext();
            WIN32_FIND_DATA const & GetCurrent() const;
            FileAttributes::Enum GetCurrentAttributes() const;
            std::wstring GetCurrentPath() const;

        private:
            std::wstring pattern_;
            std::vector<WIN32_FIND_DATA> entries_;
            std::size_t next_ = 0;
            bool initialized_ = false;
        };

        static SearchResults Search(std::wstring pattern);

    private:
        std::wstring fileName_;
#if defined(PLATFORM_UNIX)
        class Descriptor
        {
        public:
            Descriptor() = default;
            explicit Descriptor(int value, bool owned = true) : value_(value), owned_(owned) {}
            Descriptor(Descriptor && other) noexcept;
            Descriptor & operator=(Descriptor && other) noexcept;
            ~Descriptor();

            int Get() const noexcept { return value_; }
            int Close() noexcept;

        private:
            int value_ = -1;
            bool owned_ = false;
        };
        Descriptor descriptor_;
#else
        NativeHandle handle_;
        bool isHandleOwned_;
#endif
    };

    ///
    /// A class that creates a handle to a file at the provided location and marks the file for deletion.  Upon close, this object will
    /// delete the created file.
    ///
    class temporary_file
    {
        DENY_COPY(temporary_file);
    public:
        explicit temporary_file(std::wstring const & fileName);
        ~temporary_file();

    private:
        File file_;
    };

} // end namespace Common

#if defined(PLATFORM_UNIX)
#pragma pop_macro("GetTempFileName")
#endif
