/*++

Copyright (c) Microsoft Corporation

Module Name:

    KVolumeNamespaceTests.cpp

Abstract:

    This file contains test case implementations.

--*/
#include <cstddef>
#include "KtlTestDirectory.h"

import std;
import opensf.ktl;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

static std::wstring CurrentDirectory()
{
    auto units = std::filesystem::current_path().u16string();
    return {units.begin(), units.end()};
}

//* Sub-tree deletion helper
void
DeleteDir(wchar_t* DirPath, KAllocator& Allocator, bool OkToFail = false)
{
    KSynchronizer       compSync;
    ktl::StatusCode            status = ktl::status::success;
    KWString            toDelete(Allocator, DirPath);
    expect(ktl::status::succeeded(toDelete.Status())) << fatal;

    // Recurse for each sub-dir
    KVolumeNamespace::NameArray namesToDelete;
    status = KVolumeNamespace::QueryDirectories(toDelete, namesToDelete, Allocator, compSync);
    expect(OkToFail || ktl::status::succeeded(status) || (status == ktl::status::object_name_not_found)) << fatal;
    status = compSync.WaitForCompletion();
    expect(OkToFail || ktl::status::succeeded(status) || (status == ktl::status::object_name_not_found)) << fatal;

    if (status == ktl::status::object_name_not_found)
    {
        // if dir doesn't exist then we are ok
        return;
    }

    for (std::uint32_t ix = 0; ix < namesToDelete.size(); ix++)
    {
        KWString        delPath(toDelete);
        expect(ktl::status::succeeded(delPath.Status())) << fatal;
        delPath += KVolumeNamespace::PathSeparator;
        expect(ktl::status::succeeded(delPath.Status())) << fatal;
        delPath += namesToDelete[ix].c_str();
        expect(ktl::status::succeeded(delPath.Status())) << fatal;

        DeleteDir((wchar_t*)delPath, Allocator);
    }

    // Waste any files
    status = KVolumeNamespace::QueryFiles(toDelete, namesToDelete, Allocator, compSync);
    expect(ktl::status::succeeded(status)) << fatal;
    status = compSync.WaitForCompletion();
    expect(OkToFail || ktl::status::succeeded(status)) << fatal;

    for (std::uint32_t ix = 0; ix < namesToDelete.size(); ix++)
    {
        KWString        delPath(toDelete);
        expect(ktl::status::succeeded(delPath.Status())) << fatal;
        delPath += KVolumeNamespace::PathSeparator;
        expect(ktl::status::succeeded(delPath.Status())) << fatal;
        delPath += namesToDelete[ix].c_str();
        expect(ktl::status::succeeded(delPath.Status())) << fatal;

        status = KVolumeNamespace::DeleteFileOrDirectory(delPath, Allocator, compSync);
        expect(ktl::status::succeeded(status)) << fatal;
        status = compSync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;
    }

    status = KVolumeNamespace::DeleteFileOrDirectory(toDelete, Allocator, compSync);
    expect(ktl::status::succeeded(status)) << fatal;
    status = compSync.WaitForCompletion();
    expect(OkToFail || ktl::status::succeeded(status)) << fatal;
};


ktl::Awaitable<void>
DeleteDirAsync(wchar_t* DirPath, KAllocator& Allocator, bool OkToFail = false)
{
    ktl::StatusCode            status = ktl::status::success;
    KWString            toDelete(Allocator, DirPath);
    ktl::Invariant(ktl::status::succeeded(toDelete.Status()), "ktl::status::succeeded(toDelete.Status())");

    // Recurse for each sub-dir
    KVolumeNamespace::NameArray namesToDelete;
    status = co_await KVolumeNamespace::QueryDirectoriesAsync((wchar_t const*)toDelete, namesToDelete, Allocator);
    ktl::Invariant(OkToFail || ktl::status::succeeded(status) || (status == ktl::status::object_name_not_found),
        "OkToFail || ktl::status::succeeded(status) || (status == ktl::status::object_name_not_found)");

    if (status == ktl::status::object_name_not_found)
    {
        // if dir doesn't exist then we are ok
        co_return;
    }

    for (std::uint32_t ix = 0; ix < namesToDelete.size(); ix++)
    {
        KWString        delPath(toDelete);
        ktl::Invariant(ktl::status::succeeded(delPath.Status()), "ktl::status::succeeded(delPath.Status())");
        delPath += KVolumeNamespace::PathSeparator;
        ktl::Invariant(ktl::status::succeeded(delPath.Status()), "ktl::status::succeeded(delPath.Status())");
        delPath += namesToDelete[ix].c_str();
        ktl::Invariant(ktl::status::succeeded(delPath.Status()), "ktl::status::succeeded(delPath.Status())");

        co_await DeleteDirAsync((wchar_t*)delPath, Allocator);
    }

    // Waste any files
    status = co_await KVolumeNamespace::QueryFilesAsync((wchar_t const*)toDelete, namesToDelete, Allocator);
    ktl::Invariant(OkToFail || ktl::status::succeeded(status), "OkToFail || ktl::status::succeeded(status)");

    for (std::uint32_t ix = 0; ix < namesToDelete.size(); ix++)
    {
        KWString        delPath(toDelete);
        ktl::Invariant(ktl::status::succeeded(delPath.Status()), "ktl::status::succeeded(delPath.Status())");
        delPath += KVolumeNamespace::PathSeparator;
        ktl::Invariant(ktl::status::succeeded(delPath.Status()), "ktl::status::succeeded(delPath.Status())");
        delPath += namesToDelete[ix].c_str();
        ktl::Invariant(ktl::status::succeeded(delPath.Status()), "ktl::status::succeeded(delPath.Status())");

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(delPath, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(toDelete, Allocator);
    ktl::Invariant(OkToFail || ktl::status::succeeded(status), "OkToFail || ktl::status::succeeded(status)");

    co_return;
};

ktl::Awaitable<ktl::StatusCode>
CreateAFileAsync(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    ktl::StatusCode status;
    KBlockFile::SPtr file;

    status = co_await KBlockFile::CreateAsync(FileName,
                                false,
                                KBlockFile::eCreateAlways,
                                file,
                                nullptr,
                                Allocator);
    ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    
    co_return(status);
}

ktl::Awaitable<ktl::StatusCode>
VerifyAFileAsync(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    ktl::StatusCode status;
    KBlockFile::SPtr file;

    status = co_await KBlockFile::CreateAsync(FileName,
                                false,
                                KBlockFile::eOpenExisting,
                                file,
                                nullptr,
                                Allocator);
    
    co_return(status);
}

ktl::Awaitable<ktl::StatusCode>
DeleteAFileAsync(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    ktl::StatusCode status;
    
    status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(FileName, Allocator);
    
    co_return(status);
}


typedef struct
{
    KStringView ObjectPath;
    ktl::StatusCode ExpectedStatus;
    KStringView ExpectedPath;
    KStringView ExpectedFilename;
} TESTCASE;

ktl::StatusCode TestSplitObjectPathInPathAndFilename(
    )
{
    ktl::StatusCode status;
    const std::uint32_t testCaseCount = 5;
    TESTCASE testCase[testCaseCount] = {

        // Positive test cases
        { L"/", ktl::status::success, L"/", L"" },
        { L"/Filename", ktl::status::success, L"/", L"Filename" },
        { L"/Path1/Filename", ktl::status::success, L"/Path1/", L"Filename" },
        { L"/Path1/Path2/Filename", ktl::status::success, L"/Path1/Path2/", L"Filename" },

        // Negative test cases
        { L"abcd", ktl::status::invalid_parameter, L"", L""  },
    };

    for (std::uint32_t i = 0; i < testCaseCount; i++)
    {
        std::wstring path;
        std::wstring filename;

        status = KVolumeNamespace::SplitObjectPathInPathAndFilename(testCase[i].ObjectPath.AsView(),
                                                                    path,
                                                                    filename);
        if (status != testCase[i].ExpectedStatus)
        {
            std::printf("TestSplitObjectPathInPathAndFilename: %s expected status %x, actual status %x\n",
                         Utf16To8(testCase[i].ObjectPath.AsView()).c_str(), testCase[i].ExpectedStatus, status);
            expect(false) << fatal;
        }

        if (ktl::status::succeeded(status))
        {
            if (path != testCase[i].ExpectedPath.AsView())
            {
                std::printf("TestSplitObjectPathInPathAndFilename: %s expected path %s, actual path %s\n",
                            Utf16To8(testCase[i].ObjectPath.AsView()).c_str(),
                            Utf16To8(testCase[i].ExpectedPath.AsView()).c_str(),
                            Utf16To8(path).c_str());
                expect(false) << fatal;
            }

            if (filename != testCase[i].ExpectedFilename.AsView())
            {
                std::printf("TestSplitObjectPathInPathAndFilename: %s expected filename %s, actual filename %s\n",
                            Utf16To8(testCase[i].ObjectPath.AsView()).c_str(),
                            Utf16To8(testCase[i].ExpectedFilename.AsView()).c_str(),
                            Utf16To8(filename).c_str());
                expect(false) << fatal;
            }
        }
        
    }
    return(ktl::status::success);
}

ktl::StatusCode
CreateAFile(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    ktl::StatusCode status;
    KSynchronizer sync;
    KBlockFile::SPtr file;

    status = KBlockFile::Create(FileName,
                                false,
                                KBlockFile::eCreateAlways,
                                file,
                                sync,
                                nullptr,
                                Allocator);
    expect(ktl::status::succeeded(status)) << fatal;
    status = sync.WaitForCompletion();
    expect(ktl::status::succeeded(status)) << fatal;
    
    return(status);
}

ktl::StatusCode
VerifyAFile(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    ktl::StatusCode status;
    KSynchronizer sync;
    KBlockFile::SPtr file;

    status = KBlockFile::Create(FileName,
                                false,
                                KBlockFile::eOpenExisting,
                                file,
                                sync,
                                nullptr,
                                Allocator);
    expect(ktl::status::succeeded(status)) << fatal;
    status = sync.WaitForCompletion();
    
    return(status);
}

ktl::StatusCode
DeleteAFile(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    ktl::StatusCode status;
    KSynchronizer sync;
    
    status = KVolumeNamespace::DeleteFileOrDirectory(FileName, Allocator, sync);
    expect(ktl::status::succeeded(status)) << fatal;
    status = sync.WaitForCompletion();
    
    return(status);
}



ktl::Awaitable<ktl::StatusCode>
TestRenameFilesAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ wchar_t* DirPath
    )
{
    //
    // Test 1: Successful rename from A to B, B does not exist, no
    //         overwrite flag set
    //
    {
        ktl::StatusCode status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);
        
        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        ktl::Invariant(ktl::status::succeeded(fromFile.Status()), "ktl::status::succeeded(fromFile.Status())");
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        ktl::Invariant(ktl::status::succeeded(toFile.Status()), "ktl::status::succeeded(toFile.Status())");

        status = co_await DeleteAFileAsync(fromFile, Allocator);        
        status = co_await DeleteAFileAsync(toFile, Allocator);
        
        status = co_await CreateAFileAsync(fromFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, false, Allocator, nullptr);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        ktl::Invariant(status == ktl::status::object_name_not_found, "status == ktl::status::object_name_not_found");

        status = co_await DeleteAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");


        //
        // Now try with the WCHAR version of the api
        //
        status = co_await CreateAFileAsync(fromFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await KVolumeNamespace::RenameFileAsync((wchar_t*)fromFile, (wchar_t*)toFile, false, Allocator, nullptr);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        ktl::Invariant(status == ktl::status::object_name_not_found, "status == ktl::status::object_name_not_found");

        status = co_await DeleteAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    //
    // Test 2: Successful rename from A to B, B does exist, 
    //         overwrite flag set
    //
    {
        ktl::StatusCode status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        ktl::Invariant(ktl::status::succeeded(fromFile.Status()), "ktl::status::succeeded(fromFile.Status())");
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        ktl::Invariant(ktl::status::succeeded(toFile.Status()), "ktl::status::succeeded(toFile.Status())");

        status = co_await CreateAFileAsync(fromFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await CreateAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, true, Allocator, nullptr);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        ktl::Invariant(status == ktl::status::object_name_not_found, "status == ktl::status::object_name_not_found");

        status = co_await DeleteAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    //
    // Test 3: Successful rename from A to B, B does not exist, 
    //         overwrite flag set
    //
    {
        ktl::StatusCode status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        ktl::Invariant(ktl::status::succeeded(fromFile.Status()), "ktl::status::succeeded(fromFile.Status())");
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        ktl::Invariant(ktl::status::succeeded(toFile.Status()), "ktl::status::succeeded(toFile.Status())");

        status = co_await CreateAFileAsync(fromFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, true, Allocator, nullptr);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        ktl::Invariant(status == ktl::status::object_name_not_found, "status == ktl::status::object_name_not_found");

        status = co_await DeleteAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    //
    // Test 4: Failed rename from A to B, B does exist, 
    //         no overwrite flag set
    //
    {
        ktl::StatusCode status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        ktl::Invariant(ktl::status::succeeded(fromFile.Status()), "ktl::status::succeeded(fromFile.Status())");
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        ktl::Invariant(ktl::status::succeeded(toFile.Status()), "ktl::status::succeeded(toFile.Status())");

        status = co_await CreateAFileAsync(fromFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await CreateAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, false, Allocator, nullptr);
        ktl::Invariant(status == ktl::status::object_name_collision, "status == ktl::status::object_name_collision");

        status = co_await VerifyAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await DeleteAFileAsync(toFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
        
        status = co_await DeleteAFileAsync(fromFile, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    //
    // Test 5: Failed rename from A to B, A does not exist.
    //
    {
        ktl::StatusCode status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        ktl::Invariant(ktl::status::succeeded(fromFile.Status()), "ktl::status::succeeded(fromFile.Status())");
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        ktl::Invariant(ktl::status::succeeded(toFile.Status()), "ktl::status::succeeded(toFile.Status())");

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, false, Allocator, nullptr);
        ktl::Invariant(status == ktl::status::object_name_not_found, "status == ktl::status::object_name_not_found");
    }
    
    co_return(ktl::status::success);
}

ktl::StatusCode
TestRenameFiles(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ wchar_t* DirPath
    )
{
    //
    // Test 1: Successful rename from A to B, B does not exist, no
    //         overwrite flag set
    //
    {
        ktl::StatusCode status;
        KSynchronizer sync;     
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);
        
        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        expect(ktl::status::succeeded(fromFile.Status())) << fatal;
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        expect(ktl::status::succeeded(toFile.Status())) << fatal;

        status = DeleteAFile(fromFile, Allocator);      
        status = DeleteAFile(toFile, Allocator);
        
        status = CreateAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = KVolumeNamespace::RenameFile(fromFile, toFile, false, Allocator, sync, nullptr);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == ktl::status::object_name_not_found) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;


        //
        // Now try with the WCHAR version of the api
        //
        status = CreateAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = KVolumeNamespace::RenameFile((wchar_t*)fromFile, (wchar_t*)toFile, false, Allocator, sync, nullptr);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == ktl::status::object_name_not_found) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
        
    }

    //
    // Test 2: Successful rename from A to B, B does exist, 
    //         overwrite flag set
    //
    {
        ktl::StatusCode status;
        KSynchronizer sync;     
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        expect(ktl::status::succeeded(fromFile.Status())) << fatal;
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        expect(ktl::status::succeeded(toFile.Status())) << fatal;

        status = CreateAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = CreateAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = KVolumeNamespace::RenameFile(fromFile, toFile, true, Allocator, sync, nullptr);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == ktl::status::object_name_not_found) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
    }

    //
    // Test 3: Successful rename from A to B, B does not exist, 
    //         overwrite flag set
    //
    {
        ktl::StatusCode status;
        KSynchronizer sync;     
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        expect(ktl::status::succeeded(fromFile.Status())) << fatal;
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        expect(ktl::status::succeeded(toFile.Status())) << fatal;

        status = CreateAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = KVolumeNamespace::RenameFile(fromFile, toFile, true, Allocator, sync, nullptr);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == ktl::status::object_name_not_found) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
    }

    //
    // Test 4: Failed rename from A to B, B does exist, 
    //         no overwrite flag set
    //
    {
        ktl::StatusCode status;
        KSynchronizer sync;     
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        expect(ktl::status::succeeded(fromFile.Status())) << fatal;
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        expect(ktl::status::succeeded(toFile.Status())) << fatal;

        status = CreateAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = CreateAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = KVolumeNamespace::RenameFile(fromFile, toFile, false, Allocator, sync, nullptr);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(status == ktl::status::object_name_collision) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
        
        status = DeleteAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
    }

    //
    // Test 5: Failed rename from A to B, A does not exist.
    //
    {
        ktl::StatusCode status;
        KSynchronizer sync;     
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        expect(ktl::status::succeeded(fromFile.Status())) << fatal;
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        expect(ktl::status::succeeded(toFile.Status())) << fatal;

        status = KVolumeNamespace::RenameFile(fromFile, toFile, false, Allocator, sync, nullptr);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(status == ktl::status::object_name_not_found) << fatal;
    }
    
    return(ktl::status::success);
}


ktl::StatusCode
TestDirectoryOperations()
{
    ktl::StatusCode status = ktl::status::success;
    KSynchronizer completion;
    KWString volumeName(KtlSystem::GlobalNonPagedAllocator());
    KWString testDirName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring dirName;
    std::uint32_t i;
    KGuid guid;
    KWString guidName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring subDirName;
    KVolumeNamespace::NameArray nameArray;
    std::uint32_t j;
    std::int32_t r;
    KBlockFile::SPtr file;

    std::printf("Starting KVolumeNamespaceTest test\n");

    volumeName = CurrentDirectory();
    status = volumeName.Status();
    if (!ktl::status::succeeded(status)) {
        std::printf("could not create volume name %x\n", status);
        goto Finish;
    }   

    guid.CreateNew();
    testDirName = guid;

    status = testDirName.Status();

    if (!ktl::status::succeeded(status)) {
        std::printf("could not create test dir name %x\n", status);
        goto Finish;
    }
    
    //
    // Create a new name for a test directory.
    //

    status = KVolumeNamespace::CreateFullyQualifiedName(volumeName, testDirName, dirName);

    if (!ktl::status::succeeded(status)) {
        std::printf("could not create dir name %x\n", status);
        goto Finish;
    }

    //
    // Create the test directory.
    //

    status = KVolumeNamespace::CreateDirectory(dirName, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == ktl::status::pending) {
        status = completion.WaitForCompletion();
    }

    if (!ktl::status::succeeded(status)) { goto Finish; }

    //
    // Create some sub-directories and some files.
    //

    for (i = 0; i < 10; i++) {

        //
        // Create sub-directory with guid-name.
        //

        guid.CreateNew();

        guidName = guid;

        status = guidName.Status();

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateDirectory(subDirName, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == ktl::status::pending) {
            status = completion.WaitForCompletion();
        }

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create directory %x\n", status);
            goto Finish;
        }

        //
        // Enumerate directory, and make sure that the created sub-directory is there.
        //

        status = KVolumeNamespace::QueryDirectories(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == ktl::status::pending) {
            status = completion.WaitForCompletion();
        }

        if (!ktl::status::succeeded(status)) {
            std::printf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            std::printf("created directory not found\n");
            status = ktl::status::invalid_parameter;
            goto Finish;
        }

        //
        // Create file with guid name.
        //

        guid.CreateNew();

        guidName = guid;

        status = guidName.Status();

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KBlockFile::Create(subDirName, false, KBlockFile::eCreateNew, file, completion, nullptr,
                KtlSystem::GlobalNonPagedAllocator());

        if (status == ktl::status::pending) {
            status = completion.WaitForCompletion();
        }

        if (!ktl::status::succeeded(status)) {
            std::printf("create file failed with %x\n", status);
            goto Finish;
        }

        file = nullptr;

        //
        // Enumerate directory, and make sure that the created file is there.
        //

        status = KVolumeNamespace::QueryFiles(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == ktl::status::pending) {
            status = completion.WaitForCompletion();
        }

        if (!ktl::status::succeeded(status)) {
            std::printf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            std::printf("created directory not found\n");
            status = ktl::status::invalid_parameter;
            goto Finish;
        }
    }

    //
    // Clean up, delete everything.
    //

    status = KVolumeNamespace::QueryFiles(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == ktl::status::pending) {
        status = completion.WaitForCompletion();
    }

    if (!ktl::status::succeeded(status)) {
        std::printf("query files failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::DeleteFileOrDirectory(subDirName, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == ktl::status::pending) {
            status = completion.WaitForCompletion();
        }

        if (!ktl::status::succeeded(status)) {
            std::printf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    status = KVolumeNamespace::QueryDirectories(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == ktl::status::pending) {
        status = completion.WaitForCompletion();
    }

    if (!ktl::status::succeeded(status)) {
        std::printf("query directories failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::DeleteFileOrDirectory(subDirName, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == ktl::status::pending) {
            status = completion.WaitForCompletion();
        }

        if (!ktl::status::succeeded(status)) {
            std::printf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    //
    // Finally delete the test directory.
    //

    status = KVolumeNamespace::DeleteFileOrDirectory(dirName, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == ktl::status::pending) {
        status = completion.WaitForCompletion();
    }

    if (!ktl::status::succeeded(status)) {
        std::printf("delete test directory failed with %x\n", status);
        goto Finish;
    }


Finish:

    return status;
}

ktl::Awaitable<void>
LongPathnameTestAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ wchar_t* DirPath
    )
{
    ktl::StatusCode status;
    constexpr auto longPath128 = L"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    KWString dirName(Allocator, DirPath);

    //
    // Test 1: Create a directory with a very long path
    //
    {    
        for (std::uint32_t i = 0; i < 8; i++)
        {
            dirName += KVolumeNamespace::PathSeparator;
            dirName += longPath128;     
            ktl::Invariant(ktl::status::succeeded(dirName.Status()), "ktl::status::succeeded(dirName.Status())");

            status = co_await KVolumeNamespace::CreateDirectoryAsync((wchar_t const*)dirName, Allocator);

            if (! ktl::status::succeeded(status))
            {
                std::printf("\nStatus %x %s\n", static_cast<unsigned>(status), Utf16To8(dirName.AsView()).c_str());
            }
            
            ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
        }
    }
    
    KWString fileName(dirName);
    fileName += KVolumeNamespace::PathSeparator;
    fileName += L"filename";
    ktl::Invariant(ktl::status::succeeded(fileName.Status()), "ktl::status::succeeded(fileName.Status())");

    KWString fileName2(dirName);
    fileName2 += KVolumeNamespace::PathSeparator;
    fileName2 += L"filename2";
    ktl::Invariant(ktl::status::succeeded(fileName2.Status()), "ktl::status::succeeded(fileName2.Status())");

    //
    // Test 2: Create a file within that directory
    //
    {
        status = co_await CreateAFileAsync(fileName, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    //
    // Test 3: Rename file within that long directory and verify new
    //         file
    //
    {
        
        status = co_await KVolumeNamespace::RenameFileAsync((wchar_t const*)fileName, (wchar_t const*)fileName2, false, Allocator, nullptr);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await VerifyAFileAsync(fileName2, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    //
    // Test 4: Delete file and directory with long names
    //
    {
        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync((wchar_t const*)fileName2, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(dirName, Allocator);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
    }

    co_await DeleteDirAsync(DirPath, Allocator);
    co_return;
}

ktl::Awaitable<ktl::StatusCode>
TestDirectoryOperationsAsync()
{
    ktl::StatusCode status = ktl::status::success;
    KWString volumeName(KtlSystem::GlobalNonPagedAllocator());
    KWString testDirName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring dirName;
    std::uint32_t i;
    KGuid guid;
    KWString guidName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring subDirName;
    KVolumeNamespace::NameArray nameArray;
    std::uint32_t j;
    std::int32_t r;
    KBlockFile::SPtr file;

    std::printf("Starting KVolumeNamespaceTest Async test\n");

    volumeName = CurrentDirectory();
    status = volumeName.Status();
    if (!ktl::status::succeeded(status)) {
        std::printf("could not create volume name %x\n", status);
        goto Finish;
    }   

    guid.CreateNew();
    testDirName = guid;

    status = testDirName.Status();

    if (!ktl::status::succeeded(status)) {
        std::printf("could not create test dir name %x\n", status);
        goto Finish;
    }
    
    //
    // Create a new name for a test directory.
    //

    status = KVolumeNamespace::CreateFullyQualifiedName(volumeName, testDirName, dirName);

    if (!ktl::status::succeeded(status)) {
        std::printf("could not create dir name %x\n", status);
        goto Finish;
    }

    //
    // Create the test directory.
    //

    status = co_await KVolumeNamespace::CreateDirectoryAsync(dirName, KtlSystem::GlobalNonPagedAllocator());

    if (!ktl::status::succeeded(status)) { goto Finish; }

    //
    // Create some sub-directories and some files.
    //

    for (i = 0; i < 10; i++) {

        //
        // Create sub-directory with guid-name.
        //

        guid.CreateNew();

        guidName = guid;

        status = guidName.Status();

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KVolumeNamespace::CreateDirectoryAsync(subDirName, KtlSystem::GlobalNonPagedAllocator());

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create directory %x\n", status);
            goto Finish;
        }

        //
        // Enumerate directory, and make sure that the created sub-directory is there.
        //

        status = co_await KVolumeNamespace::QueryDirectoriesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());
        
        if (!ktl::status::succeeded(status)) {
            std::printf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            std::printf("created directory not found\n");
            status = ktl::status::invalid_parameter;
            goto Finish;
        }

        //
        // Create file with guid name.
        //

        guid.CreateNew();

        guidName = guid;

        status = guidName.Status();

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KBlockFile::CreateAsync(subDirName, false, KBlockFile::eCreateNew, file, nullptr,
                KtlSystem::GlobalNonPagedAllocator());

        if (!ktl::status::succeeded(status)) {
            std::printf("create file failed with %x\n", status);
            goto Finish;
        }

        file = nullptr;

        //
        // Enumerate directory, and make sure that the created file is there.
        //

        status = co_await KVolumeNamespace::QueryFilesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());

        if (!ktl::status::succeeded(status)) {
            std::printf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            std::printf("created directory not found\n");
            status = ktl::status::invalid_parameter;
            goto Finish;
        }
    }

    //
    // Clean up, delete everything.
    //

    status = co_await KVolumeNamespace::QueryFilesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());

    if (!ktl::status::succeeded(status)) {
        std::printf("query files failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(subDirName, KtlSystem::GlobalNonPagedAllocator());

        if (!ktl::status::succeeded(status)) {
            std::printf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    status = co_await KVolumeNamespace::QueryDirectoriesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());

    if (!ktl::status::succeeded(status)) {
        std::printf("query directories failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            std::printf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(subDirName, KtlSystem::GlobalNonPagedAllocator());
        if (!ktl::status::succeeded(status)) {
            std::printf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(dirName, KtlSystem::GlobalNonPagedAllocator());

Finish:

    co_return status;
}

namespace
{
    const boost::ut::suite<"KVolumeNamespaceIntegration"> tests = []
    {
        using boost::ut::operator""_test;
        "KVolumeNamespaceIntegration/SplitPath"_test = []
        {
            expect(TestSplitObjectPathInPathAndFilename() == ktl::status::success);
        };
        "KVolumeNamespaceIntegration/JoinPath"_test = []
        {
            std::wstring root(KVolumeNamespace::PathSeparator);
            auto directory = root + L"dir";
            std::wstring actual;
            expect(KVolumeNamespace::CreateFullyQualifiedName(root, L"filename", actual) == ktl::status::success);
            expect(actual == root + L"filename");
            expect(KVolumeNamespace::CreateFullyQualifiedName(directory, L"filename", actual) == ktl::status::success);
            expect(actual == directory + KVolumeNamespace::PathSeparator + L"filename");
        };
        "KVolumeNamespaceIntegration/Rename"_test = []
        {
            KtlTestDirectory root;
            auto path = root.path();
            expect(TestRenameFiles(KtlSystem::GlobalNonPagedAllocator(), path.data()) == ktl::status::success);
        };
        "KVolumeNamespaceIntegration/Directories"_test = []
        {
            expect(ktl::status::succeeded(TestDirectoryOperations()));
        };
        "KVolumeNamespaceIntegration/RenameAsync"_test = []
        {
            KtlTestDirectory root;
            auto path = root.path();
            expect(ktl::SyncAwait(TestRenameFilesAsync(KtlSystem::GlobalNonPagedAllocator(), path.data())) == ktl::status::success);
        };
        "KVolumeNamespaceIntegration/DirectoriesAsync"_test = []
        {
            expect(ktl::status::succeeded(ktl::SyncAwait(TestDirectoryOperationsAsync())));
        };
        "KVolumeNamespaceIntegration/LongPathAsync"_test = []
        {
            KtlTestDirectory root;
            auto path = root.path();
            ktl::SyncAwait(LongPathnameTestAsync(KtlSystem::GlobalNonPagedAllocator(), path.data()));
            expect(!std::filesystem::exists(root.file(".")));
        };
    };
}
