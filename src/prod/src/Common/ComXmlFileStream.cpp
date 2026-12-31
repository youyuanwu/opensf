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
    auto file = File::open(fileName, {fWrite ? FileMode::Create : FileMode::Open,
        fWrite ? FileAccess::Write : FileAccess::Read, FileShare::Read, FileAttributes::Normal});
    if (!file)
    {
        WriteWarning(TraceType_XmlFileStream, "Open failed: file={0} error={1}", fileName, file.error());
        return ErrorCodeValue::OperationFailed;
    }

    xmlFileStream = make_com<ComXmlFileStream, IStream>(std::move(*file));
    return ErrorCodeValue::Success;
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Read(void * pv, ULONG cb, ULONG * pcbRead)
{
    if (pcbRead) { *pcbRead = 0; }
    if (!pv && cb) { return ComUtility::OnPublicApiReturn(opensf::win32::FromWin32(opensf::win32::NoAccess)); }
    auto count = file_.read({static_cast<std::byte *>(pv), cb});
    if (pcbRead && count) { *pcbRead = static_cast<ULONG>(*count); }
    return ComUtility::OnPublicApiReturn(count.error_or(ErrorCodeValue::Success).ToHResult());
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Write(void const * pv, ULONG cb, ULONG * pcbWritten)
{
    if (pcbWritten) { *pcbWritten = 0; }
    if (!pv && cb) { return ComUtility::OnPublicApiReturn(opensf::win32::FromWin32(opensf::win32::NoAccess)); }
    auto count = file_.write({static_cast<std::byte const *>(pv), cb});
    if (pcbWritten && count) { *pcbWritten = static_cast<ULONG>(*count); }
    return ComUtility::OnPublicApiReturn(count.error_or(ErrorCodeValue::Success).ToHResult());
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

    auto position = file_.seek(distance.QuadPart, method);
    if (position && newPosition) { newPosition->QuadPart = *position; }
    return ComUtility::OnPublicApiReturn(position.error_or(ErrorCodeValue::Success).ToHResult());
}

HRESULT STDMETHODCALLTYPE ComXmlFileStream::Stat(STATSTG * stat, DWORD)
{
    if (!stat) { return ComUtility::OnPublicApiReturn(E_POINTER); }
    auto size = file_.size();
    if (size) { stat->cbSize.QuadPart = *size; }
    return ComUtility::OnPublicApiReturn(size.error_or(ErrorCodeValue::Success).ToHResult());
}
