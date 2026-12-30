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
        /* [in] */ std::wstring_view FileName,
        /* [in] */ std::uint32_t MaxLineLength,
        /* [out] */ KTextFile::SPtr& File,
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator* Allocator
        );

    static
    ktl::StatusCode
    OpenAsynchronous(
        /* [in] */ std::wstring_view FileName,
        /* [in] */ std::uint32_t MaxLineLength,
        /* [out] */ KTextFile::SPtr& File,
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator* Allocator,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync
        );

    bool
    EndOfFile() const
    {
        return _Remaining.empty();
    }

    std::uint32_t
    GetCurrentLineNumber()
    {
        return(_LineNumber);
    }

    ktl::StatusCode ReadLine(/* [out] */ std::wstring& line);
    ktl::StatusCode ReadBinary(/* [out] */ std::vector<std::byte>& result);
    ktl::StatusCode ReadRawBinary(/* [out] */ std::vector<std::byte>& result) const;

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
