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
    ktl::StatusCode
    OpenSynchronous(
        std::wstring_view FileName,
        std::uint32_t MaxLineLength,
        KTextFile::SPtr& File,
        std::uint32_t AllocationTag,
        KAllocator* Allocator
        );

    static
    ktl::StatusCode
    OpenAsynchronous(
        std::wstring_view FileName,
        std::uint32_t MaxLineLength,
        KTextFile::SPtr& File,
        std::uint32_t AllocationTag,
        KAllocator* Allocator,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync
        );

    std::uint8_t
    EndOfFile() const
    {
        return _Remaining.empty();
    }

    std::uint32_t
    GetCurrentLineNumber()
    {
        return(_LineNumber);
    }

    ktl::StatusCode ReadLine(std::wstring& line);
    ktl::StatusCode ReadBinary(std::vector<std::byte>& result);
    ktl::StatusCode ReadRawBinary(std::vector<std::byte>& result) const;

    static const wchar_t UnicodeBom = 0xFEFF;

private:

    class OpenContext;

    KTextFile(std::wstring buffer, std::uint32_t maxLineLength);
    std::wstring _Buffer;
    std::wstring_view _Remaining;
    std::uint32_t _LineNumber = 0;
    std::uint32_t _MaxLength;

    static const KTagType TagName;
    static const std::uint32_t MaximumFileSize = 10000000;
};
