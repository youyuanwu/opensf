/*++

Copyright (c) Microsoft Corporation

Module Name:

    KChecksumTests.cpp

Abstract:

    This file contains test case implementations.

--*/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ktl.h>
#include <ktrace.h>
#include "KChecksumTests.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

NTSTATUS
SlowCrc32(
    /* [in][byte_count(Size)] */ VOID* Buffer,
    /* [in] */ ULONG Size,
    /* [out] */ ULONG& Crc
    )
{
    NTSTATUS status = STATUS_SUCCESS;
    ULONG* crcTable = NULL;
    ULONG polynomial;
    ULONG i;
    ULONG crc;
    ULONG j;
    std::byte* p;

    crcTable = _newArray<ULONG>(KTL_TAG_TEST, KtlSystem::GlobalNonPagedAllocator(), 256);
    if (!crcTable) {
        KTestPrintf("could not allocate crc table\n");
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto Finish;
    }

    //
    // CRC32C (Castagnoli)
    //

    polynomial = 0x82F63B78;
    for (i = 0; i < 256; i++) {
        crc = i;
        for (j = 0; j < 8; j++) {
            crc = (crc&1) ? (polynomial^(crc>>1)) : (crc>>1);
        }
        crcTable[i] = crc;
    }

    crc = 0xFFFFFFFF;
    p = (std::byte*) Buffer;
    for (i = 0; i < Size; i++) {
        crc = crcTable[(crc ^ std::to_integer<unsigned int>(*p++))&0xff]^(crc>>8);
    }
    crc = (crc^0xFFFFFFFF);

    Crc = crc;

Finish:

    _deleteArray(crcTable);

    return status;
}

NTSTATUS
SlowCrc64(
    /* [in][byte_count(Size)] */ VOID* Buffer,
    /* [in] */ ULONG Size,
    /* [out] */ ULONGLONG& Crc
    )
{
    NTSTATUS status = STATUS_SUCCESS;
    ULONGLONG* crcTable = NULL;
    ULONGLONG polynomial;
    ULONG i;
    ULONGLONG crc;
    ULONG j;
    std::byte* p;

    crcTable = _newArray<ULONGLONG>(KTL_TAG_TEST, KtlSystem::GlobalNonPagedAllocator(), 256);
    if (!crcTable) {
        KTestPrintf("could not allocate crc table\n");
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto Finish;
    }

    //
    // CRC64
    //

    polynomial = 0x9a6c9329ac4bc9b5;
    for (i = 0; i < 256; i++) {
        crc = i;
        for (j = 0; j < 8; j++) {
            crc = (crc&1) ? (polynomial^(crc>>1)) : (crc>>1);
        }
        crcTable[i] = crc;
    }

    crc = 0xFFFFFFFFFFFFFFFF;
    p = (std::byte*) Buffer;
    for (i = 0; i < Size; i++) {
        crc = crcTable[(crc ^ std::to_integer<unsigned int>(*p++))&0xff]^(crc>>8);
    }
    crc = (crc^0xFFFFFFFFFFFFFFFF);

    Crc = crc;

Finish:

    _deleteArray(crcTable);

    return status;
}

namespace
{
    constexpr ULONG size = 0x1000;
    constexpr ULONG half = size / 2;

    KBuffer::SPtr MakeInput()
    {
        KBuffer::SPtr buffer;
        expect(KBuffer::Create(size, buffer, KtlSystem::GlobalNonPagedAllocator()) == STATUS_SUCCESS) << fatal;
        auto data = static_cast<std::byte*>(buffer->GetBuffer());
        for (ULONG i = 0; i < size; ++i) { data[i] = static_cast<std::byte>(i + 9); }
        return buffer;
    }

    const boost::ut::suite<"KChecksum"> tests = []
    {
        using boost::ut::operator""_test;
        "KChecksum/Crc32"_test = []
        {
            auto buffer = MakeInput();
            auto data = static_cast<std::byte*>(buffer->GetBuffer());
            auto crc = KChecksum::Crc32(data, size);
            expect(KChecksum::Crc32(data + half, size - half, KChecksum::Crc32(data, half)) == crc);
            ULONG reference;
            expect(SlowCrc32(data, size, reference) == STATUS_SUCCESS) << fatal;
            expect(reference == crc);
        };

        "KChecksum/Crc64"_test = []
        {
            auto buffer = MakeInput();
            auto data = static_cast<std::byte*>(buffer->GetBuffer());
            auto crc = KChecksum::Crc64(data, size);
            expect(KChecksum::Crc64(data + half, size - half, KChecksum::Crc64(data, half)) == crc);
            ULONGLONG reference;
            expect(SlowCrc64(data, size, reference) == STATUS_SUCCESS) << fatal;
            expect(reference == crc);
        };

        "KChecksum/IncrementalHash64"_test = []
        {
            auto buffer = MakeInput();
            auto data = static_cast<std::byte*>(buffer->GetBuffer());
            auto first = KChecksum::Hash64(data, half);
            expect(KChecksum::Hash64(data + half, size - half, first) == KChecksum::Hash64(data, size));
        };
    };
}
