// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComXmlFileStream.h"
#include <ktl.h>
#include <stddef.h>
#include <unistd.h>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/File.h"
#include "Common/File.Linux.h"
#include "Common/StringLiteral.h"

import std;
import opensf.os.error;
import opensf.common.tracing;

using namespace std;
using namespace Common;

StringLiteral const TraceType_XmlFileStream = "XmlFileStream";

ComXmlFileStream::ComXmlFileStream(HANDLE hFile) 
    : hFile_(hFile)
{
    hFile_ = hFile;
}

ComXmlFileStream::~ComXmlFileStream()
{
    if (hFile_ != opensf::win32::InvalidHandleValue)
    {
#if !defined(PLATFORM_UNIX)
        ::CloseHandle(hFile_);
#else
        close((int)hFile_);
#endif
    }
}

Common::ErrorCode ComXmlFileStream::Open(
    std::wstring fileName, 
    bool fWrite, 
    /* [out] */ ComPointer<IStream> & xmlFileStream)
{
    HANDLE hFile = ::CreateFileW(
        fileName.c_str(), 
        fWrite ? Common::FileAccess::Write : Common::FileAccess::Read,
        Common::FileShare::Read,
        NULL, 
        fWrite ? FileMode::Create : FileMode::Open, Common::FileAttributes::Normal,
        NULL);

    if (hFile == opensf::win32::InvalidHandleValue)
    {
        WriteWarning(
            TraceType_XmlFileStream,
            "CreateFileW failed: file={0} error={1}",
            fileName,
            opensf::os::last_error());

        return ErrorCode(ErrorCodeValue::OperationFailed);
    }

    try
    {
        xmlFileStream = make_com<ComXmlFileStream, IStream>(hFile);
    }
    catch(...)
    {
#if !defined(PLATFORM_UNIX)
        ::CloseHandle(hFile);
#else
        close((int)hFile);
#endif
        throw;
    }

    return ErrorCode(ErrorCodeValue::Success);
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Read(void* pv, ULONG cb, ULONG* pcbRead)
{
    BOOL rc = ::ReadFile(hFile_, pv, cb, pcbRead, NULL);
    if (rc)
    {
        return ComUtility::OnPublicApiReturn(S_OK);
    }
    else
    {
        auto error = opensf::os::last_error();
        WriteWarning(
            TraceType_XmlFileStream,
            "ReadFile failed {0}",
            error);

        return ComUtility::OnPublicApiReturn(opensf::win32::FromWin32(error));
    }
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Write(void const* pv, ULONG cb, ULONG* pcbWritten)
{
    BOOL rc = WriteFile(hFile_, pv, cb, pcbWritten, NULL);
    if (rc)
    {
        return ComUtility::OnPublicApiReturn(S_OK);
    }
    else
    {
        auto error = opensf::os::last_error();
        WriteWarning(
            TraceType_XmlFileStream,
            "WriteFile failed {0}",
            error);

        return ComUtility::OnPublicApiReturn(opensf::win32::FromWin32(error));
    }
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Seek(
    LARGE_INTEGER liDistanceToMove, 
    DWORD dwOrigin,
    ULARGE_INTEGER* lpNewFilePointer)
{ 
    DWORD dwMoveMethod;

    switch(dwOrigin)
    {
    case STREAM_SEEK_SET:
        dwMoveMethod = SeekOrigin::Begin;
        break;
    case STREAM_SEEK_CUR:
        dwMoveMethod = SeekOrigin::Current;
        break;
    case STREAM_SEEK_END:
        dwMoveMethod = SeekOrigin::End;
        break;
    default:   
        return ComUtility::OnPublicApiReturn(opensf::win32::InvalidFunction);
        break;
    }

    if (::SetFilePointerEx(hFile_, liDistanceToMove, (PLARGE_INTEGER) lpNewFilePointer,
        dwMoveMethod) == 0)
    {
         auto error = opensf::os::last_error();
         WriteWarning(
            TraceType_XmlFileStream,
            "SetFilePointerEx failed {0}",
            error);

        return ComUtility::OnPublicApiReturn(opensf::win32::FromWin32(error));
    }
    else
    {
        return ComUtility::OnPublicApiReturn(S_OK);
    }
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Stat(STATSTG* pStatstg, DWORD ) 
{
    if (::GetFileSizeEx(hFile_, (PLARGE_INTEGER) &pStatstg->cbSize) == 0)
    {
        auto error = opensf::os::last_error();
            WriteWarning(
            TraceType_XmlFileStream,
            "GetFileSizeEx failed {0}",
            error);

        return ComUtility::OnPublicApiReturn(opensf::win32::FromWin32(error));
    }
    else
    {
        return ComUtility::OnPublicApiReturn(S_OK);
    }
}
