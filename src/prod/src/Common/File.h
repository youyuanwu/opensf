// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include <windows.h>
#include "Common/IntegerTypes.h"
#include "Common/SeekOrigin.h"
#include "Common/macro.h"
#include "Common/Throw.h"
#include "Common/TimeSpan.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
#endif
#include "FabricTypes_.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#if defined(PLATFORM_UNIX)
#include <FileRecords.h>
extern "C" HANDLE CreateFileW(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
extern "C" BOOL MoveFileExW(LPCWSTR, LPCWSTR, DWORD);
extern "C" BOOL GetFileSizeEx(HANDLE, PLARGE_INTEGER);
extern "C" BOOL SetFilePointerEx(HANDLE, LARGE_INTEGER, PLARGE_INTEGER, DWORD);
extern "C" BOOL ReadFile(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern "C" BOOL WriteFile(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern "C" DWORD GetFileAttributesW(LPCWSTR);
extern "C" BOOL GetFileAttributesExW(LPCWSTR, GET_FILEEX_INFO_LEVELS, LPVOID);
extern "C" BOOL SetFileAttributesW(LPCWSTR, DWORD);
extern DWORD FileGetLastErrorFromErrno(void);
extern DWORD DirGetLastErrorFromErrno();
extern std::string FileNormalizePath(LPCWSTR pathW);
extern bool GlobMatch(const char *str, const char *pat);
#endif

namespace Common
{
    class DateTime;
    class ErrorCode;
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

    class File
    {
        File(const File&) = delete;
        File& operator = (const File&) = delete;

    public:

        File();

        File(File &&);

        explicit File(::HANDLE handle);

        File& operator = (File &&);

        ErrorCode Open(
            std::wstring const & fname, 
            FABRIC_FILE_MODE fileMode, 
            FABRIC_FILE_ACCESS fileAccess, 
            FABRIC_FILE_SHARE fileShare,
            ::HANDLE * fileHandle);

        ErrorCode Open(
            std::wstring const & fname,
            FABRIC_FILE_MODE fileMode,
            FABRIC_FILE_ACCESS fileAccess,
            FABRIC_FILE_SHARE fileShare,
            FABRIC_FILE_ATTRIBUTES fileAttributes,
            ::HANDLE * fileHandle);

        ErrorCode TryOpen(
            std::wstring const & fname, 
            FileMode::Enum mode = FileMode::Open, 
            FileAccess::Enum access = FileAccess::Read, 
            FileShare::Enum share = FileShare::None,
            FileAttributes::Enum attributes = FileAttributes::None);

        ErrorCode TryRead2(__out_bcount_part(count, bytesRead) void* buffer, int count, DWORD &bytesRead);
        ErrorCode TryWrite2(__in_bcount(count) const void* buffer, int count, DWORD & bytesWritten);

        __declspec(property(get=get_FileName)) std::wstring const & FileName;
        std::wstring const & get_FileName() const { return fileName_; }

        void Close();
        ErrorCode Close2();
        void GetWriteTime(FILETIME & fileWriteTime);
        virtual int TryRead(__out_bcount_part(count, return) void* buffer, int count); 
        virtual int TryWrite(__in_bcount(count) const void* buffer, int count);        

        void Read(__out_bcount_full(count) void* buffer, int count)
        {
            int read = TryRead(buffer, count);
            if (read != count)
                THROW_LAST_ERROR("unexpected number of bytes read");
        }

        void Write(__in_bcount(count) const void* buffer, int count)
        {
            int written = TryWrite(buffer, count);
            if (written != count)
                THROW_LAST_ERROR("unexpected number of bytes written");
        }

        bool IsValid() const 
        {
            return INVALID_HANDLE_VALUE != handle_;
        }

        virtual int64 size() const; // todo, check if this needs to be virtual
        virtual bool TryGetSize(__out int64 & size) const; // todo, check if this needs to be virtual
        virtual ErrorCode GetSize(_Out_ int64 & size) const;
        static ErrorCode GetSize(std::wstring const &, _Out_ int64 & size);
#if !defined(PLATFORM_UNIX)
        virtual void resize(int64 position);
#endif

        int64 Seek(int64 offset, Common::SeekOrigin::Enum origin);

        static ErrorCode GetAttributes(const std::wstring& path, FileAttributes::Enum & attributes);
        static ErrorCode SetAttributes(const std::wstring& path, FileAttributes::Enum fileAttributes);
        static ErrorCode RemoveReadOnlyAttribute(const std::wstring& path);
#if defined(PLATFORM_UNIX)
        static ErrorCode AllowAccessToAll(const std::wstring& path);
#endif

        void Flush();

        ~File()
        {
            //DTOR_BEGIN
            if (isHandleOwned_)
            {
                Close();
            }
            //DTOR_END
        }

        int ReadByte() 
        {
            byte b;
            ::DWORD bytesRead;
            CHK_WBOOL(::ReadFile(handle_, &b, 1, &bytesRead, nullptr));
            if (bytesRead == 1)
                return b;
            else 
                return -1;
        }

        // The following three functions are used by ut only and 
        // does not seem to belong to a File class at all
        bool StringAtPosition(std::wstring const & value, int atPosition);
        bool StartsWith(std::wstring const & value) { return StringAtPosition(value, 0); }
        bool Contains(std::wstring const & value);

        //// SIN: refactor until you don't need this method
        // ISSUE:2006/07/25-jonfisch  I needed this for MiniDumpWriteDump and didn't feel like 
        // writing wrappers, so sue me :).
        ::HANDLE GetHandle() { return handle_; }

        static std::wstring GetTempFileName(std::wstring const& path = L"");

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

        static ErrorCode GetLastWriteTime(std::wstring const & path, __out DateTime & lastWriteTime);

        static bool Exists(const std::wstring& path);

        static bool CreateHardLink(std::wstring const & fileName, std::wstring const & existingFileName);

#if !defined(PLATFORM_UNIX)
        static ErrorCode FlushVolume(const WCHAR driveLetter);
#endif

        static ErrorCode Touch(std::wstring const & fileName);

        static std::string GetFileAccessDiagnostics(std::string const & path);

    public:

        class IFileEnumerator
        {
        public:
            virtual ErrorCode MoveNext() = 0;
            virtual WIN32_FIND_DATA const & GetCurrent() = 0;
            virtual DWORD GetCurrentAttributes() = 0;
            virtual std::wstring GetCurrentPath() = 0;
        };

        static std::shared_ptr<IFileEnumerator> Search(std::wstring && pattern);

    private:
        class FileFind;

        std::wstring fileName_;
        ::HANDLE handle_;
        bool isHandleOwned_;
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
        HANDLE file_handle_;
        std::wstring const & file_name_;
    };

} // end namespace Common
