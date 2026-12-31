// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Directory.h"
#include "Common/ErrorCodeValue.h"
#include "Common/ExclusiveFile.h"
#include "Common/File.h"
#include "Common/FileReaderLock.h"
#include "Common/FileWriterLock.h"

import std;
import boost.ut;
import opensf.os.process;
import opensf.os.system;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    namespace FileLockTest
    {
    struct Cases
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
        namespace os = opensf::os;
        constexpr auto key = "OPENSF_TEST_ABANDON_WRITER";
        if (auto child = os::getenv(key))
        {
            FileWriterLock writer(std::wstring(child->begin(), child->end()));
            // Exit without running destructors to leave a genuine abandoned marker.
            auto error = writer.Acquire();
            if (error.IsSuccess()) { std::_Exit(37); }
            if (error.IsError(ErrorCodeValue::Timeout) || error.IsError(ErrorCodeValue::SharingAccessLockViolation))
            {
                std::_Exit(38);
            }
            std::_Exit(1);
        }

        auto name = "Abandoned-" + std::to_string(os::process_id());
        std::wstring path(name.begin(), name.end());
        auto exe = os::executable_path();
        expect(exe.has_value()) << fatal;
        std::vector<std::string> args{exe->string(), "FileLockTest/TestAbandondenedWriteLockAndReadLocksConflict"};
        FileReaderLock reader(path);
        expect(reader.Acquire().IsSuccess()) << fatal;
        expect(os::run_process(args, {{key, name}}) == 38) << fatal;
        expect(reader.Release()) << fatal;
        expect(os::run_process(args, {{key, name}}) == 37) << fatal;
        expect(reader.Acquire().IsError(ErrorCodeValue::CorruptedImageStoreObjectFound)) << fatal;
        {
            FileWriterLock recovery(path);
            expect(recovery.Acquire().IsSuccess()) << fatal;
        }
        expect(reader.Acquire().IsSuccess());
    }

    void Cases::AccessWhileHoldingWriteLock()
    {
        auto file = L"Test";
        FileWriterLock lock(file);
        expect(lock.Acquire().ReadValue() == ErrorCodeValue::Success) << fatal;

        {
            auto fileWriter = File::open(file, {FileMode::OpenOrCreate, FileAccess::Write, FileShare::None});
            expect(fileWriter.has_value()) << fatal;
        }

        auto fileReader = File::open(file, {FileMode::Open, FileAccess::Read, FileShare::Read});
        expect(fileReader.has_value()) << fatal;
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
        "FileLockTest/FailedMarkerCreationReleasesLock"_test = []
        {
            auto path = L"MarkerFailure";
            auto marker = FileWriterLock::Test_GetWriteInProgressMarkerPath(path);
            Directory::Create(marker);
            FileWriterLock failed(path);
            expect(!failed.Acquire().IsSuccess());
            expect(Directory::Delete(marker, false).IsSuccess()) << fatal;
            FileWriterLock writer(path);
            expect(writer.Acquire().IsSuccess());
        };

        "FileLockTest/ExclusiveTimeoutAndReuse"_test = []
        {
            ExclusiveFile holder(L"ExclusiveFile.lock");
            ExclusiveFile waiter(L"ExclusiveFile.lock");
            expect(holder.Acquire().IsSuccess()) << fatal;
            expect(waiter.Acquire().IsError(ErrorCodeValue::Timeout));
            auto start = std::chrono::steady_clock::now();
            expect(waiter.Acquire(TimeSpan::FromMilliseconds(20)).IsError(ErrorCodeValue::Timeout));
            expect(std::chrono::steady_clock::now() - start >= std::chrono::milliseconds(19));
            expect(holder.Release()) << fatal;
            expect(waiter.Acquire().IsSuccess()) << fatal;
            expect(waiter.Release() && !waiter.Release());
            expect(holder.Acquire().IsSuccess());
        };
    };
    }
}
