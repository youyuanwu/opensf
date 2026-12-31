// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/OperationFlags.h"
#include "Common/Environment.h"
#include "ImageStoreTypes.h"
#include "Common/Config.h"
#include "Common/WaitHandle.h"
#include <kfinally.h>
#if defined(PLATFORM_UNIX)
#include <sys/stat.h>
#include <unistd.h>
#endif

#define ONE_MEGABYTE 1024 * 1024

import std;
import opensf.win32.errors;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Management;
using namespace ServiceModel;
using namespace ImageModel;
using namespace ImageStore;
using namespace FileStoreService;

StringLiteral TraceTag("ImageStoreTest");

class FileImageStoreTests
{
protected:
    FileImageStoreTests() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~FileImageStoreTests() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void GenerateFile(std::wstring const & fileName);
    void GenerateLargeFile(std::wstring const & fileName);
    void InitializeTest();

    void DeleteDirectory(std::wstring const & dirName);
    void DeleteFile(std::wstring const & fileName);
    void CleanupFoldersAndFiles();

    static std::wstring GetDirFile1() { return Path::Combine(*Dir1, L"file1"); }
    static std::wstring GetDirFile2() { return Path::Combine(*Dir1, L"file2"); }

    static std::wstring GetDir2() { return Path::Combine(*Dir1, L"dir"); }
    static std::wstring GetDir2File1() { return Path::Combine(GetDir2(), L"file1"); }
    static std::wstring GetDir2File2() { return Path::Combine(GetDir2(), L"file2"); }

    static GlobalString Content;
    static GlobalWString ImageCacheRoot;    
    static GlobalWString StoreDir;
    static GlobalWString Dir1;
    static GlobalWString File1;
    static GlobalWString File2;

    static Global<SecureString> StoreRootUri;
};

GlobalString FileImageStoreTests::Content = make_global<std::string>("Content");
GlobalWString FileImageStoreTests::ImageCacheRoot = make_global<std::wstring>(L"ImageStoreTestImageCache");
GlobalWString FileImageStoreTests::StoreDir = make_global<std::wstring>(L"ImageStoreTestStore");
GlobalWString FileImageStoreTests::Dir1 = make_global<std::wstring>(L"ImageStoreTestDir");
GlobalWString FileImageStoreTests::File1 = make_global<std::wstring>(L"ImageStoreTestFile1");
GlobalWString FileImageStoreTests::File2 = make_global<std::wstring>(L"ImageStoreTestFile2");

Global<SecureString> FileImageStoreTests::StoreRootUri = make_global<SecureString>(L"file:ImageStoreTestStore");

void FileImageStoreTests::GenerateFile(std::wstring const & fileName)
{
    Trace.WriteInfo(TraceTag,
        L"GenerateFile",
        "Creating Directory {0}", 
        Path::GetDirectoryName(fileName));
    Directory::Create2(Path::GetDirectoryName(fileName));
    Trace.WriteInfo(TraceTag,
        L"GenerateFile",
        "Creating file {0}", 
        fileName);
    File f;
    auto error = f.TryOpen(fileName, FileMode::Create, FileAccess::Write, FileShare::None);
    Trace.WriteInfo(TraceTag,
        L"GenerateFile",
        "Opened file {0}:{1}", 
        fileName,
        error);
    expect(error.IsSuccess()) << fatal;

    f.Write(Content->c_str(), (int) Content->size());
    f.Close();
}

void FileImageStoreTests::GenerateLargeFile(std::wstring const & fileName)
{
    int Array[1024];
    Trace.WriteInfo(TraceTag,
        L"GenerateFile",
        "Creating Directory:{0}", 
        Path::GetDirectoryName(fileName));
    Directory::Create2(Path::GetDirectoryName(fileName));
    Trace.WriteInfo(TraceTag,
        L"GenerateFile",
        "Creating file:{0}", 
        fileName);
    for (int i = 0; i < 1024; i++)
    {
        Array[i] = i;
    }
    File f;
    auto error = f.TryOpen(fileName, FileMode::Create, FileAccess::Write, FileShare::None);
    Trace.WriteInfo(TraceTag,
        L"GenerateLargeFile",
        "Opened file {0}:{1}", 
        fileName,
        error);
    expect(error.IsSuccess()) << fatal;

    for (int i = 0; i < 700 * 1024; i++)
    {
        f.Write(Array, sizeof(int) * 1024);
    }
    f.Close();
}

void FileImageStoreTests::DeleteDirectory(std::wstring const & dirName)
{
    if (!Directory::Exists(dirName))
    {
        return;
    }

    auto error = Directory::Delete(dirName, true, true);
    Trace.WriteInfo(TraceTag,
        L"DeleteDirectory",
        "Delete {0} returned {1}",
        dirName,
        error);
    expect(error.IsSuccess()) << fatal;
}

void FileImageStoreTests::DeleteFile(std::wstring const & fileName)
{
    if (!File::Exists(fileName))
    {
        return;
    }

    File::SetAttributes(fileName, Common::FileAttributes::Normal);

    auto error = File::Delete2(fileName);
    Trace.WriteInfo(TraceTag,
        L"DeleteFile",
        "Delete {0} returned {1}",
        fileName,
        error);
    expect(error.IsSuccess()) << fatal;
}

void FileImageStoreTests::CleanupFoldersAndFiles()
{
    DeleteFile(*File1);
    DeleteFile(*File2);
    DeleteDirectory(*ImageCacheRoot);
    DeleteDirectory(*StoreDir);
    DeleteDirectory(*Dir1);
}

void FileImageStoreTests::InitializeTest()
{
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    CleanupFoldersAndFiles();
   
    Trace.WriteInfo(TraceTag,
        L"Initialize",
        "Creating {0}", 
        *StoreDir);

    expect(Directory::Create2(*StoreDir).IsSuccess()) << fatal;
    Trace.WriteInfo(TraceTag,
        L"Initialize",
        "Test Initialized.");
}

namespace FileImageStoreTestSuite
{
struct Cases : FileImageStoreTests
{
    void TestRemoveRemoteContentNoCache();
    void TestRemoveRemoteContentWithCache();
    void RemoveFromReadOnlyStore();
    void TestUploadContentWithCache();
    void UploadFromReadOnlyWorkingDirectory();
    void TestUploadContentNoCache();
    void TestDownloadContentWithCacheEcho();
    void TestDownloadContentWithCacheMultipleObjects();
    void TestDownloadContentWithCache12LeveDir();
    void TestDownloadContentWithCache();
    void TestDownloadContentNoCache();
    void TestEchoReDownload();
    void TestEchoReUpload();
    void TestParallelUploads();
    void TestParallelUploadsAndDownloads();
    void TestParallelDownloadArchive();
};

void Cases::TestRemoveRemoteContentNoCache()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestRemoveRemoteContentNoCache",
        "Start Test");
    InitializeTest();

    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
    GenerateFile(Path::Combine(*StoreDir, *File1));
    expect(File::Exists(Path::Combine(*StoreDir, *File1))) << fatal;
    expect(imageStoreUPtr->RemoveRemoteContent(*File1).IsSuccess()) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File1)))) << fatal;

    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    GenerateFile(Path::Combine(*StoreDir, *File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));
    std::vector<std::wstring> objects;
    objects.push_back(*File1);

    std::wstring dir2 = FileImageStoreTests::GetDir2();
    objects.push_back(dir2);

    expect(File::Exists(Path::Combine(*StoreDir, *File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(imageStoreUPtr->RemoveRemoteContent(objects).IsSuccess()) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File1)))) << fatal;
}

void Cases::TestRemoveRemoteContentWithCache()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestRemoveRemoteContentWithCache",
        "Start Test");
    InitializeTest();

    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, *ImageCacheRoot);
    GenerateFile(Path::Combine(*StoreDir, *File1));
    GenerateFile(Path::Combine(*ImageCacheRoot, *File1));
    expect(File::Exists(Path::Combine(*StoreDir, *File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, *File1))) << fatal;
    expect(imageStoreUPtr->RemoveRemoteContent(*File1).IsSuccess()) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, *File1)))) << fatal;

    GenerateFile(Path::Combine(*StoreDir, *File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));
    GenerateFile(Path::Combine(*ImageCacheRoot, *File1));
    GenerateFile(Path::Combine(*ImageCacheRoot, dir2File1));
    GenerateFile(Path::Combine(*ImageCacheRoot, dir2File2));
    std::vector<std::wstring> objects;
    objects.push_back(*File1);

    std::wstring dir2 = FileImageStoreTests::GetDir2();
    objects.push_back(dir2);

    expect(File::Exists(Path::Combine(*StoreDir, *File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, *File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File2))) << fatal;
    expect(imageStoreUPtr->RemoveRemoteContent(objects).IsSuccess()) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File2)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, *File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dir2File2)))) << fatal;
}

void Cases::TestUploadContentWithCache()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestUploadContentWithCache",
        "Start Test");
    InitializeTest();
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, *ImageCacheRoot);

    std::wstring dirFile1 = FileImageStoreTests::GetDirFile1();
    std::wstring dirFile2 = FileImageStoreTests::GetDirFile2();

    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    GenerateFile(dir2File1);
    GenerateFile(dir2File2);

    std::wstring dir2 = FileImageStoreTests::GetDir2();

    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File2)))) << fatal;
    expect(imageStoreUPtr->UploadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File2))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dir2File2)))) << fatal;

    InitializeTest();
    GenerateFile(dir2File1);
    GenerateFile(dir2File2);
    GenerateFile(dirFile1);
    GenerateFile(dirFile2);

    GenerateFile(*File1);
    GenerateFile(*File2);
    std::vector<std::wstring> objects;
    objects.push_back(*Dir1);
    objects.push_back(*File1);
    objects.push_back(*File2);

    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File2)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dirFile1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dirFile2)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File2)))) << fatal;
    expect(imageStoreUPtr->UploadContent(objects, objects, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File2))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dirFile1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dirFile2))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, *File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, *File2))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dir2File2)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dirFile1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, dirFile2)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, *File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*ImageCacheRoot, *File2)))) << fatal;
}

#if defined(PLATFORM_UNIX)
void Cases::RemoveFromReadOnlyStore()
{
    InitializeTest();
    ImageStoreUPtr store;
    expect(ImageStoreFactory::CreateImageStore(store, StoreRootUri, 1).IsSuccess()) << fatal;
    auto const path = Path::Combine(*StoreDir, *File1);
    GenerateFile(path);
    auto const directory = StringUtility::Utf16ToUtf8(*StoreDir);
    expect(::chmod(directory.c_str(), 0500) == 0) << fatal;
    auto restorePermissions = __MakeKFinally([&] { ::chmod(directory.c_str(), 0700); });
    if (::access(directory.c_str(), W_OK) == 0) return; // Privileged users can still unlink.

    expect(store->RemoveRemoteContent(*File1).IsError(ErrorCodeValue::AccessDenied));
    expect(File::Exists(path));
}

void Cases::UploadFromReadOnlyWorkingDirectory()
{
    InitializeTest();
    auto const original = Directory::GetCurrentDirectory();
    auto const source = Path::Combine(original, GetDirFile1());
    auto const store = Path::Combine(original, *StoreDir);
    GenerateFile(source);

    ImageStoreUPtr imageStore;
    expect(ImageStoreFactory::CreateImageStore(imageStore, SecureString(L"file:" + store), 1).IsSuccess()) << fatal;
    auto const readOnly = StringUtility::Utf16ToUtf8(*ImageCacheRoot);
    expect(::mkdir(readOnly.c_str(), 0500) == 0) << fatal;
    Directory::SetCurrentDirectory(*ImageCacheRoot);
    auto restoreDirectory = __MakeKFinally([&] { Directory::SetCurrentDirectory(original); });

    expect(imageStore->UploadContent(*File1, source, TimeSpan::FromSeconds(5), CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(Path::Combine(store, *File1)));
}
#endif

void Cases::TestUploadContentNoCache()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestUploadContentNoCache",
        "Start Test");
    InitializeTest();
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");

    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    GenerateFile(dir2File1);
    GenerateFile(dir2File2);

    std::wstring dir2 = FileImageStoreTests::GetDir2();

    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File2)))) << fatal;
    expect(imageStoreUPtr->UploadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File2))) << fatal;

    InitializeTest();
    GenerateFile(dir2File1);
    GenerateFile(dir2File2);

    std::wstring dirFile1 = FileImageStoreTests::GetDirFile1();
    std::wstring dirFile2 = FileImageStoreTests::GetDirFile2();

    GenerateFile(dirFile1);
    GenerateFile(dirFile2);

    GenerateFile(*File1);
    GenerateFile(*File2);
    std::vector<std::wstring> objects;
    objects.push_back(*Dir1);
    objects.push_back(*File1);
    objects.push_back(*File2);

    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dir2File2)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dirFile1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, dirFile2)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File1)))) << fatal;
    expect(!(File::Exists(Path::Combine(*StoreDir, *File2)))) << fatal;
    expect(imageStoreUPtr->UploadContent(objects, objects, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dir2File2))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dirFile1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, dirFile2))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, *File1))) << fatal;
    expect(File::Exists(Path::Combine(*StoreDir, *File2))) << fatal;
}

void Cases::TestDownloadContentWithCacheEcho()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestDownloadContentWithCacheEcho",
        "Start Test");
    // Download a directory (2 level deep) with echo
    InitializeTest();    
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, *ImageCacheRoot);

    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));

    std::wstring dir2 = FileImageStoreTests::GetDir2();

    expect(!(File::Exists(dir2File1))) << fatal;
    expect(!(File::Exists(dir2File2))) << fatal;
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dir2File2))) << fatal;

    // Delete store and delete edit copied files and then copy from cache. (To ensure it does copy from cache.)
    expect(Directory::Delete(*StoreDir, true).IsSuccess()) << fatal;
    expect(Directory::Delete(dir2, true).IsSuccess()) << fatal;
    File::Delete(dir2File1, NOTHROW());
    GenerateFile(dir2File1);
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;

    // Recreate the store (not the copied local version) and redownload to ensure it works.
    expect(Directory::Create2(*StoreDir).IsSuccess()) << fatal;
    expect(Directory::Delete(*ImageCacheRoot, true).IsSuccess()) << fatal;
    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;

    // Delete cache and make sure it is being copied from store.
    expect(Directory::Delete(dir2, true).IsSuccess()) << fatal;
    expect(Directory::Delete(Path::Combine(*ImageCacheRoot, dir2), true).IsSuccess()) << fatal;
    File::Delete(dir2File1, NOTHROW());
    GenerateFile(dir2File1);
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;

    // Delete store and delete copied directory and then copy from cache. (To ensure it does copy from cache.)
    expect(Directory::Delete(*StoreDir, true).IsSuccess()) << fatal;
    expect(Directory::Delete(dir2, true).IsSuccess()) << fatal;
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;
}

void Cases::TestDownloadContentWithCacheMultipleObjects()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestDownloadContentWithCacheMultipleObjects",
        "Start Test");
    InitializeTest();
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, *ImageCacheRoot);
    
    std::wstring dirFile1 = FileImageStoreTests::GetDirFile1();
    std::wstring dirFile2 = FileImageStoreTests::GetDirFile2();
    
    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));
    GenerateFile(Path::Combine(*StoreDir, dirFile1));
    GenerateFile(Path::Combine(*StoreDir, dirFile2));
    GenerateFile(Path::Combine(*StoreDir, *File1));
    GenerateFile(Path::Combine(*StoreDir, *File2));
    std::vector<std::wstring> objects;
    objects.push_back(*Dir1);
    objects.push_back(*File1);
    objects.push_back(*File2);

    expect(!(File::Exists(dir2File1))) << fatal;
    expect(!(File::Exists(dir2File2))) << fatal;
    expect(!(File::Exists(dirFile1))) << fatal;
    expect(!(File::Exists(dirFile2))) << fatal;
    expect(!(File::Exists(*File1))) << fatal;
    expect(!(File::Exists(*File2))) << fatal;
    expect(imageStoreUPtr->DownloadContent(objects, objects, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;
    expect(File::Exists(dirFile1)) << fatal;
    expect(File::Exists(dirFile2)) << fatal;
    expect(File::Exists(*File1)) << fatal;
    expect(File::Exists(*File2)) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dir2File2))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dirFile1))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dirFile2))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, *File1))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, *File2))) << fatal;
}

void Cases::TestDownloadContentWithCache12LeveDir()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestDownloadContentWithCache12LeveDir",
        "Start Test");
    // Download directory 12 level deep.
    InitializeTest();
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, *ImageCacheRoot);

    std::wstring dir12File1 = Path::Combine(*Dir1, L"dir");
    for (int i = 0; i < 10; ++i)
    {
        dir12File1 = Path::Combine(dir12File1, L"dir");
    }

    dir12File1 = Path::Combine(dir12File1, L"file1");

    GenerateFile(Path::Combine(*StoreDir, dir12File1));
    expect(imageStoreUPtr->DownloadContent(dir12File1, dir12File1, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir12File1)) << fatal;
    expect(Directory::Delete(*Dir1, true).IsSuccess()) << fatal;
}

void Cases::TestDownloadContentWithCache()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestDownloadContentWithCache",
        "Start Test");
    // Download a directory (2 level deep);
    InitializeTest();
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, *ImageCacheRoot);

    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));

    std::wstring dir2 = FileImageStoreTests::GetDir2();

    expect(!(File::Exists(dir2File1))) << fatal;
    expect(!(File::Exists(dir2File2))) << fatal;
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dir2File1))) << fatal;
    expect(File::Exists(Path::Combine(*ImageCacheRoot, dir2File2))) << fatal;

    // Delete store and delete copied directory and then copy from cache. (To ensure it does copy from cache.)
    expect(Directory::Delete(*StoreDir, true).IsSuccess()) << fatal;
    expect(Directory::Delete(dir2, true).IsSuccess()) << fatal;
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;

    // Recreate the store (not the copied local version) and re-download to ensure it works.
    // We have to delete the Cache too else copy will be from the cache.
    expect(Directory::Create2(*StoreDir).IsSuccess()) << fatal;
    expect(Directory::Delete(*ImageCacheRoot, true).IsSuccess()) << fatal;

    std::wstring storeDirDir2File1 = Path::Combine(*StoreDir, dir2File1);
    GenerateFile(storeDirDir2File1);
    
    std::wstring storeDirDir2File2 = Path::Combine(*StoreDir, dir2File2);
    GenerateFile(storeDirDir2File2);

    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;

    DateTime sourceTime, destTime;
    expect(File::GetLastWriteTime(dir2File1, sourceTime).IsSuccess()) << fatal;
    expect(File::GetLastWriteTime(storeDirDir2File1, destTime).IsSuccess()) << fatal;

#if !defined(PLATFORM_UNIX)
    expect(sourceTime == destTime) << fatal;
#endif

    expect(File::GetLastWriteTime(dir2File2, sourceTime).IsSuccess()) << fatal;
    expect(File::GetLastWriteTime(storeDirDir2File2, destTime).IsSuccess()) << fatal;

#if !defined(PLATFORM_UNIX)
    expect(sourceTime == destTime) << fatal;
#endif

    // Delete store and delete copied directory and then copy from cache. (To ensure it does copy from cache.)
    expect(Directory::Delete(*StoreDir, true).IsSuccess()) << fatal;
    expect(Directory::Delete(dir2, true).IsSuccess()) << fatal;
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;

    // Overwrite from the cache.
    expect(Directory::Delete(dir2, true).IsSuccess()) << fatal;
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;
}

void Cases::TestDownloadContentNoCache()
{
    Trace.WriteInfo(
        TraceTag,
        L"TestDownloadContentNoCache",
        "Start Test");
    InitializeTest();
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
    
    std::wstring dirFile1 = Path::Combine(*Dir1, L"file1");
    std::wstring dirFile2 = Path::Combine(*Dir1, L"file2");

    std::wstring dir2File1 = FileImageStoreTests::GetDir2File1();
    std::wstring dir2File2 = FileImageStoreTests::GetDir2File2();

    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));

    std::wstring dir2 = FileImageStoreTests::GetDir2();

    expect(!(File::Exists(dir2File1))) << fatal;
    expect(!(File::Exists(dir2File2))) << fatal;
    expect(imageStoreUPtr->DownloadContent(dir2, dir2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;
    
    InitializeTest();
    GenerateFile(Path::Combine(*StoreDir, dir2File1));
    GenerateFile(Path::Combine(*StoreDir, dir2File2));
    GenerateFile(Path::Combine(*StoreDir, dirFile1));
    GenerateFile(Path::Combine(*StoreDir, dirFile2));
    GenerateFile(Path::Combine(*StoreDir, *File1));
    GenerateFile(Path::Combine(*StoreDir, *File2));
    std::vector<std::wstring> objects;
    objects.push_back(*Dir1);
    objects.push_back(*File1);
    objects.push_back(*File2);

    expect(!(File::Exists(dir2File1))) << fatal;
    expect(!(File::Exists(dir2File2))) << fatal;
    expect(!(File::Exists(dirFile1))) << fatal;
    expect(!(File::Exists(dirFile2))) << fatal;
    expect(!(File::Exists(*File1))) << fatal;
    expect(!(File::Exists(*File2))) << fatal;
    expect(imageStoreUPtr->DownloadContent(objects, objects, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(dir2File1)) << fatal;
    expect(File::Exists(dir2File2)) << fatal;
    expect(File::Exists(dirFile1)) << fatal;
    expect(File::Exists(dirFile2)) << fatal;
    expect(File::Exists(*File1)) << fatal;
    expect(File::Exists(*File2)) << fatal;
}

void Cases::TestEchoReDownload()
{
    InitializeTest();
    std::wstring storeFilePath = Path::Combine(*StoreDir, *File1);
    GenerateFile(storeFilePath);
    File::SetAttributes(storeFilePath, Common::FileAttributes::ReadOnly);
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
    expect(imageStoreUPtr->DownloadContent(*File1, *File1, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(*File1)) << fatal;
    expect(imageStoreUPtr->DownloadContent(*File1, *File1, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(*File1)) << fatal;
    File::SetAttributes(*File1, Common::FileAttributes::Normal);
    File::SetAttributes(storeFilePath, Common::FileAttributes::Normal);
}

void Cases::TestEchoReUpload()
{
    InitializeTest();
    std::wstring storeFilePath = Path::Combine(*StoreDir, *File1);
    GenerateFile(*File1);
    File::SetAttributes(*File1, Common::FileAttributes::ReadOnly);
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
    expect(imageStoreUPtr->UploadContent(*File1, *File1, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(storeFilePath)) << fatal;
    expect(imageStoreUPtr->UploadContent(*File1, *File1, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Echo).IsSuccess()) << fatal;
    expect(File::Exists(storeFilePath)) << fatal;
    File::SetAttributes(*File1, Common::FileAttributes::Normal);
    File::SetAttributes(storeFilePath, Common::FileAttributes::Normal);
}

void Cases::TestParallelUploads()
{
    InitializeTest();
    GenerateLargeFile(*File1);
    File::SetAttributes(*File1, Common::FileAttributes::ReadOnly);
    GenerateLargeFile(*File2);
    File::SetAttributes(*File2, Common::FileAttributes::ReadOnly);
    Common::AutoResetEvent eventToSet;
    bool otherThreadUploadSucceeded = false;
    bool thisThreadUploadSucceeded = false;
    Threadpool::Post([&eventToSet, &otherThreadUploadSucceeded]() { 
        ImageStoreUPtr imageStoreUPtr;
        std::wstring storeFilePath = Path::Combine(*StoreDir, *File1);
        ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
        otherThreadUploadSucceeded = imageStoreUPtr->UploadContent(*File1, *File1, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess();
        if (otherThreadUploadSucceeded)
        {
            expect(File::Exists(storeFilePath)) << fatal;
        }
        eventToSet.Set();
    });
    std::wstring storeFilePath = Path::Combine(*StoreDir, *File1);
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
    thisThreadUploadSucceeded = imageStoreUPtr->UploadContent(*File1, *File2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess();
    if (thisThreadUploadSucceeded)
    {
        expect(File::Exists(storeFilePath)) << fatal;
    }
    eventToSet.WaitOne();
    expect(otherThreadUploadSucceeded != thisThreadUploadSucceeded) << fatal;
    expect(File::Exists(storeFilePath)) << fatal;
    expect(imageStoreUPtr->UploadContent(*File1, *File2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(storeFilePath)) << fatal;
    File::SetAttributes(*File2, Common::FileAttributes::Normal);
    File::SetAttributes(*File1, Common::FileAttributes::Normal);
    File::SetAttributes(storeFilePath, Common::FileAttributes::Normal);
}

void Cases::TestParallelUploadsAndDownloads()
{
    InitializeTest();
    GenerateLargeFile(*File1);
    File::SetAttributes(*File1, Common::FileAttributes::ReadOnly);
    
    Common::AutoResetEvent eventToSet;
    Common::AutoResetEvent startParallelDownload;
    
    Threadpool::Post([&eventToSet, &startParallelDownload]() { 
        ImageStoreUPtr imageStoreUPtr;
        ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
        expect(error.IsSuccess()) << fatal;

        startParallelDownload.Set();        
        
        expect(imageStoreUPtr->UploadContent(*File1, *File1, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;

        std::wstring storeFilePath = Path::Combine(*StoreDir, *File1);
        expect(File::Exists(storeFilePath)) << fatal;

        eventToSet.Set();
    }); 
    
    ImageStoreUPtr imageStoreUPtr;
    ErrorCode error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, StoreRootUri, 1, L"");
    expect(error.IsSuccess()) << fatal;
        
    startParallelDownload.WaitOne();
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    
    expect(!(imageStoreUPtr->DownloadContent(*File1, *File2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess())) << fatal;
    eventToSet.WaitOne();
    expect(imageStoreUPtr->DownloadContent(*File1, *File2, ServiceModelConfig::GetConfig().MaxFileOperationTimeout, CopyFlag::Overwrite).IsSuccess()) << fatal;
    expect(File::Exists(*File1)) << fatal;

    std::wstring storeFilePath = Path::Combine(*StoreDir, *File1);

    File::SetAttributes(*File1, Common::FileAttributes::Normal);
    File::SetAttributes(*File2, Common::FileAttributes::Normal);
    File::SetAttributes(storeFilePath, Common::FileAttributes::Normal);
}

void Cases::TestParallelDownloadArchive()
{
    InitializeTest();

    auto srcDirName = L"srcDir";
    auto srcDir = Path::Combine(*StoreDir, srcDirName);

    auto destRoot = *Dir1;
    auto destDir = Path::Combine(destRoot, L"destDir");

    int fileCount = 100;
    auto fileNamePrefix = L"testfile";

    for (auto ix=0; ix<fileCount; ++ix)
    {
        auto srcFile = Path::Combine(srcDir, wformatString("{0}{1}", fileNamePrefix, ix));

        GenerateFile(srcFile);
        File::SetAttributes(srcFile, Common::FileAttributes::ReadOnly);
    }

    auto srcZip = ImageModelUtility::GetSubPackageArchiveFileName(srcDir);
    auto error = Directory::CreateArchive(srcDir, srcZip);
    expect(error.IsSuccess()) << fatal;

    auto operationCount = 20;
    Common::ManualResetEvent downloadEvent;
    Common::atomic_long pendingCount(operationCount);
    
    for (auto ix=0; ix<operationCount; ++ix)
    {
        Threadpool::Post([&downloadEvent, &pendingCount, &srcDirName, &destDir]() 
        { 
            ImageStoreUPtr imageStoreUPtr;
            auto error = ImageStoreFactory::CreateImageStore(imageStoreUPtr, *StoreRootUri, 1, *ImageCacheRoot);
            expect(error.IsSuccess()) << fatal;

            bool retry = false;

            do
            {
                error = imageStoreUPtr->DownloadContent(
                    srcDirName,
                    destDir,
                    ServiceModelConfig::GetConfig().MaxFileOperationTimeout, 
                    L"", // remote checksum
                    L"", // expected checkum
                    true, // refresh cache
                    CopyFlag::Overwrite,
                    false, // local store layout only
                    true); // check for archive

                retry = (error.IsWin32Error(opensf::win32::SharingViolation) || error.IsError(ErrorCodeValue::OperationFailed) || error.IsError(ErrorCodeValue::SharingAccessLockViolation));

                if (retry)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }

            } while (retry);
            
            Trace.WriteInfo(TraceTag, "DownloadContent({0}, {1}): {2}", srcDirName, destDir, error);

            expect(error.IsSuccess()) << fatal;

            if (--pendingCount == 0)
            {
                downloadEvent.Set();
            }
        }); 
    }
    
    downloadEvent.WaitOne();

    for (auto ix=0; ix<fileCount; ++ix)
    {
        auto srcFile = Path::Combine(srcDir, wformatString("{0}{1}", fileNamePrefix, ix));
        expect(File::Exists(srcFile)) << fatal;
        // Delete the files after validation
        DeleteFile(srcFile);
    }
    
    for (auto ix=0; ix<fileCount; ++ix)
    {
        auto destFile = Path::Combine(destDir, wformatString("{0}{1}", fileNamePrefix, ix));
        expect(File::Exists(destFile)) << fatal;
        DeleteFile(destFile);
    }

    // Cleanup directories specific to this test
    DeleteDirectory(srcDir);
    DeleteDirectory(destDir);
}

static const boost::ut::suite<"FileImageStoreTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    using boost::ut::operator/;
    "FileImageStoreTestSuite/TestRemoveRemoteContentNoCache"_test = [] { Cases().TestRemoveRemoteContentNoCache(); };
    "FileImageStoreTestSuite/TestRemoveRemoteContentWithCache"_test = [] { Cases().TestRemoveRemoteContentWithCache(); };
    "FileImageStoreTestSuite/TestUploadContentWithCache"_test = [] { Cases().TestUploadContentWithCache(); };
#if defined(PLATFORM_UNIX)
    "FileImageStoreTestSuite/RemoveFromReadOnlyStore"_test = [] { Cases().RemoveFromReadOnlyStore(); };
    "FileImageStoreTestSuite/UploadFromReadOnlyWorkingDirectory"_test = [] { Cases().UploadFromReadOnlyWorkingDirectory(); };
#endif
    "FileImageStoreTestSuite/TestUploadContentNoCache"_test = [] { Cases().TestUploadContentNoCache(); };
    "FileImageStoreTestSuite/TestDownloadContentWithCacheEcho"_test = [] { Cases().TestDownloadContentWithCacheEcho(); };
    "FileImageStoreTestSuite/TestDownloadContentWithCacheMultipleObjects"_test = [] { Cases().TestDownloadContentWithCacheMultipleObjects(); };
    "FileImageStoreTestSuite/TestDownloadContentWithCache12LeveDir"_test = [] { Cases().TestDownloadContentWithCache12LeveDir(); };
    "FileImageStoreTestSuite/TestDownloadContentWithCache"_test = [] { Cases().TestDownloadContentWithCache(); };
    "FileImageStoreTestSuite/TestDownloadContentNoCache"_test = [] { Cases().TestDownloadContentNoCache(); };
    "FileImageStoreTestSuite/TestEchoReDownload"_test = [] { Cases().TestEchoReDownload(); };
    "FileImageStoreTestSuite/TestEchoReUpload"_test = [] { Cases().TestEchoReUpload(); };
    boost::ut::tag("manual") / "FileImageStoreTestSuite/TestParallelUploads"_test = [] { Cases().TestParallelUploads(); };
    boost::ut::tag("manual") / "FileImageStoreTestSuite/TestParallelUploadsAndDownloads"_test = [] { Cases().TestParallelUploadsAndDownloads(); };
    "FileImageStoreTestSuite/TestParallelDownloadArchive"_test = [] { Cases().TestParallelDownloadArchive(); };
};
}

bool FileImageStoreTests::TestSetup()
{
    Trace.WriteNoise(TraceTag, "++ Start test");
    // load tracing configuration
    Config cfg;
    Common::TraceProvider::LoadConfiguration(cfg);
    return true;
}

bool FileImageStoreTests::TestCleanup()
{
    CleanupFoldersAndFiles();
    Trace.WriteNoise(TraceTag, "++ Test Complete");
    return true;
}
