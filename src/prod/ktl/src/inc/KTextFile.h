/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    KTextFile.h

Abstract:

    The file defines the interface for a simple text file reader.

Author:

    Jeff Havens (jhavens)  30-Mar-2011

--*/

#pragma once
#include <vector>

class KTextFile : public KObject<KTextFile>, public KShared<KTextFile>
{
    K_FORCE_SHARED(KTextFile);

public:

    static
    NTSTATUS
    OpenSynchronous(
        std::wstring_view FileName,
        __in ULONG MaxLineLength,
        __out KTextFile::SPtr& File,
        __in ULONG AllocationTag,
        __in KAllocator* Allocator
        );

    static
    NTSTATUS
    OpenAsynchronous(
        std::wstring_view FileName,
        __in ULONG MaxLineLength,
        __out KTextFile::SPtr& File,
        __in ULONG AllocationTag,
        __in KAllocator* Allocator,
        __in KAsyncContextBase::CompletionCallback Completion,
        __in_opt KAsyncContextBase* const ParentAsync
        );

    BOOLEAN
    EndOfFile() const
    {
        return _Remaining.empty();
    }

    ULONG
    GetCurrentLineNumber()
    {
        return(_LineNumber);
    }

    NTSTATUS ReadLine(std::wstring& line);
    NTSTATUS ReadBinary(std::vector<std::byte>& result);
    NTSTATUS ReadRawBinary(std::vector<std::byte>& result) const;

    static const WCHAR UnicodeBom = 0xFEFF;

private:

    class OpenContext;

    KTextFile(std::wstring buffer, ULONG maxLineLength);
    std::wstring _Buffer;
    std::wstring_view _Remaining;
    ULONG _LineNumber = 0;
    ULONG _MaxLength;

    static const KTagType TagName;
    static const ULONG MaximumFileSize = 10000000;
};
