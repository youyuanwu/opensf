/*++

Copyright (c) Microsoft Corporation

Module Name:

    KVolumeNamespaceTests.cpp

Abstract:

    This file contains test case implementations.

--*/
#include <filesystem>
#include "KtlTestDirectory.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ktl.h>
#include <ktrace.h>
#include "KVolumeNamespaceTests.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

static std::wstring CurrentDirectory()
{
    auto units = std::filesystem::current_path().u16string();
    return {units.begin(), units.end()};
}

class TestContext : public KAsyncContextBase {

    K_FORCE_SHARED(TestContext);

    public:

        static
        NTSTATUS
        Create(
            /* [out] */ TestContext::SPtr& Context
            );

        VOID
        Completion(
            /* [in] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        NTSTATUS
        Wait(
            );

    private:

        KEvent _Event;
        NTSTATUS _Status;

};

TestContext::~TestContext(
    )
{
}

NOFAIL
TestContext::TestContext(
    )
{
    _Status = STATUS_SUCCESS;
}

NTSTATUS
TestContext::Create(
    /* [out] */ TestContext::SPtr& Context
    )
{
    TestContext* context;

    context = _new(KTL_TAG_TEST, KtlSystem::GlobalNonPagedAllocator()) TestContext;
    if (!context) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    Context = context;

    return STATUS_SUCCESS;
}

VOID
TestContext::Completion(
    /* [in] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);

    _Status = Async.Status();
    _Event.SetEvent();
}

NTSTATUS
TestContext::Wait(
    )
{
    _Event.WaitUntilSet();
    _Event.ResetEvent();
    return _Status;
}

//* Sub-tree deletion helper
void
DeleteDir(WCHAR* DirPath, KAllocator& Allocator, BOOLEAN OkToFail = false)
{
    KSynchronizer       compSync;
    NTSTATUS            status = STATUS_SUCCESS;
    KWString            toDelete(Allocator, DirPath);
    expect(ktl::status::succeeded(toDelete.Status())) << fatal;

    // Recurse for each sub-dir
    KVolumeNamespace::NameArray namesToDelete;
    status = KVolumeNamespace::QueryDirectories(toDelete, namesToDelete, Allocator, compSync);
    expect(OkToFail || ktl::status::succeeded(status) || (status == STATUS_OBJECT_NAME_NOT_FOUND)) << fatal;
    status = compSync.WaitForCompletion();
    expect(OkToFail || ktl::status::succeeded(status) || (status == STATUS_OBJECT_NAME_NOT_FOUND)) << fatal;

    if (status == STATUS_OBJECT_NAME_NOT_FOUND)
    {
        // if dir doesn't exist then we are ok
        return;
    }

    for (ULONG ix = 0; ix < namesToDelete.size(); ix++)
    {
        KWString        delPath(toDelete);
        expect(ktl::status::succeeded(delPath.Status())) << fatal;
        delPath += KVolumeNamespace::PathSeparator;
        expect(ktl::status::succeeded(delPath.Status())) << fatal;
        delPath += namesToDelete[ix].c_str();
        expect(ktl::status::succeeded(delPath.Status())) << fatal;

        DeleteDir((WCHAR*)delPath, Allocator);
    }

    // Waste any files
    status = KVolumeNamespace::QueryFiles(toDelete, namesToDelete, Allocator, compSync);
    expect(ktl::status::succeeded(status)) << fatal;
    status = compSync.WaitForCompletion();
    expect(OkToFail || ktl::status::succeeded(status)) << fatal;

    for (ULONG ix = 0; ix < namesToDelete.size(); ix++)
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


#if defined(K_UseResumable)
ktl::Awaitable<void>
DeleteDirAsync(WCHAR* DirPath, KAllocator& Allocator, BOOLEAN OkToFail = false)
{
    NTSTATUS            status = STATUS_SUCCESS;
    KWString            toDelete(Allocator, DirPath);
    KInvariant(ktl::status::succeeded(toDelete.Status()));

    // Recurse for each sub-dir
    KVolumeNamespace::NameArray namesToDelete;
    status = co_await KVolumeNamespace::QueryDirectoriesAsync((LPCWSTR)toDelete, namesToDelete, Allocator);
    KInvariant(OkToFail || ktl::status::succeeded(status) || (status == STATUS_OBJECT_NAME_NOT_FOUND));

    if (status == STATUS_OBJECT_NAME_NOT_FOUND)
    {
        // if dir doesn't exist then we are ok
        co_return;
    }

    for (ULONG ix = 0; ix < namesToDelete.size(); ix++)
    {
        KWString        delPath(toDelete);
        KInvariant(ktl::status::succeeded(delPath.Status()));
        delPath += KVolumeNamespace::PathSeparator;
        KInvariant(ktl::status::succeeded(delPath.Status()));
        delPath += namesToDelete[ix].c_str();
        KInvariant(ktl::status::succeeded(delPath.Status()));

        co_await DeleteDirAsync((WCHAR*)delPath, Allocator);
    }

    // Waste any files
    status = co_await KVolumeNamespace::QueryFilesAsync((LPCWSTR)toDelete, namesToDelete, Allocator);
    KInvariant(OkToFail || ktl::status::succeeded(status));

    for (ULONG ix = 0; ix < namesToDelete.size(); ix++)
    {
        KWString        delPath(toDelete);
        KInvariant(ktl::status::succeeded(delPath.Status()));
        delPath += KVolumeNamespace::PathSeparator;
        KInvariant(ktl::status::succeeded(delPath.Status()));
        delPath += namesToDelete[ix].c_str();
        KInvariant(ktl::status::succeeded(delPath.Status()));

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(delPath, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(toDelete, Allocator);
    KInvariant(OkToFail || ktl::status::succeeded(status));

    co_return;
};
#endif

#if defined(K_UseResumable)
ktl::Awaitable<NTSTATUS>
CreateAFileAsync(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    NTSTATUS status;
    KBlockFile::SPtr file;

    status = co_await KBlockFile::CreateAsync(FileName,
                                false,
                                KBlockFile::eCreateAlways,
                                file,
                                NULL,
                                Allocator);
    KInvariant(ktl::status::succeeded(status));
    
    co_return(status);
}

ktl::Awaitable<NTSTATUS>
VerifyAFileAsync(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    NTSTATUS status;
    KBlockFile::SPtr file;

    status = co_await KBlockFile::CreateAsync(FileName,
                                false,
                                KBlockFile::eOpenExisting,
                                file,
                                NULL,
                                Allocator);
    
    co_return(status);
}

ktl::Awaitable<NTSTATUS>
DeleteAFileAsync(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    NTSTATUS status;
    
    status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(FileName, Allocator);
    
    co_return(status);
}
#endif


typedef struct
{
    KStringView ObjectPath;
    NTSTATUS ExpectedStatus;
    KStringView ExpectedPath;
    KStringView ExpectedFilename;
} TESTCASE;

NTSTATUS TestSplitObjectPathInPathAndFilename(
    )
{
    NTSTATUS status;
    const ULONG testCaseCount = 5;
    TESTCASE testCase[testCaseCount] = {

        // Positive test cases
        { L"/", STATUS_SUCCESS, L"/", L"" },
        { L"/Filename", STATUS_SUCCESS, L"/", L"Filename" },
        { L"/Path1/Filename", STATUS_SUCCESS, L"/Path1/", L"Filename" },
        { L"/Path1/Path2/Filename", STATUS_SUCCESS, L"/Path1/Path2/", L"Filename" },

        // Negative test cases
        { L"abcd", STATUS_INVALID_PARAMETER, L"", L""  },       
    };

    for (ULONG i = 0; i < testCaseCount; i++)
    {
        std::wstring path;
        std::wstring filename;

        status = KVolumeNamespace::SplitObjectPathInPathAndFilename(testCase[i].ObjectPath.AsView(),
                                                                    path,
                                                                    filename);
        if (status != testCase[i].ExpectedStatus)
        {
            KTestPrintf("TestSplitObjectPathInPathAndFilename: %s expected status %x, actual status %x\n",
                         Utf16To8((PWCHAR)testCase[i].ObjectPath).c_str(), testCase[i].ExpectedStatus, status);
            expect(false) << fatal;
        }

        if (ktl::status::succeeded(status))
        {
            if (path != testCase[i].ExpectedPath.AsView())
            {
                KTestPrintf("TestSplitObjectPathInPathAndFilename: %s expected path %s, actual path %s\n",
                            Utf16To8((PWCHAR)testCase[i].ObjectPath).c_str(),
                            Utf16To8((PWCHAR)testCase[i].ExpectedPath).c_str(),
                            Utf16To8(path).c_str());
                expect(false) << fatal;
            }

            if (filename != testCase[i].ExpectedFilename.AsView())
            {
                KTestPrintf("TestSplitObjectPathInPathAndFilename: %s expected filename %s, actual filename %s\n",
                            Utf16To8((PWCHAR)testCase[i].ObjectPath).c_str(),
                            Utf16To8((PWCHAR)testCase[i].ExpectedFilename).c_str(),
                            Utf16To8(filename).c_str());
                expect(false) << fatal;
            }
        }
        
    }
    return(STATUS_SUCCESS);
}

NTSTATUS
CreateAFile(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    NTSTATUS status;
    KSynchronizer sync;
    KBlockFile::SPtr file;

    status = KBlockFile::Create(FileName,
                                false,
                                KBlockFile::eCreateAlways,
                                file,
                                sync,
                                NULL,
                                Allocator);
    expect(ktl::status::succeeded(status)) << fatal;
    status = sync.WaitForCompletion();
    expect(ktl::status::succeeded(status)) << fatal;
    
    return(status);
}

NTSTATUS
VerifyAFile(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    NTSTATUS status;
    KSynchronizer sync;
    KBlockFile::SPtr file;

    status = KBlockFile::Create(FileName,
                                false,
                                KBlockFile::eOpenExisting,
                                file,
                                sync,
                                NULL,
                                Allocator);
    expect(ktl::status::succeeded(status)) << fatal;
    status = sync.WaitForCompletion();
    
    return(status);
}

NTSTATUS
DeleteAFile(
    /* [in] */ KWString& FileName,
    /* [in] */ KAllocator& Allocator
    )
{
    NTSTATUS status;
    KSynchronizer sync;
    
    status = KVolumeNamespace::DeleteFileOrDirectory(FileName, Allocator, sync);
    expect(ktl::status::succeeded(status)) << fatal;
    status = sync.WaitForCompletion();
    
    return(status);
}



#if defined(K_UseResumable)
ktl::Awaitable<NTSTATUS>
TestRenameFilesAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ WCHAR* DirPath
    )
{
    //
    // Test 1: Successful rename from A to B, B does not exist, no
    //         overwrite flag set
    //
    {
        NTSTATUS status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);
        
        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        KInvariant(ktl::status::succeeded(fromFile.Status()));
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        KInvariant(ktl::status::succeeded(toFile.Status()));

        status = co_await DeleteAFileAsync(fromFile, Allocator);        
        status = co_await DeleteAFileAsync(toFile, Allocator);
        
        status = co_await CreateAFileAsync(fromFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, false, Allocator, NULL);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        KInvariant(status == STATUS_OBJECT_NAME_NOT_FOUND);

        status = co_await DeleteAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));


        //
        // Now try with the WCHAR version of the api
        //
        status = co_await CreateAFileAsync(fromFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await KVolumeNamespace::RenameFileAsync((PWCHAR)fromFile, (PWCHAR)toFile, false, Allocator, NULL);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        KInvariant(status == STATUS_OBJECT_NAME_NOT_FOUND);

        status = co_await DeleteAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    //
    // Test 2: Successful rename from A to B, B does exist, 
    //         overwrite flag set
    //
    {
        NTSTATUS status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        KInvariant(ktl::status::succeeded(fromFile.Status()));
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        KInvariant(ktl::status::succeeded(toFile.Status()));

        status = co_await CreateAFileAsync(fromFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await CreateAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, true, Allocator, NULL);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        KInvariant(status == STATUS_OBJECT_NAME_NOT_FOUND);

        status = co_await DeleteAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    //
    // Test 3: Successful rename from A to B, B does not exist, 
    //         overwrite flag set
    //
    {
        NTSTATUS status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        KInvariant(ktl::status::succeeded(fromFile.Status()));
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        KInvariant(ktl::status::succeeded(toFile.Status()));

        status = co_await CreateAFileAsync(fromFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, true, Allocator, NULL);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        KInvariant(status == STATUS_OBJECT_NAME_NOT_FOUND);

        status = co_await DeleteAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    //
    // Test 4: Failed rename from A to B, B does exist, 
    //         no overwrite flag set
    //
    {
        NTSTATUS status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        KInvariant(ktl::status::succeeded(fromFile.Status()));
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        KInvariant(ktl::status::succeeded(toFile.Status()));

        status = co_await CreateAFileAsync(fromFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await CreateAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, false, Allocator, NULL);
        KInvariant(status == STATUS_OBJECT_NAME_COLLISION);

        status = co_await VerifyAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(fromFile, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await DeleteAFileAsync(toFile, Allocator);
        KInvariant(ktl::status::succeeded(status));
        
        status = co_await DeleteAFileAsync(fromFile, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    //
    // Test 5: Failed rename from A to B, A does not exist.
    //
    {
        NTSTATUS status;
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        KInvariant(ktl::status::succeeded(fromFile.Status()));
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        KInvariant(ktl::status::succeeded(toFile.Status()));

        status = co_await KVolumeNamespace::RenameFileAsync(fromFile, toFile, false, Allocator, NULL);
        KInvariant(status == STATUS_OBJECT_NAME_NOT_FOUND);
    }
    
    co_return(STATUS_SUCCESS);
}
#endif

NTSTATUS
TestRenameFiles(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ WCHAR* DirPath
    )
{
    //
    // Test 1: Successful rename from A to B, B does not exist, no
    //         overwrite flag set
    //
    {
        NTSTATUS status;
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

        status = KVolumeNamespace::RenameFile(fromFile, toFile, false, Allocator, sync, NULL);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == STATUS_OBJECT_NAME_NOT_FOUND) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;


        //
        // Now try with the WCHAR version of the api
        //
        status = CreateAFile(fromFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = KVolumeNamespace::RenameFile((PWCHAR)fromFile, (PWCHAR)toFile, false, Allocator, sync, NULL);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == STATUS_OBJECT_NAME_NOT_FOUND) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
        
    }

    //
    // Test 2: Successful rename from A to B, B does exist, 
    //         overwrite flag set
    //
    {
        NTSTATUS status;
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

        status = KVolumeNamespace::RenameFile(fromFile, toFile, true, Allocator, sync, NULL);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == STATUS_OBJECT_NAME_NOT_FOUND) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
    }

    //
    // Test 3: Successful rename from A to B, B does not exist, 
    //         overwrite flag set
    //
    {
        NTSTATUS status;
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

        status = KVolumeNamespace::RenameFile(fromFile, toFile, true, Allocator, sync, NULL);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;

        status = VerifyAFile(fromFile, Allocator);
        expect(status == STATUS_OBJECT_NAME_NOT_FOUND) << fatal;

        status = DeleteAFile(toFile, Allocator);
        expect(ktl::status::succeeded(status)) << fatal;
    }

    //
    // Test 4: Failed rename from A to B, B does exist, 
    //         no overwrite flag set
    //
    {
        NTSTATUS status;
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

        status = KVolumeNamespace::RenameFile(fromFile, toFile, false, Allocator, sync, NULL);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(status == STATUS_OBJECT_NAME_COLLISION) << fatal;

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
        NTSTATUS status;
        KSynchronizer sync;     
        KWString fromFile(Allocator, DirPath);
        KWString toFile(Allocator, DirPath);

        fromFile += KVolumeNamespace::PathSeparator;
        fromFile += L"FromFile";
        expect(ktl::status::succeeded(fromFile.Status())) << fatal;
        
        toFile += KVolumeNamespace::PathSeparator;
        toFile += L"ToFile";
        expect(ktl::status::succeeded(toFile.Status())) << fatal;

        status = KVolumeNamespace::RenameFile(fromFile, toFile, false, Allocator, sync, NULL);
        expect(ktl::status::succeeded(status)) << fatal;
        status = sync.WaitForCompletion();
        expect(status == STATUS_OBJECT_NAME_NOT_FOUND) << fatal;
    }
    
    return(STATUS_SUCCESS);
}


NTSTATUS
TestDirectoryOperations()
{
    NTSTATUS status = STATUS_SUCCESS;
    TestContext::SPtr context;
    KAsyncContextBase::CompletionCallback completion;
    KWString volumeName(KtlSystem::GlobalNonPagedAllocator());
    KWString testDirName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring dirName;
    ULONG i;
    KGuid guid;
    KWString guidName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring subDirName;
    KVolumeNamespace::NameArray nameArray;
    ULONG j;
    LONG r;
    KBlockFile::SPtr file;

    KTestPrintf("Starting KVolumeNamespaceTest test\n");

    //
    // Create the test context that will allow this test to just run on this thread.
    //

    status = TestContext::Create(context);

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("could not create test context %x\n", status);
        goto Finish;
    }

    //
    // Bind the completion delegate.
    //

    completion.Bind(context.RawPtr(), &TestContext::Completion);

    volumeName = CurrentDirectory();
    status = volumeName.Status();
    if (!ktl::status::succeeded(status)) {
        KTestPrintf("could not create volume name %x\n", status);
        goto Finish;
    }   

    guid.CreateNew();
    testDirName = guid;

    status = testDirName.Status();

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("could not create test dir name %x\n", status);
        goto Finish;
    }
    
    //
    // Create a new name for a test directory.
    //

    status = KVolumeNamespace::CreateFullyQualifiedName(volumeName, testDirName, dirName);

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("could not create dir name %x\n", status);
        goto Finish;
    }

    //
    // Create the test directory.
    //

    status = KVolumeNamespace::CreateDirectory(dirName, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == STATUS_PENDING) {
        status = context->Wait();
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
            KTestPrintf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateDirectory(subDirName, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == STATUS_PENDING) {
            status = context->Wait();
        }

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create directory %x\n", status);
            goto Finish;
        }

        //
        // Enumerate directory, and make sure that the created sub-directory is there.
        //

        status = KVolumeNamespace::QueryDirectories(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == STATUS_PENDING) {
            status = context->Wait();
        }

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            KTestPrintf("created directory not found\n", status);
            status = STATUS_INVALID_PARAMETER;
            goto Finish;
        }

        //
        // Create file with guid name.
        //

        guid.CreateNew();

        guidName = guid;

        status = guidName.Status();

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KBlockFile::Create(subDirName, false, KBlockFile::eCreateNew, file, completion, NULL,
                KtlSystem::GlobalNonPagedAllocator());

        if (status == STATUS_PENDING) {
            status = context->Wait();
        }

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("create file failed with %x\n", status);
            goto Finish;
        }

        file = NULL;

        //
        // Enumerate directory, and make sure that the created file is there.
        //

        status = KVolumeNamespace::QueryFiles(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == STATUS_PENDING) {
            status = context->Wait();
        }

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            KTestPrintf("created directory not found\n", status);
            status = STATUS_INVALID_PARAMETER;
            goto Finish;
        }
    }

    //
    // Clean up, delete everything.
    //

    status = KVolumeNamespace::QueryFiles(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == STATUS_PENDING) {
        status = context->Wait();
    }

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("query files failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::DeleteFileOrDirectory(subDirName, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == STATUS_PENDING) {
            status = context->Wait();
        }

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    status = KVolumeNamespace::QueryDirectories(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == STATUS_PENDING) {
        status = context->Wait();
    }

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("query directories failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::DeleteFileOrDirectory(subDirName, KtlSystem::GlobalNonPagedAllocator(), completion);

        if (status == STATUS_PENDING) {
            status = context->Wait();
        }

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    //
    // Finally delete the test directory.
    //

    status = KVolumeNamespace::DeleteFileOrDirectory(dirName, KtlSystem::GlobalNonPagedAllocator(), completion);

    if (status == STATUS_PENDING) {
        status = context->Wait();
    }

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("delete test directory failed with %x\n", status);
        goto Finish;
    }


Finish:

    return status;
}

#if defined(K_UseResumable)
ktl::Awaitable<void>
LongPathnameTestAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ WCHAR* DirPath
    )
{
    NTSTATUS status;
    constexpr auto longPath128 = L"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    KWString dirName(Allocator, DirPath);

    //
    // Test 1: Create a directory with a very long path
    //
    {    
        for (ULONG i = 0; i < 8; i++)
        {
            dirName += KVolumeNamespace::PathSeparator;
            dirName += longPath128;     
            KInvariant(ktl::status::succeeded(dirName.Status()));

            status = co_await KVolumeNamespace::CreateDirectoryAsync((LPCWSTR)dirName, Allocator);

            if (! ktl::status::succeeded(status))
            {
                std::string fmtA = Utf16To8((LPCWSTR)dirName);
                printf("\nStatus %x %s %llx \n", static_cast<unsigned>(status), fmtA.c_str(), (ULONGLONG)((LPCWSTR)dirName));
            }
            
            KInvariant(ktl::status::succeeded(status));
        }
    }
    
    KWString fileName(dirName);
    fileName += KVolumeNamespace::PathSeparator;
    fileName += L"filename";
    KInvariant(ktl::status::succeeded(fileName.Status()));

    KWString fileName2(dirName);
    fileName2 += KVolumeNamespace::PathSeparator;
    fileName2 += L"filename2";
    KInvariant(ktl::status::succeeded(fileName2.Status()));

    //
    // Test 2: Create a file within that directory
    //
    {
        status = co_await CreateAFileAsync(fileName, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    //
    // Test 3: Rename file within that long directory and verify new
    //         file
    //
    {
        
        status = co_await KVolumeNamespace::RenameFileAsync((LPCWSTR)fileName, (LPCWSTR)fileName2, false, Allocator, NULL);
        KInvariant(ktl::status::succeeded(status));

        status = co_await VerifyAFileAsync(fileName2, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    //
    // Test 4: Delete file and directory with long names
    //
    {
        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync((LPCWSTR)fileName2, Allocator);
        KInvariant(ktl::status::succeeded(status));

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(dirName, Allocator);
        KInvariant(ktl::status::succeeded(status));
    }

    co_await DeleteDirAsync(DirPath, Allocator);
    co_return;
}

ktl::Awaitable<NTSTATUS>
TestDirectoryOperationsAsync()
{
    NTSTATUS status = STATUS_SUCCESS;
    TestContext::SPtr context;
    KAsyncContextBase::CompletionCallback completion;
    KWString volumeName(KtlSystem::GlobalNonPagedAllocator());
    KWString testDirName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring dirName;
    ULONG i;
    KGuid guid;
    KWString guidName(KtlSystem::GlobalNonPagedAllocator());
    std::wstring subDirName;
    KVolumeNamespace::NameArray nameArray;
    ULONG j;
    LONG r;
    KBlockFile::SPtr file;

    KTestPrintf("Starting KVolumeNamespaceTest Async test\n");

    volumeName = CurrentDirectory();
    status = volumeName.Status();
    if (!ktl::status::succeeded(status)) {
        KTestPrintf("could not create volume name %x\n", status);
        goto Finish;
    }   

    guid.CreateNew();
    testDirName = guid;

    status = testDirName.Status();

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("could not create test dir name %x\n", status);
        goto Finish;
    }
    
    //
    // Create a new name for a test directory.
    //

    status = KVolumeNamespace::CreateFullyQualifiedName(volumeName, testDirName, dirName);

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("could not create dir name %x\n", status);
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
            KTestPrintf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KVolumeNamespace::CreateDirectoryAsync(subDirName, KtlSystem::GlobalNonPagedAllocator());

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create directory %x\n", status);
            goto Finish;
        }

        //
        // Enumerate directory, and make sure that the created sub-directory is there.
        //

        status = co_await KVolumeNamespace::QueryDirectoriesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());
        
        if (!ktl::status::succeeded(status)) {
            KTestPrintf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            KTestPrintf("created directory not found\n", status);
            status = STATUS_INVALID_PARAMETER;
            goto Finish;
        }

        //
        // Create file with guid name.
        //

        guid.CreateNew();

        guidName = guid;

        status = guidName.Status();

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create guid name %x\n", status);
            goto Finish;
        }

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, guidName, subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KBlockFile::CreateAsync(subDirName, false, KBlockFile::eCreateNew, file, NULL,
                KtlSystem::GlobalNonPagedAllocator());

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("create file failed with %x\n", status);
            goto Finish;
        }

        file = NULL;

        //
        // Enumerate directory, and make sure that the created file is there.
        //

        status = co_await KVolumeNamespace::QueryFilesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());

        if (status == STATUS_PENDING) {
            status = context->Wait();
        }

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("query directories failed with %x\n", status);
            goto Finish;
        }

        for (j = 0; j < nameArray.size(); j++) {
            r = nameArray[j].compare(guidName.AsView());
            if (!r) {
                break;
            }
        }

        if (j == nameArray.size()) {
            KTestPrintf("created directory not found\n", status);
            status = STATUS_INVALID_PARAMETER;
            goto Finish;
        }
    }

    //
    // Clean up, delete everything.
    //

    status = co_await KVolumeNamespace::QueryFilesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("query files failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(subDirName, KtlSystem::GlobalNonPagedAllocator());

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    status = co_await KVolumeNamespace::QueryDirectoriesAsync(dirName, nameArray, KtlSystem::GlobalNonPagedAllocator());

    if (!ktl::status::succeeded(status)) {
        KTestPrintf("query directories failed with %x\n", status);
        goto Finish;
    }

    for (i = 0; i < nameArray.size(); i++) {

        status = KVolumeNamespace::CreateFullyQualifiedName(dirName, nameArray[i], subDirName);

        if (!ktl::status::succeeded(status)) {
            KTestPrintf("could not create sub dir name %x\n", status);
            goto Finish;
        }

        status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(subDirName, KtlSystem::GlobalNonPagedAllocator());
        if (!ktl::status::succeeded(status)) {
            KTestPrintf("delete file failed with %x\n", status);
            goto Finish;
        }
    }

    status = co_await KVolumeNamespace::DeleteFileOrDirectoryAsync(dirName, KtlSystem::GlobalNonPagedAllocator());

Finish:

    co_return status;
}
#endif

namespace
{
    const boost::ut::suite<"KVolumeNamespaceIntegration"> tests = []
    {
        using boost::ut::operator""_test;
        "KVolumeNamespaceIntegration/SplitPath"_test = []
        {
            expect(TestSplitObjectPathInPathAndFilename() == STATUS_SUCCESS);
        };
        "KVolumeNamespaceIntegration/JoinPath"_test = []
        {
            std::wstring root(KVolumeNamespace::PathSeparator);
            auto directory = root + L"dir";
            std::wstring actual;
            expect(KVolumeNamespace::CreateFullyQualifiedName(root, L"filename", actual) == STATUS_SUCCESS);
            expect(actual == root + L"filename");
            expect(KVolumeNamespace::CreateFullyQualifiedName(directory, L"filename", actual) == STATUS_SUCCESS);
            expect(actual == directory + KVolumeNamespace::PathSeparator + L"filename");
        };
        "KVolumeNamespaceIntegration/Rename"_test = []
        {
            KtlTestDirectory root;
            auto path = root.path();
            expect(TestRenameFiles(KtlSystem::GlobalNonPagedAllocator(), path.data()) == STATUS_SUCCESS);
        };
        "KVolumeNamespaceIntegration/Directories"_test = []
        {
            expect(ktl::status::succeeded(TestDirectoryOperations()));
        };
#if defined(K_UseResumable)
        "KVolumeNamespaceIntegration/RenameAsync"_test = []
        {
            KtlTestDirectory root;
            auto path = root.path();
            expect(ktl::SyncAwait(TestRenameFilesAsync(KtlSystem::GlobalNonPagedAllocator(), path.data())) == STATUS_SUCCESS);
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
#endif
    };
}
