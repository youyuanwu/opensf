// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComXmlFileStream.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.tracing;

using namespace Common;

StringLiteral const TraceType_XmlFileStream = "XmlFileStream";

ComXmlFileStream::ComXmlFileStream(File && file) : file_(std::move(file))
{
}

ErrorCode ComXmlFileStream::Open(std::wstring fileName, bool fWrite, ComPointer<IStream> & xmlFileStream)
{
    File file;
    auto error = file.TryOpen(fileName, fWrite ? FileMode::Create : FileMode::Open,
        fWrite ? FileAccess::Write : FileAccess::Read, FileShare::Read, FileAttributes::Normal);
    if (!error.IsSuccess())
    {
        WriteWarning(TraceType_XmlFileStream, "Open failed: file={0} error={1}", fileName, error);
        return ErrorCodeValue::OperationFailed;
    }

    xmlFileStream = make_com<ComXmlFileStream, IStream>(std::move(file));
    return ErrorCodeValue::Success;
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Read(void * pv, ULONG cb, ULONG * pcbRead)
{
    Win32ULong count = 0;
    auto error = file_.TryRead2(pv, static_cast<int>(std::min<ULONG>(cb, std::numeric_limits<int>::max())), count);
    if (pcbRead) { *pcbRead = count; }
    return ComUtility::OnPublicApiReturn(error.ToHResult());
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Write(void const * pv, ULONG cb, ULONG * pcbWritten)
{
    Win32ULong count = 0;
    auto error = file_.TryWrite2(pv, static_cast<int>(std::min<ULONG>(cb, std::numeric_limits<int>::max())), count);
    if (pcbWritten) { *pcbWritten = count; }
    return ComUtility::OnPublicApiReturn(error.ToHResult());
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Seek(LARGE_INTEGER distance, DWORD origin, ULARGE_INTEGER * newPosition)
{
    SeekOrigin::Enum method;
    switch (origin)
    {
    case STREAM_SEEK_SET: method = SeekOrigin::Begin; break;
    case STREAM_SEEK_CUR: method = SeekOrigin::Current; break;
    case STREAM_SEEK_END: method = SeekOrigin::End; break;
    default: return ComUtility::OnPublicApiReturn(opensf::win32::InvalidFunction);
    }

    std::int64_t position;
    auto error = file_.TrySeek(distance.QuadPart, method, position);
    if (error.IsSuccess() && newPosition) { newPosition->QuadPart = position; }
    return ComUtility::OnPublicApiReturn(error.ToHResult());
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Stat(STATSTG * stat, DWORD)
{
    if (!stat) { return ComUtility::OnPublicApiReturn(E_POINTER); }
    std::int64_t size;
    auto error = file_.GetSize(size);
    if (error.IsSuccess()) { stat->cbSize.QuadPart = size; }
    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
