/*++

Copyright (c) Microsoft Corporation

Module Name:

    KMemChannelTests.cpp

Abstract:

    This file contains test case implementations.

    To add a new unit test case:
    1. Declare your test case routine in KMemChannelTests.h.
    2. Add an entry to the gs_KuTestCases table in KMemChannelTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

--*/
#include <cstdint>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <ktl.h>
#include <ktrace.h>
#include "KMemChannelTests.h"
#include <CommandLineParser.h>

#define RETURN_ON_FAIL(x)  if (!ktl::status::succeeded(x)) { return x; }

// Bugs: Fix seek + subsequent rewrite in middle
//

std::uint32_t BoundedRandNz(std::uint32_t Max)
{
    return (rand() % Max) + 1;
}

std::uint32_t BoundedRandNz(std::uint32_t Min, std::uint32_t Max)
{
    std::uint32_t Try = 0;
    while (1)
    {
        Try = BoundedRandNz(Max);
        if (Try >= Min)
        {
            break;
        }
    }

    return Try;
}

NTSTATUS RandomReadWrite()
{
    NTSTATUS Result;

    std::uint32_t randBlockSize = BoundedRandNz(9000);

    KMemChannel Ch(KtlSystem::GlobalNonPagedAllocator(), randBlockSize);

    std::uint32_t ArrayLength = BoundedRandNz(512);
    for (std::uint32_t i = 0; i < ArrayLength; i++)
    {
        Result = Ch.Write(sizeof(i), &i);
        RETURN_ON_FAIL(Result);
    }

    Result = Ch.SetCursor(0, KMemChannel::eFromBegin);
    RETURN_ON_FAIL(Result);

    for (std::uint32_t i = 0; i < ArrayLength; i++)
    {
        std::uint32_t Val = 0;
        std::uint32_t TotalRead = 0;
        Result = Ch.Read(sizeof(Val), &Val, &TotalRead);
        RETURN_ON_FAIL(Result);

        if (TotalRead != sizeof(Val))
        {
            return STATUS_UNSUCCESSFUL;
        }

        if (Val != i)
        {
            return STATUS_UNSUCCESSFUL;
        }
    }

    return STATUS_SUCCESS;
}


NTSTATUS Test1()
{
//    srand(time(NULL));

    for (int i = 0; i < 1000; i++)
    {
        NTSTATUS Res = RandomReadWrite();
        if (!ktl::status::succeeded(Res))
        {
            KTestPrintf("FAIL: Test1() random iteration %d\n", i);
            return Res;
        }
    }

    return STATUS_SUCCESS;
}

//
// This tests concentratest on testing seek

NTSTATUS Test2()
{
    KMemChannel Ch(KtlSystem::GlobalNonPagedAllocator(), 7 * sizeof(std::uint32_t));
    NTSTATUS Result;

    std::uint32_t ArrayLength = 512;
    for (std::uint32_t i = 0; i < ArrayLength; i++)
    {
        Result = Ch.Write(sizeof(i), &i);
        RETURN_ON_FAIL(Result);
    }

    // Now we will seek the truth
    //
    for (std::uint32_t i = 0; i < ArrayLength; i++)
    {
        Result = Ch.SetCursor(i * sizeof(std::uint32_t), KMemChannel::eFromBegin);
        RETURN_ON_FAIL(Result);

        std::uint32_t Val = 0;
        std::uint32_t TotalRead = 0;
        Result = Ch.Read(sizeof(Val), &Val, &TotalRead);
        RETURN_ON_FAIL(Result);

        if (TotalRead != sizeof(Val))
        {
            return STATUS_UNSUCCESSFUL;
        }

        if (Val != i)
        {
            return STATUS_UNSUCCESSFUL;
        }
    }

    // Seek end
    Result = Ch.SetCursor(0, KMemChannel::eBeforeEnd);
    RETURN_ON_FAIL(Result);

    for (std::uint32_t i = ArrayLength-1; ; i--)
    {
        Result = Ch.SetCursor(4, KMemChannel::eBeforeCurrent);
        RETURN_ON_FAIL(Result);

        std::uint32_t Val = 0;
        std::uint32_t TotalRead = 0;
        Result = Ch.Read(sizeof(Val), &Val, &TotalRead);
        RETURN_ON_FAIL(Result);

        Result = Ch.SetCursor(4, KMemChannel::eBeforeCurrent);
        RETURN_ON_FAIL(Result);


        if (TotalRead != sizeof(Val))
        {
            return STATUS_UNSUCCESSFUL;
        }

        if (Val != i)
        {
            return STATUS_UNSUCCESSFUL;
        }

        // Do a seek after the current position

        if (i == 0)
        {
            break;
        }
    }



    return STATUS_SUCCESS;
}


// Test 3
//
// Write to one channel, read this and write into another channel
// read that back and make sure all the data is intact
//

NTSTATUS Test3_b(
    std::uint32_t InitSize,
    std::uint32_t MinGrowBy,
    std::uint32_t MaxGrowBy,
    std::uint32_t InitSize2,
    std::uint32_t MinGrowBy2,
    std::uint32_t MaxGrowBy2,
    std::uint32_t Limit
    )
{
    KMemChannel Ch1(KtlSystem::GlobalNonPagedAllocator(), InitSize, MinGrowBy, MaxGrowBy);
    KMemChannel Ch2(KtlSystem::GlobalNonPagedAllocator(), InitSize2, MinGrowBy2, MaxGrowBy2);

    for (std::uint32_t i = 0; i < Limit; i++)
    {
        Ch1.Write(sizeof(i), &i);
    }

    Ch1.SetCursor(0, KMemChannel::eFromBegin);

    std::uint32_t TotalSize = Ch1.Size();
    std::uint32_t TotalRead = 0;
    while (1)
    {
        std::uint8_t Buffer[55];
        std::uint32_t Total = 0;
        Ch1.Read(55, Buffer, &Total);
        if (Total == 0)
            break;
        TotalRead += Total;
        Ch2.Write(Total, Buffer);
    }

    if (TotalRead != TotalSize)
    {
        return STATUS_UNSUCCESSFUL;
    }

    Ch2.ResetCursor();  // Back to the beginning

    for (std::uint32_t i = 0; i < Limit; i++)
    {
        std::uint32_t Check;
        std::uint32_t Val;
        Ch2.Read(sizeof(Val), &Val, &Check);

        if (Check != sizeof(Val))
        {
            return STATUS_UNSUCCESSFUL;
        }

        if (Val != i)
        {
            return STATUS_UNSUCCESSFUL;
        }
    }

    std::uint32_t Sz = Ch2.Size();
    Ch2.Reset();
    Sz = Ch2.Size();

    return STATUS_SUCCESS;
}


NTSTATUS Test3()
{
    for (std::uint32_t Limit = 32; Limit < 20000; Limit += 16)
    {
        std::uint32_t InitSize   = BoundedRandNz(32, 255);
        std::uint32_t MinGrowBy  = BoundedRandNz(32, 255);
        std::uint32_t MaxGrowBy  = BoundedRandNz(256, 1024);
        std::uint32_t InitSize2  = BoundedRandNz(55, 127);
        std::uint32_t MinGrowBy2 = BoundedRandNz(55, 127);
        std::uint32_t MaxGrowBy2 = BoundedRandNz(128, 1200);

        NTSTATUS Result = Test3_b(InitSize, MinGrowBy, MaxGrowBy, InitSize2, MinGrowBy2, MaxGrowBy2, Limit);
        if (!ktl::status::succeeded(Result))
        {
            KTestPrintf("Failure in Test3()\n");
            return Result;
        }
    }

    return STATUS_SUCCESS;
}


NTSTATUS Test4_b(std::uint32_t NUM_ELEMENTS, std::uint32_t channelSize)
{
    //
    KMemChannel Ch1(KtlSystem::GlobalNonPagedAllocator(), channelSize);
    KMemChannel Ch2(KtlSystem::GlobalNonPagedAllocator(), channelSize);

    for (std::uint32_t i = 0; i < NUM_ELEMENTS; i++)
    {
        Ch1.Write(sizeof(i), &i);
    }

    Ch1.SetCursor(0, KMemChannel::eFromBegin);

    std::uint32_t Ch1Size = Ch1.Size();
    NTSTATUS status = Ch2.TakeBlocks(Ch1);
    if (!ktl::status::succeeded(status)) { return status; }


    for (std::uint32_t i = 0; i < NUM_ELEMENTS; i++)
    {
        std::uint32_t Check;
        std::uint32_t Val;
        Ch2.Read(sizeof(Val), &Val, &Check);

        if (Check != sizeof(Val))
        {
                return STATUS_UNSUCCESSFUL;
        }

        if (Val != i)
        {
            return STATUS_UNSUCCESSFUL;
        }
    }


    // Check channel 2 blocks for total sizeness

    std::uint32_t NumBlocksIn2 = Ch2.GetBlockCount();
    std::uint32_t CheckSizeOn2 = 0;

    for (std::uint32_t i = 0; i < NumBlocksIn2; i++)
    {
        KMemRef r;
        Ch2.GetBlock(i, r);
        CheckSizeOn2 += r._Param;
    }


    std::uint32_t Sz = Ch2.Size();
    if (Sz != Ch1Size)
    {
        KTestPrintf("Channel2 size is not the same as Channel 1\n");
        return STATUS_UNSUCCESSFUL;
    }

    if (Sz != CheckSizeOn2)
    {
        KTestPrintf("Raw block get returns different size than Size()\n");
        return STATUS_UNSUCCESSFUL;
    }

    Ch2.Reset();
    Sz = Ch2.Size();

    return STATUS_SUCCESS;
}

NTSTATUS Test4()
{
    NTSTATUS Res;

    for (std::uint32_t i = 1; i < 4000; i++)
    {
        std::uint32_t ChSize = BoundedRandNz(256);

        Res = Test4_b(i, ChSize);
        if (!ktl::status::succeeded(Res))
        {
            KTestPrintf("Failure\n");
            return Res;
        }
    }

    KTestPrintf("Test4() SUCCESS\n");
    return STATUS_SUCCESS;
}

// Seek to EOF and write test

NTSTATUS Test5()
{
    NTSTATUS Res;

    KTestPrintf("Begin Test5()\n");

    KMemChannel Ch(KtlSystem::GlobalNonPagedAllocator(), 64, 64, 64);

    for (std::uint32_t i = 0; i < 16; i++)
    {
        Ch.Write(sizeof(i), &i);
    }

    KTestPrintf("Size is %u\n", Ch.Size());

    // Seek back to beginning
    std::uint32_t CursorPosition = 999999;

    std::uint32_t Test = 1000;
    Res = Ch.SetCursor(0, KMemChannel::eFromBegin);
    if (!ktl::status::succeeded(Res))
    {
        return STATUS_UNSUCCESSFUL;
    }

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 0)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    Res = Ch.Read(sizeof(Test), &Test);
    if (!ktl::status::succeeded(Res))
    {
        return STATUS_UNSUCCESSFUL;
    }

    if (Test != 0)
    {
        return STATUS_UNSUCCESSFUL;
    }

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 4)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Now try to read the next element

    Test = 0;
    Res = Ch.Read(sizeof(Test), &Test);
    if (!ktl::status::succeeded(Res))
    {
        return STATUS_UNSUCCESSFUL;
    }

    if (Test != 1)
    {
        return STATUS_UNSUCCESSFUL;
    }

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 8)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Seek to end

    Res = Ch.SetCursor(0, KMemChannel::eBeforeEnd);
    if (!ktl::status::succeeded(Res))
    {
        return STATUS_UNSUCCESSFUL;
    }

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 64)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    Test = 199;
    Res = Ch.Write(sizeof(Test), &Test);
    if (!ktl::status::succeeded(Res))
    {
        return STATUS_UNSUCCESSFUL;
    }

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 68)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    Res = Ch.SetCursor(4, KMemChannel::eBeforeEnd);
    if (!ktl::status::succeeded(Res))
    {
        return STATUS_UNSUCCESSFUL;
    }

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 64)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    Res = Ch.Read(sizeof(Test), &Test);
    if (!ktl::status::succeeded(Res))
    {
        return STATUS_UNSUCCESSFUL;
    }

    if (Test != 199)
    {
        return STATUS_UNSUCCESSFUL;
    }

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 68)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    Ch.SetCursor(0, KMemChannel::eFromBegin);

    CursorPosition = Ch.GetCursor();

    if (CursorPosition != 0)
    {
        KTestPrintf("Cursor position is wrong\n");
        return STATUS_UNSUCCESSFUL;
    }

    for (std::uint32_t i = 0; i < 17; i++)
    {
        std::uint32_t Test1 = 0;
        Res = Ch.Read(sizeof(Test1), &Test1);
        if (!ktl::status::succeeded(Res))
        {
            KTestPrintf("Failed to read element %u\n", i);
        }
        else
        {
            KTestPrintf("Test = %u\n", Test1);
        }
    }

    // Try to read past end

    Test = 2000;
    Res = Ch.Read(sizeof(Test), &Test);
    if (Ch.Eof())
    {
        KTestPrintf("End of file\n");
    }

    return STATUS_SUCCESS;
}


// Comprehensive random seek & write and test
//
NTSTATUS Test6b(std::uint32_t ChannelCfg, std::uint32_t Limit)
{
    KTestPrintf("Start Test6b()\n");

    NTSTATUS Res;

    std::vector<std::uint32_t> Tracker(Limit);

    KMemChannel Ch(KtlSystem::GlobalNonPagedAllocator(), ChannelCfg, ChannelCfg, ChannelCfg);

    for (std::uint32_t i = 0; i < Limit; i++)
    {
        Ch.Write(sizeof(i), &i);
        Tracker[i] = i;
    }

    // Now, randomly seek & populate

    std::uint32_t Iterations = 50000;
    while (Iterations--)
    {
        std::uint32_t ArrayPos = BoundedRandNz(Limit-1);

        std::uint32_t SeekPos = ArrayPos * sizeof(std::uint32_t);

        Res = Ch.SetCursor(SeekPos, KMemChannel::eFromBegin);
        if (!ktl::status::succeeded(Res))
        {
            KTestPrintf("Failed to seek\n");
            return STATUS_UNSUCCESSFUL;
        }

        // Write a random value
        std::uint32_t Val = BoundedRandNz(10000);

        Res = Ch.Write(sizeof(Val), &Val);
        if (!ktl::status::succeeded(Res))
        {
            KTestPrintf("Failed to write\n");
            return STATUS_UNSUCCESSFUL;
        }

        // Record it
        Tracker[SeekPos/4] = Val;
        //KTestPrintf("Writing [array=%d/Seekpos=%d]  Value = %d\n", ArrayPos, SeekPos, Val);
    }

    KTestPrintf("Verifying...\n");

    // Now verify

    for (std::uint32_t i = 0; i < Limit; i++)
    {
        std::uint32_t SeekPos = i * sizeof(std::uint32_t);

        Res = Ch.SetCursor(SeekPos, KMemChannel::eFromBegin);
        if (!ktl::status::succeeded(Res))
        {
            KTestPrintf("Failed to seek\n");
            return STATUS_UNSUCCESSFUL;
        }

        std::uint32_t Val = 0xFFFFFFFF;
        Ch.Read(sizeof(Val), &Val);

        //KTestPrintf("Value retrieved at [array=%d / seekpost=%d] is %d and tracker as %d\n", i, SeekPos, Val, Tracker[i]);

        if (Val != Tracker[i])
        {
            KTestPrintf("Failed to match at iteration %u\n", i);
            return STATUS_UNSUCCESSFUL;
        }
    }

    KTestPrintf("Test6b() completed successfully\n");

    return STATUS_SUCCESS;
}

NTSTATUS Test6()
{
    KTestPrintf("Test6()\n");

    for (std::uint32_t Cfg = 32 ; Cfg < 4096; Cfg += 127)
    {
        for (std::uint32_t Limit = 32; Limit < 10000; Limit += 992)
        {
            KTestPrintf("Iteration cfg = %u Limit = %u\n", Cfg, Limit);
            NTSTATUS Result = Test6b(Cfg, Limit);
            if (!ktl::status::succeeded(Result))
            {
                return Result;
            }
        }
    }

    return STATUS_SUCCESS;
}


NTSTATUS Test7()
{
    KMemChannel Ch(KtlSystem::GlobalNonPagedAllocator());

    std::uint32_t Val1 = 33;

    Ch.Write(sizeof(Val1), &Val1);

    return STATUS_SUCCESS;
}

NTSTATUS Test8()
{
    // Validate basic latching and error re-issue
    // Validate Reset() after latch
    // Validate FullRead required behavior
    {
        KMemChannel     ch(KtlSystem::GlobalNonPagedAllocator(), 100, 0, 0);
        char            data[100];

        NTSTATUS    status = ch.Write(sizeof(data), &data[0]);
        KInvariant(ktl::status::succeeded(status));

        status = ch.Write(1, &data[0]);
        KInvariant(status == STATUS_INSUFFICIENT_RESOURCES);

        // Prove status is latched
        KInvariant(ch.Status() == STATUS_INSUFFICIENT_RESOURCES);
        status = ch.Write(1, &data[0]);
        KInvariant(status == STATUS_INSUFFICIENT_RESOURCES);
        status = ch.Read(1, &data[0]);
        KInvariant(status == STATUS_INSUFFICIENT_RESOURCES);

        // Prove Reset() unlatches
        ch.Reset();
        KInvariant(ch.Status() == STATUS_SUCCESS);

        // Prove out of data (non error) behavior
        status = ch.Read(1, &data[0]);
        KInvariant(status == STATUS_END_OF_MEDIA);

        // Prove fixed size read behavior - including latching on short read
        ch.SetReadFullRequired(true);
        status = ch.Read(1, &data[0]);
        KInvariant(status == K_STATUS_COULD_NOT_READ_STREAM);
        KInvariant(ch.Status() == K_STATUS_COULD_NOT_READ_STREAM);
        status = ch.Read(1, &data[0]);
        KInvariant(ch.Status() == K_STATUS_COULD_NOT_READ_STREAM);
        status = ch.Write(1, &data[0]);
        KInvariant(ch.Status() == K_STATUS_COULD_NOT_READ_STREAM);

        // Cover partial read-path failure with ReadFullRequired 
        ch.Reset();
        KInvariant(ch.Status() == STATUS_SUCCESS);
        ch.SetReadFullRequired(true);
        status = ch.Write(50, &data[0]);
        KInvariant(ktl::status::succeeded(status));
        status = ch.Read(51, &data[0]);
        KInvariant(status == K_STATUS_COULD_NOT_READ_STREAM);
        status = ch.Read(1, &data[0]);
        KInvariant(status == K_STATUS_COULD_NOT_READ_STREAM);
        KInvariant(ch.Status() == K_STATUS_COULD_NOT_READ_STREAM);
        status = ch.Write(1, &data[0]);
        KInvariant(ch.Status() == K_STATUS_COULD_NOT_READ_STREAM);
    }

    return STATUS_SUCCESS;
}

NTSTATUS TestSequence()
{
    NTSTATUS        Result;
    std::int64_t initialAllocations = KAllocatorSupport::gs_AllocsRemaining;

    KTestPrintf("Starting TestSequence...\n");

    KTestPrintf("Test1()\n");

    Result = Test1();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test1()\n");
        return Result;
    }

    KTestPrintf("Test2()\n");

    Result = Test2();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test2()\n");
        return Result;
    }
    KTestPrintf("Test3()\n");

    Result = Test3();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test3()\n");
        return Result;
    }

    KTestPrintf("Test4()\n");

    Result = Test4();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test4()\n");
        return Result;
    }

    KTestPrintf("Test5()\n");
    Result = Test5();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test5()\n");
        return Result;
    }

    KTestPrintf("Test6()\n");
    Result = Test6();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test6()\n");
        return Result;
    }

    KTestPrintf("Test7()\n");
    Result = Test7();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test7()\n");
        return Result;
    }

    KTestPrintf("Test8()\n");
    Result = Test8();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("FAIL: Test8()\n");
        return Result;
    }

    KTestPrintf("Leak checks\n");

    if (KAllocatorSupport::gs_AllocsRemaining != initialAllocations)
    {
        KTestPrintf("Outstanding allocations\n");
        return STATUS_UNSUCCESSFUL;
    }
    else
    {
        KTestPrintf("No leaks.\n");
    }

    KTestPrintf("Ending TestSequence...\n");

    return STATUS_SUCCESS;
}


NTSTATUS
KMemChannelTest(
    int argc, WCHAR* args[]
    )
{
    static_cast<void>(argc);
    static_cast<void>(args);

    NTSTATUS status = KtlTraceRegister();
    if (! ktl::status::succeeded(status))
    {
        KTestPrintf("Failed to KtlTraceRegister\n");
        return(status);
    }
    
    KTestPrintf("KMemChannelTest: STARTED\n");

    KTestPrintf("Starting KMemChannelTest test");

    KFatal(ktl::status::succeeded(KtlSystem::Initialize()));

    NTSTATUS Result = TestSequence();

    KtlSystem::Shutdown();

    KTestPrintf("KMemChannelTest: COMPLETED\n");

    KtlTraceUnregister();
    
    return Result;
}

#if CONSOLE_TEST
int main()
{
    return ktl::status::succeeded(KMemChannelTest(0, nullptr)) ? 0 : 1;
}
#endif
