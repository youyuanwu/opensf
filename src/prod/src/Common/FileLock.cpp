// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "stdafx.h"

namespace Common
{
    static Common::StringLiteral const FileLockSource = "FileLock";

    template <bool IsReaderLock>
    const std::wstring FileLock<IsReaderLock>::ReaderLockExtension = L".ReaderLock";
    template <bool IsReaderLock>
    const std::wstring FileLock<IsReaderLock>::WriterLockExtension = L".WriterLock";

    template <bool IsReaderLock>
    FileLock<IsReaderLock>::FileLock(std::wstring const & path)
        : readFile_(), 
          writeFile_(),
          path_(path),
          operation_(IsReaderLock ? L"reader" : L"writer")
    {
    }

    template <bool IsReaderLock>
    FileLock<IsReaderLock>::~FileLock()
    {
        Release();
    }

    template <bool IsReaderLock>
    std::wstring FileLock<IsReaderLock>::GetReaderLockPath(std::wstring const & path)
    {
        return path + FileLock::ReaderLockExtension;
    }

    template <bool IsReaderLock>
    std::wstring FileLock<IsReaderLock>::GetWriterLockPath(std::wstring const & path)
    {
        return path + FileLock::WriterLockExtension;
    }
    
    template <bool IsReaderLock>
    ErrorCode FileLock<IsReaderLock>::AcquireImpl()
    {   
        auto writerLockPath = GetWriterLockPath(path_);
        auto readerLockPath = GetReaderLockPath(path_);
        auto reader = File::open(readerLockPath, {FileMode::OpenOrCreate,
            IsReaderLock ? FileAccess::Read : FileAccess::Write, IsReaderLock ? FileShare::Read : FileShare::None});
        if (!reader)
        {
            auto error = File::ToError(reader.error());
            Trace.WriteWarning(FileLockSource, "Failed to acquire ReaderLock for path {0}. LockType = {1} Error = {2}", path_, operation_, error);
            if (error.IsWin32Error(ERROR_SHARING_VIOLATION)) { return ErrorCodeValue::SharingAccessLockViolation; }
            return error;
        }

        if constexpr (IsReaderLock)
        {
            if (File::Exists(writerLockPath))
            {
                Trace.WriteWarning(FileLockSource, "CorruptedImageStoreObjectFound found for path {0}. LockType = {1}", path_, operation_);
                return ErrorCodeValue::CorruptedImageStoreObjectFound;
            }
        }
        else
        {
            auto writer = File::open(writerLockPath, {FileMode::OpenOrCreate, FileAccess::Write});
            if (!writer)
            {
                auto error = File::ToError(writer.error());
                Trace.WriteInfo(FileLockSource, "Failed to acquire WriterLock for path {0}. LockType = {1} Error = {2}", path_, operation_, error);
                if (error.IsWin32Error(ERROR_SHARING_VIOLATION)) { return ErrorCodeValue::SharingAccessLockViolation; }
                return error;
            }
            writeFile_ = std::make_unique<File>(std::move(*writer));
        }
        readFile_ = std::make_unique<File>(std::move(*reader));

        Trace.WriteInfo(FileLockSource, "Obtained {0} lock for {1}", operation_, path_);            

        return ErrorCodeValue::Success;
    }

    template <bool IsReaderLock>
    bool FileLock<IsReaderLock>::Release()
    {
        if(writeFile_)
        {
            writeFile_.reset();
            std::wstring writerLockPath = FileLock::GetWriterLockPath(this->path_);
            ErrorCode error = File::Delete2(writerLockPath);
            Trace.WriteTrace(
                error.ToLogLevel(),
                FileLockSource,
                "Delete lock file {0}. Error:{1}", writerLockPath, error);

            if(!error.IsSuccess())
            {
                return false;
            }
        }

        if(readFile_)
        {
            readFile_.reset();
            std::wstring readerLockPath = FileLock::GetReaderLockPath(this->path_);
            ErrorCode error = File::Delete2(readerLockPath);            
            Trace.WriteNoise(
                FileLockSource, 
                "Delete lock file {0}. Error:{1}", readerLockPath, error);
            
        }
       
        Trace.WriteInfo(FileLockSource, "Released {0} lock on {1}", operation_, path_);

        return true;
    }

    template <bool IsReaderLock>
    ErrorCode FileLock<IsReaderLock>::Acquire(TimeSpan timeout)
    {
        TimeoutHelper timeoutHelper(timeout);
        ErrorCode lastError;

        do
        {
            lastError = AcquireImpl();

            if (!timeoutHelper.IsExpired && !lastError.IsSuccess())
            {
                Sleep(100);
            }
        } while (!timeoutHelper.IsExpired && !lastError.IsSuccess());

        return lastError;
    }

    template class FileLock<true>;
    template class FileLock<false>;
}
