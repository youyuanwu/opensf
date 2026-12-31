// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Directory.h"
#include "Common/ErrorCodeValue.h"
#include "Common/File.h"
#include "Common/FileReaderLock.h"
#include "Common/FileWriterLock.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"

#include "Common/Config.h"

import std;
import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType("FileLockTest");

namespace Common
{
    using std::string;
    using std::wstring;
    using std::for_each;

    class AutoCleanedFile
    {
    public:
        AutoCleanedFile(std::wstring const & path) : path_(path) { }

        ~AutoCleanedFile()
        {
            File::Delete(this->path_);
        }

        bool Create()
        {
            auto folder = Path::GetDirectoryName(path_);
            if (!Directory::Exists(folder))
            {
                Directory::Create2(folder);
            }

            auto file = File::open(this->path_, {FileMode::OpenOrCreate, FileAccess::ReadWrite, FileShare::None});
            auto error = File::ToError(file);
            if (!error.IsSuccess())
            {
                return false;
            }
            int x = 64;
            return file->write_all(std::as_bytes(std::span(&x, 1))).has_value();
        }

    private:
        std::wstring path_;
    };

    // Tests FileConfigStore
    // For simplicity, it reads the config content from strings
    // Config tests load the config content from files.
    class TestFileLock
    {
    };

    namespace FileLockTest
    {
    struct Cases : TestFileLock
    {
        void TestReadLocksDontConflict();
        void TestReadAndWriteLocksConflict();
        void TestWriteAndReadLocksConflict();
        void TestWriteAndWriteLocksConflict();
        void TestAbandondenedWriteLockAndReadLocksConflict();
        void AccessWhileHoldingWriteLock();
    };

    void Cases::TestReadLocksDontConflict()
    {
        FileReaderLock lock1(L"Test");
        expect(lock1.Acquire().IsSuccess()) << fatal;
        FileReaderLock lock2(L"Test");
        expect(lock2.Acquire().IsSuccess()) << fatal;
    }

    void Cases::TestReadAndWriteLocksConflict()
    {
        FileReaderLock lock1(L"Test");
        expect(lock1.Acquire().IsSuccess()) << fatal;
        FileWriterLock lock2(L"Test");
        expect(!(lock2.Acquire().IsSuccess())) << fatal;
        lock1.Release();
        expect(lock2.Acquire().IsSuccess()) << fatal;
    }

    void Cases::TestWriteAndReadLocksConflict()
    {
        FileWriterLock lock1(L"Test");
        expect(lock1.Acquire().IsSuccess()) << fatal;
        FileReaderLock lock2(L"Test");
        expect(!(lock2.Acquire().IsSuccess())) << fatal;
        lock1.Release();
        expect(lock2.Acquire().IsSuccess()) << fatal;
    }

    void Cases::TestWriteAndWriteLocksConflict()
    {
        FileWriterLock lock1(L"Test");
        expect(lock1.Acquire().IsSuccess()) << fatal;
        FileWriterLock lock2(L"Test");
        expect(!(lock2.Acquire().IsSuccess())) << fatal;
        lock1.Release();
        expect(lock2.Acquire().IsSuccess()) << fatal;
    }

    void Cases::TestAbandondenedWriteLockAndReadLocksConflict()
    {
        wstring fileName(L"Test");

#ifdef PLATFORM_UNIX
        AutoCleanedFile file(FileWriterLock::Test_GetWriteInProgressMarkerPath(fileName));
#else
        AutoCleanedFile file(fileName + L".WriterLock");
#endif

        expect(file.Create()) << fatal;
        FileReaderLock lock2(fileName);
        expect(!(lock2.Acquire().IsSuccess())) << fatal;
    }

    void Cases::AccessWhileHoldingWriteLock()
    {
        auto file = L"Test";
        FileWriterLock lock(file);
        expect(lock.Acquire().ReadValue() == ErrorCodeValue::Success) << fatal;

        {
            auto fileWriter = File::open(file, {FileMode::OpenOrCreate, FileAccess::Write, FileShare::None});
            auto error = File::ToError(fileWriter);
            expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        }

        auto fileReader = File::open(file, {FileMode::Open, FileAccess::Read, FileShare::Read});
        auto error = File::ToError(fileReader);
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
    }


    static const boost::ut::suite<"FileLockTest"> tests = []
    {
        using boost::ut::operator""_test;
        "FileLockTest/TestReadLocksDontConflict"_test = [] { Cases().TestReadLocksDontConflict(); };
        "FileLockTest/TestReadAndWriteLocksConflict"_test = [] { Cases().TestReadAndWriteLocksConflict(); };
        "FileLockTest/TestWriteAndReadLocksConflict"_test = [] { Cases().TestWriteAndReadLocksConflict(); };
        "FileLockTest/TestWriteAndWriteLocksConflict"_test = [] { Cases().TestWriteAndWriteLocksConflict(); };
        "FileLockTest/TestAbandondenedWriteLockAndReadLocksConflict"_test = [] { Cases().TestAbandondenedWriteLockAndReadLocksConflict(); };
        "FileLockTest/AccessWhileHoldingWriteLock"_test = [] { Cases().AccessWhileHoldingWriteLock(); };
    };
    }
}
