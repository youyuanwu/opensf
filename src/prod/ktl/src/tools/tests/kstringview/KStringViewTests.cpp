/*++

Copyright (c) Microsoft Corporation

Module Name:

    KStringViewTests.cpp

Abstract:

    This file contains test case implementations.

--*/
#include <cstdint>

import std;
import opensf.ktl;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

KAllocator* g_Allocator = nullptr;

// {77D752E7-213D-406F-848C-A73B3E0A33D2}
static const opensf::guid TestGUID =
{ 0x77d752e7, 0x213d, 0x406f, { 0x84, 0x8c, 0xa7, 0x3b, 0x3e, 0xa, 0x33, 0xd2 } };

// Keep both literal types in static storage: many cases retain a view across statements.
template<class Char, std::size_t N>
constexpr auto& TestText(char const (&narrow)[N], wchar_t const (&wide)[N])
{
    if constexpr (std::same_as<Char, char>) { return narrow; }
    else { return wide; }
}

#define TEST_TEXT(s) TestText<Char>(s, L##s)

template<class Char>
ktl::StatusCode ConstructorsTest()
{
    Char Buf[256];
    Char Buf2[1024];

    // Basic constructors

    KBasicStringView<Char> v1;              // default constructor
    KBasicStringView<Char> v3(Buf, 256);    // Explicit empty buffer
    KBasicStringView<Char> v2(TEST_TEXT("test"));     // Constant
    KBasicStringView<Char> v4(Buf2, sizeof(Buf2));
    KBasicStringView<Char> v5(v2);

    v1 = v2;
    v3.Concat(v2);
    v4.CopyFrom(v2);
    v4.Concat(KBasicStringView<Char>(TEST_TEXT("abc")));
    v3.CopyFrom(v4);
    v3.AppendChar('x');

    // LONG Len =
    v3.Length();
    v1 = v4;

    return ktl::status::success;
}


// Test for Find() and MatchUntil()
//
template<class Char>
ktl::StatusCode FindAndMatchTest()
{
    KBasicStringView<Char> Src(TEST_TEXT("ABCD;F"));
    bool Res;
    std::uint32_t Pos;

    Res = Src.Find('C', Pos);
    if (!Res || Pos != 2)
    {
        return ktl::status::unsuccessful;
    }

    Res = Src.Find('A', Pos);
    if (!Res || Pos != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = Src.Find('F', Pos);
    if (!Res || Pos != 5)
    {
        return ktl::status::unsuccessful;
    }

    Res = Src.Find('Z', Pos);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    // Now check MatchUntil

    KBasicStringView<Char> Output;
    Res = Src.MatchUntil(KBasicStringView<Char>(TEST_TEXT("0;")), Output);
    if (!Res || Output.Length() != 4)
    {
        return ktl::status::unsuccessful;
    }

    Res = Src.MatchUntil(KBasicStringView<Char>(TEST_TEXT("-")), Output);
    if (!Res || Output.Length() != 6)
    {
        return ktl::status::unsuccessful;
    }

    // Test for null terminator set
    //
    Res = Src.MatchUntil(KBasicStringView<Char>(), Output);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    // Test for zero length terminator set
    //
    Res = Src.MatchUntil(KBasicStringView<Char>(TEST_TEXT("")), Output);
    if (!Res || Output.Length() != 6)
    {
        return ktl::status::unsuccessful;
    }


    return ktl::status::success;
}


template<class Char>
ktl::StatusCode SubstringAndCompares()
{
    KBasicStringView<Char> v(TEST_TEXT("ABCDEF"));

    KBasicStringView<Char> sub = v.SubString(2, 3); // Should return CDE

    if (sub.Compare(KBasicStringView<Char>(TEST_TEXT("CDE"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    sub = v.SubString(0, 0);
    sub = v.SubString(0, 2);
    sub = v.SubString(0, 3);
    sub = v.SubString(0, 4);
    sub = v.SubString(0, 5);
    sub = v.SubString(0, 6);
    sub = v.SubString(0, 7);

    sub = v.SubString(3, 2);
    sub = v.SubString(3, 4);
    sub = v.SubString(3, 5);

    sub = v.SubString(6, 1);
    sub = v.SubString(6, 2);
    sub = v.SubString(7, 0);
    sub = v.SubString(7, 1);


    return ktl::status::success;
}

template<class Char>
ktl::StatusCode LeftRightSub()
{
    KBasicStringView<Char> v(TEST_TEXT("ABCD"));
    KBasicStringView<Char> left = v.LeftString(2);

    if (left.Compare(KBasicStringView<Char>(TEST_TEXT("AB"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    left = v.LeftString(4);
    if (left.Compare(KBasicStringView<Char>(TEST_TEXT("ABCD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    left = v.LeftString(5);
    if (left.IsNull() == false || left.Length() != 0)
    {
        return ktl::status::unsuccessful;
    }

    left = v.LeftString(0);
    if (left.IsNull() == false || left.Length() != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBasicStringView<Char> right = v.RightString(2);
    if (right.Compare(KBasicStringView<Char>(TEST_TEXT("CD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    right = v.RightString(4);
    if (right.Compare(KBasicStringView<Char>(TEST_TEXT("ABCD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    right = v.RightString(5);
    if (right.IsNull() == false || right.Length() != 0)
    {
        return ktl::status::unsuccessful;
    }

    right = v.RightString(0);
    if (right.IsNull() == false || right.Length() != 0)
    {
        return ktl::status::unsuccessful;
    }


    // Substring tests
    //
    KBasicStringView<Char> sub;
    sub = v.SubString(0, 2);
    if (sub.Compare(KBasicStringView<Char>(TEST_TEXT("AB"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    sub = v.SubString(1, 2);
    if (sub.Compare(KBasicStringView<Char>(TEST_TEXT("BC"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    sub = v.SubString(2, 2);
    if (sub.Compare(KBasicStringView<Char>(TEST_TEXT("CD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    sub = v.SubString(3, 2);
    if (sub.IsNull() == false)
    {
        return ktl::status::unsuccessful;
    }

    sub = v.SubString(0, 4);
    if (sub.Compare(KBasicStringView<Char>(TEST_TEXT("ABCD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    sub = v.SubString(4, 0);
    if (sub.IsNull() == false)
    {
        return ktl::status::unsuccessful;
    }


    // Remainder

    KBasicStringView<Char> rem;

    rem = v.Remainder(0);
    if (rem.Compare(KBasicStringView<Char>(TEST_TEXT("ABCD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    rem = v.Remainder(1);
    if (rem.Compare(KBasicStringView<Char>(TEST_TEXT("BCD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    rem = v.Remainder(2);
    if (rem.Compare(KBasicStringView<Char>(TEST_TEXT("CD"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    rem = v.Remainder(3);
    if (rem.Compare(KBasicStringView<Char>(TEST_TEXT("D"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    rem = v.Remainder(4);
    if (!rem.IsEmpty())
    {
        return ktl::status::unsuccessful;
    }


    return ktl::status::success;
}


template<class Char>
ktl::StatusCode UnencodeEscapeTest()
{
    KBasicStringView<Char> Src(TEST_TEXT("abc%5Cdef"));
    KBasicLocalString<Char, 128> Dest;

    Dest.CopyFrom(Src);
    Dest.UnencodeEscapeChars();
    Dest.SetNullTerminator();

    if (Dest.Compare(KBasicStringView<Char>(TEST_TEXT("abc\\def"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBasicStringView<Char> Src2(TEST_TEXT("abc%5C"));
    Dest.CopyFrom(Src2);
    Dest.UnencodeEscapeChars();
    Dest.SetNullTerminator();

    if (Dest.Compare(KBasicStringView<Char>(TEST_TEXT("abc\\"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBasicStringView<Char> Src3(TEST_TEXT("abc%C"));
    Dest.CopyFrom(Src3);
    Dest.UnencodeEscapeChars();
    Dest.SetNullTerminator();

    if (Dest.Compare(KBasicStringView<Char>(TEST_TEXT("abc%C"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBasicStringView<Char> Src4(TEST_TEXT("abc%"));
    Dest.CopyFrom(Src4);
    Dest.UnencodeEscapeChars();
    Dest.SetNullTerminator();

    if (Dest.Compare(KBasicStringView<Char>(TEST_TEXT("abc%"))) != 0)
    {
        return ktl::status::unsuccessful;
    }


    return ktl::status::success;
}


template<class Char>
ktl::StatusCode InsertRemoveConcat()
{
    bool Res;
    Char Buf[10];
    KBasicStringView<Char> main(Buf, 10);

    Res = main.Concat(KBasicStringView<Char>(TEST_TEXT("ABC")));
    if (!Res || main.Compare(KBasicStringView<Char>(TEST_TEXT("ABC"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Concat(KBasicStringView<Char>(TEST_TEXT("XYZ2234")));
    if (!Res || main.Compare(KBasicStringView<Char>(TEST_TEXT("ABCXYZ2234"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    // Now there is no room left

    std::uint32_t Free = main.FreeSpace();
    if (Free != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Concat(KBasicStringView<Char>(TEST_TEXT("A")));   // Should fail; no more room
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.AppendChar('x');            // Should fail; no more room
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.PrependChar('x');            // Should fail; no more room
    if (Res)
    {
        return ktl::status::unsuccessful;
    }


    // Now delete two characters
    Res = main.Remove(0, 2);
    if (main.Compare(KBasicStringView<Char>(TEST_TEXT("CXYZ2234"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.AppendChar('z');            // Should fail; no more room
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.PrependChar('a');            // Should fail; no more room
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    if (main.Compare(KBasicStringView<Char>(TEST_TEXT("aCXYZ2234z"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    // Now try to delete various parts of the string
    Res = main.Remove(0, 1);
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Remove(main.Length()-1, 1);
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.TruncateLast();
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }


    if (main.Compare(KBasicStringView<Char>(TEST_TEXT("CXYZ223"))) != 0)
    {
        return ktl::status::unsuccessful;
    }


    Res = main.Remove(2, 4);
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    if (main.Compare(KBasicStringView<Char>(TEST_TEXT("CX3"))) != 0)
    {
        return ktl::status::unsuccessful;
    }


    // insert tests
    //
    Res = main.Insert(0, KBasicStringView<Char>(TEST_TEXT("AB")));
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    if (main.Compare(KBasicStringView<Char>(TEST_TEXT("ABCX3"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Insert(main.Length(), KBasicStringView<Char>(TEST_TEXT("XYZ")));
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    if (main.Compare(KBasicStringView<Char>(TEST_TEXT("ABCX3XYZ"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Insert(3, KBasicStringView<Char>(TEST_TEXT("fg")));
    if (!Res)
    {
        return ktl::status::unsuccessful;
    }

    if (main.Compare(KBasicStringView<Char>(TEST_TEXT("ABCfgX3XYZ"))) != 0)
    {
        return ktl::status::unsuccessful;
    }


    Res = main.Insert(0, KBasicStringView<Char>(TEST_TEXT("")));
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    KBasicStringView<Char> dummy;
    Res = main.Insert(0, dummy);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }


    return ktl::status::success;
}




template<class Char>
ktl::StatusCode Conversions()
{
    Char Buf[128];
    KBasicStringView<Char> v(Buf, 128);

    {
        constexpr std::uint32_t Vals[] = { 0, 1, 2, 0x1000, INT32_MAX, 0x80000000, UINT32_MAX - 1, UINT32_MAX };
        constexpr std::int32_t LVals[] = { 0, 1, 2, 123123, -1241294129, INT32_MIN, INT32_MAX, -2, -1 };
        std::uint32_t URes;
        std::int32_t LRes;

        // Verify extreme ranges on 32 bit
        for (auto UStart : Vals)
        {
            v.FromULONG(UStart);
            if (!v.ToULONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }

            // Append test
            v.Clear();
            v.Concat(TEST_TEXT("Test Preamble "));
            auto const sizeOfPreamble = v.Length();

            v.FromULONG(UStart, false, true);
            if (!v.RightString(v.Length() - sizeOfPreamble).ToULONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }
        }

        // Hex form of test
        for (auto UStart : Vals)
        {
            v.FromULONG(UStart, true);
            if (!v.ToULONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }

            // Append test
            v.Clear();
            v.Concat(TEST_TEXT("Test Preamble "));
            auto const sizeOfPreamble = v.Length();

            v.FromULONG(UStart, true, true);
            if (!v.RightString(v.Length() - sizeOfPreamble).ToULONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }
        }

        for (auto LStart : LVals)
        {
            v.FromLONG(LStart);
            if (!v.ToLONG(LRes))
            {
                return ktl::status::unsuccessful;
            }
            if (LRes != LStart)
            {
                return ktl::status::unsuccessful;
            }

            // Append test
            v.Clear();
            v.Concat(TEST_TEXT("Test Preamble "));
            auto const sizeOfPreamble = v.Length();

            v.FromLONG(LStart, true);
            if (!v.RightString(v.Length() - sizeOfPreamble).ToLONG(LRes))
            {
                return ktl::status::unsuccessful;
            }
            if (LRes != LStart)
            {
                return ktl::status::unsuccessful;
            }
        }
    }

    {
        constexpr std::uint64_t Vals[] = { 0, 1, 2, 0x1000, INT64_MAX, 0x8000000000000000, UINT64_MAX - 1, UINT64_MAX };
        constexpr std::int64_t LVals[] = { 0, 1, 2, 123123, -12412941299214, INT64_MIN, INT64_MAX, INT64_MAX - 1, -1 };
        std::uint64_t URes;
        std::int64_t LRes;

        // Verify extreme ranges on 64 bit
        for (auto UStart : Vals)
        {
            v.FromULONGLONG(UStart);
            if (!v.ToULONGLONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }

            // Append test
            v.Clear();
            v.Concat(TEST_TEXT("Test Preamble "));
            auto const sizeOfPreamble = v.Length();

            v.FromULONGLONG(UStart, false, true);
            if (!v.RightString(v.Length() - sizeOfPreamble).ToULONGLONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }
        }

        // Hex format version of test
        for (auto UStart : Vals)
        {
            v.FromULONGLONG(UStart, true);
            if (!v.ToULONGLONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }

            // Append test
            v.Clear();
            v.Concat(TEST_TEXT("Test Preamble "));
            auto const sizeOfPreamble = v.Length();

            v.FromULONGLONG(UStart, true, true);
            if (!v.RightString(v.Length() - sizeOfPreamble).ToULONGLONG(URes))
            {
                return ktl::status::unsuccessful;
            }
            if (URes != UStart)
            {
                return ktl::status::unsuccessful;
            }
        }

        for (auto LStart : LVals)
        {
            v.FromLONGLONG(LStart);
            if (!v.ToLONGLONG(LRes))
            {
                return ktl::status::unsuccessful;
            }
            if (LRes != LStart)
            {
                return ktl::status::unsuccessful;
            }

            // Append test
            v.Clear();
            v.Concat(TEST_TEXT("Test Preamble "));
            auto const sizeOfPreamble = v.Length();

            v.FromLONGLONG(LStart, true);
            if (!v.RightString(v.Length() - sizeOfPreamble).ToLONGLONG(LRes))
            {
                return ktl::status::unsuccessful;
            }
            if (LRes != LStart)
            {
                return ktl::status::unsuccessful;
            }
        }
    }

    return ktl::status::success;
}


template<class Char>
ktl::StatusCode Conversions2()
{
    Char Buf[132];
    KBasicStringView<Char> buf(Buf, 132);

    std::uint32_t Count = 0;

    for (std::int32_t i = 1; Count < 0x10000; i -= 11379)
    {
        buf.FromLONG(i);
        std::int32_t i2 = 0;
        buf.ToLONG(i2);

        if (i2 != i)
        {
            return ktl::status::unsuccessful;
        }

        auto const unsignedValue = static_cast<std::uint32_t>(i);
        buf.FromULONG(unsignedValue, true);
        std::uint32_t i3 = 0;
        buf.ToULONG(i3);
        if (i3 != unsignedValue)
        {
            return ktl::status::unsuccessful;
        }

        buf.FromULONG(unsignedValue, false);
        std::uint32_t i4 = 0;
        buf.ToULONG(i4);
        if (i4 != unsignedValue)
        {
            return ktl::status::unsuccessful;
        }

        Count++;
    }

    return ktl::status::success;
}


template<class Char>
ktl::StatusCode SearchTests()
{
    KBasicStringView<Char> main(TEST_TEXT("ABCDEFG"));

    std::uint32_t Pos;
    bool Res = main.Search(KBasicStringView<Char>(TEST_TEXT("DEF")), Pos);
    if (!Res || Pos != 3)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Search(KBasicStringView<Char>(TEST_TEXT("ABCDEFG")), Pos);
    if (!Res || Pos != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Search(KBasicStringView<Char>(TEST_TEXT("ABCDEFGX")), Pos);// BUGBUG
    if (Res)
    {
        return ktl::status::unsuccessful;
    }


    Res = main.Search(KBasicStringView<Char>(TEST_TEXT("AB")), Pos);
    if (!Res || Pos != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Search(KBasicStringView<Char>(TEST_TEXT("FG")), Pos);
    if (!Res || Pos != 5)
    {
        return ktl::status::unsuccessful;
    }


    Res = main.Search(KBasicStringView<Char>(TEST_TEXT("G")), Pos);
    if (!Res || Pos != 6)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Search(KBasicStringView<Char>(TEST_TEXT("DEX")), Pos);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Search(KBasicStringView<Char>(TEST_TEXT("")), Pos);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = main.Search(KBasicStringView<Char>(), Pos);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    KBasicStringView<Char> Empty1(TEST_TEXT(""));
    KBasicStringView<Char> Empty2;

    Res = Empty1.Search(KBasicStringView<Char>(TEST_TEXT("BA")), Pos);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }

    Res = Empty2.Search(KBasicStringView<Char>(TEST_TEXT("BA")), Pos);
    if (Res)
    {
        return ktl::status::unsuccessful;
    }



    return ktl::status::success;
}

template<class Char>
ktl::StatusCode MutatingOps()
{
    // Delete substring

    // Concat

    // Insert

    //
    return ktl::status::success;
}

template<class Char>
ktl::StatusCode GuidConvert()
{
   Char Tmp[128];
   KBasicStringView<Char> v(Tmp, 128);

   {
       v.FromGUID(TestGUID);

       opensf::guid New;
       v.ToGUID(New);

       if (New != TestGUID)
       {
           return ktl::status::unsuccessful;
       }
   }

   //* Append test
   {
       v.Clear();
       v.Concat(TEST_TEXT("Test Preamble: "));

       auto const sizeOfPreamble = v.Length();

       v.FromGUID(TestGUID, true);

       opensf::guid New;
       v.RightString(v.Length() - sizeOfPreamble).ToGUID(New);

       if (New != TestGUID)
       {
           return ktl::status::unsuccessful;
       }
   }

   return ktl::status::success;
}


template<class Char>
ktl::StatusCode KLocalStringTests()
{
    KBasicLocalString<Char, 128> Str1;

    Str1.CopyFrom(KBasicStringView<Char>(TEST_TEXT("Blah")));
    Str1.Concat(KBasicStringView<Char>(TEST_TEXT("More")));
    Str1.SetNullTerminator();       // There is room in this case

    if (Str1.Compare(KBasicStringView<Char>(TEST_TEXT("BlahMore"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

ktl::StatusCode
KWStringInterop()
{
    KStringView v(L"ABCD");
    KStringView v2(static_cast<wchar_t*>(v), 3, 3);

    KWString tmp1(*g_Allocator);
    tmp1 = v;

    if (tmp1.Compare(KWString(*g_Allocator, L"ABCD")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    tmp1 = v2;
    if (tmp1.Compare(KWString(*g_Allocator, L"ABC")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KStringView v3;
    tmp1 = v3;

    if (tmp1.Compare(KWString(*g_Allocator, L"")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode KDynStringTests()
{
    KBasicDynString<Char> v(*g_Allocator, 256);

    v.Concat(KBasicStringView<Char>(TEST_TEXT("Test")));
    v.Concat(KBasicStringView<Char>(TEST_TEXT("String")));


    KBasicStringView<Char> v2;
    v2 = v;

    if (v2.Compare(KBasicStringView<Char>(TEST_TEXT("TestString"))) != 0)
    {
       return ktl::status::unsuccessful;
    }

    v.Resize(v.BufferSizeInChars() * 2);
    v2 = v;

    if (v2.Compare(KBasicStringView<Char>(TEST_TEXT("TestString"))) != 0)
    {
       return ktl::status::unsuccessful;
    }

    if (v.Compare(KBasicStringView<Char>(TEST_TEXT("TestString"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBasicDynString<Char> v3(*g_Allocator);

    if (!v3.Resize(v.Length() + 1))
    {
        return ktl::status::unsuccessful;
    }

    v3.CopyFrom(v);
    v3.SetNullTerminator();

    if (v3.Compare(KBasicStringView<Char>(TEST_TEXT("TestString"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    v3.Resize(1024);

    if (v3.Compare(KBasicStringView<Char>(TEST_TEXT("TestString"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBasicDynString<Char> small(*g_Allocator, 3);
    for (auto text : {TEST_TEXT("1"), TEST_TEXT("123"), TEST_TEXT("1234"), TEST_TEXT("1234567"),
                      TEST_TEXT("12345678"), TEST_TEXT("abcdefghijklmnopqrstuvwxyz0123456789")})
    {
        if (!small.CopyFrom(text) || !small.IsNullTerminated() || small.AsView() != text)
        {
            return ktl::status::unsuccessful;
        }
        KBasicStringView<Char> view = small;
        if (view.Compare(small) != 0) { return ktl::status::unsuccessful; }
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode KStringTests()
{
    typename KBasicString<Char>::SPtr Tmp;
    Tmp = KBasicString<Char>::Create(*g_Allocator);

    Tmp->Resize(128);

    Tmp->CopyFrom(KBasicStringView<Char>(TEST_TEXT("Blax")));
    Tmp->SetNullTerminator();

    typename KBasicString<Char>::SPtr Tmp2 = KBasicString<Char>::Create(TEST_TEXT("EvenMoreBlah"), *g_Allocator);

    KBasicString<Char>& x = *Tmp2;
    KBasicString<Char>& x2 = x;

    Tmp->Concat(x2);

    Tmp2 = Tmp;

    if (Tmp2->Compare(KBasicStringView<Char>(TEST_TEXT("BlaxEvenMoreBlah"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    // Verify the resize retains the string.
    //
    Tmp2->Resize(1024);
    if (Tmp2->Compare(KBasicStringView<Char>(TEST_TEXT("BlaxEvenMoreBlah"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    //
    //  Test the various Create(...) methods
    //
    {
        Char const* constStr = TEST_TEXT("Some test string");
        KBasicStringView<Char> compString(constStr);
        typename KBasicString<Char>::SPtr str;
        ktl::StatusCode status;

        status = KBasicString<Char>::Create(str, *g_Allocator);
        if (! ktl::status::succeeded(status) || !str)
        {
            std::printf("Create(String, Alloc) failed.");
            return status;
        }
        if (! str->IsEmpty())
        {
            std::printf("IsEmpty() returned false for empty string.");
            return ktl::status::unsuccessful;
        }
        if (static_cast<KBasicStringView<Char>&>(*str).CopyFrom(compString) || str->Compare(compString) == 0)
        {
            std::printf("KStringView non-resize copy succeeded for string with insufficient buffer.");
            return ktl::status::unsuccessful;
        }
        if (! str->CopyFrom(compString) || str->Compare(compString) != 0)
        {
            std::printf("KString resize-copy failed.");
        }

        status = KBasicString<Char>::Create(str, *g_Allocator, compString.Length());
        if (! ktl::status::succeeded(status) || !str)
        {
            std::printf("Create(String, Alloc, BufferLengthInChars) failed.");
            return status;
        }
        if (! str->IsEmpty())
        {
            std::printf("IsEmpty() returned false for empty string.");
            return ktl::status::unsuccessful;
        }
        if (! static_cast<KBasicStringView<Char>&>(*str).CopyFrom(compString) || str->Compare(compString) != 0)
        {
            std::printf("KStringView non-resize CopyFrom failed for string with sufficient buffer.");
            return ktl::status::unsuccessful;
        }

        status = KBasicString<Char>::Create(str, *g_Allocator, compString, true);
        if (! ktl::status::succeeded(status) || !str)
        {
            std::printf("Create(String, Alloc, ToCopy, IncludeNullTerminator) failed for KStringView.");
            return status;
        }
        if (str->Compare(compString) != 0)
        {
            std::printf("Copy Create failed with KStringView.");
            return ktl::status::unsuccessful;
        }
        if (! str->IsNullTerminated())
        {
            std::printf("Copy create did not set null terminator correctly.");
            return ktl::status::unsuccessful;
        }

        status = KBasicString<Char>::Create(str, *g_Allocator, compString, false);
        if (! ktl::status::succeeded(status) || !str)
        {
            std::printf("Create(String, Alloc, ToCopy, IncludeNullTerminator) failed for KStringView.");
            return status;
        }
        if (str->Compare(compString) != 0)
        {
            std::printf("Copy Create failed with KStringView.");
            return ktl::status::unsuccessful;
        }

        status = KBasicString<Char>::Create(str, *g_Allocator, constStr, true);
        if (! ktl::status::succeeded(status) || !str)
        {
            std::printf("Create(String, Alloc, ToCopy, IncludeNullTerminator) failed for constant string.");
            return status;
        }
        if (str->Compare(compString) != 0)
        {
            std::printf("Copy Create failed with constant string.");
            return ktl::status::unsuccessful;
        }
        if (! str->IsNullTerminated())
        {
            std::printf("Copy create did not set null terminator correctly.");
            return ktl::status::unsuccessful;
        }

        status = KBasicString<Char>::Create(str, *g_Allocator, constStr, false);
        if (! ktl::status::succeeded(status) || !str)
        {
            std::printf("Create(String, Alloc, ToCopy, IncludeNullTerminator) failed for constant string.");
            return status;
        }
        if (str->Compare(compString) != 0)
        {
            std::printf("Copy Create failed with constant string.");
            return ktl::status::unsuccessful;
        }

        if constexpr (std::same_as<Char, wchar_t>)
        {
            wchar_t const* constWideString = L"Another test string";
            opensf::utf16::counted_string unicodeString;
            unicodeString.Length = static_cast<std::uint16_t>(std::wstring_view(constWideString).size() * sizeof(wchar_t));
            unicodeString.MaximumLength = unicodeString.Length;
            unicodeString.Buffer = const_cast<wchar_t*>(constWideString);

            status = KString::Create(str, *g_Allocator, unicodeString, true);
            if (! ktl::status::succeeded(status) || !str)
            {
                std::printf("Create(String, Alloc, ToCopy, IncludeNullTerminator) failed for unicode string.");
                return status;
            }
            if (str->Compare(KStringView(constWideString)) != 0)
            {
                std::printf("Copy Create failed with unicode string.");
                return ktl::status::unsuccessful;
            }
            if (! str->IsNullTerminated())
            {
                std::printf("Copy create did not set null terminator correctly.");
                return ktl::status::unsuccessful;
            }

            status = KString::Create(str, *g_Allocator, unicodeString, false);
            if (! ktl::status::succeeded(status) || !str)
            {
                return status;
            }
            if (str->Compare(KStringView(constWideString)) != 0)
            {
                std::printf("Copy Create failed with unicode string.");
                return ktl::status::unsuccessful;
            }
        }
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode KBufferStringTests()
{
    ktl::StatusCode status;
    bool res;
    KBasicBufferString<Char> firstString;
    KBasicBufferString<Char> secondString;
    typename KBasicSharedBufferString<Char>::SPtr sharedString;

    constexpr auto& buffer = TEST_TEXT("...First.stringSecond.string..");

    //  Create the backing kBuffer, with buffer as data
    KBuffer::SPtr kBuffer;
    status = KBuffer::CreateOrCopy(
        kBuffer,
        buffer,
        sizeof(buffer) - sizeof(Char),
        *g_Allocator
        );
    if (! ktl::status::succeeded(status))
    {
        std::printf("Failed to allocate KBuffer::SPtr: %x", status);
        return status;
    }

    //  Create and test a KSharedBufferString
    status = KBasicSharedBufferString<Char>::Create(
        sharedString,
        *g_Allocator,
        KTL_TAG_TEST
        );
    if (! ktl::status::succeeded(status))
    {
        std::printf("Failed to allocate KSharedBufferString::SPtr: %x", status);
        return status;
    }

    status = sharedString->MapBackingBuffer(
        *kBuffer,
        static_cast<std::uint32_t>(std::char_traits<Char>::length(buffer)),
        0 // Entire string
        );
    if (! ktl::status::succeeded(status))
    {
        std::printf("Failed to map sharedString: %x", status);
        return status;
    }

    if (sharedString->GetBackingBuffer() != kBuffer)
    {
        std::printf("sharedString->GetBuffer() not equal to mapped KBuffer");
        return ktl::status::unsuccessful;
    }

    if (sharedString->Compare(buffer) != 0)
    {
        std::printf("sharedString does not show equality to the entire string under Compare after mapping");
        return ktl::status::unsuccessful;
    }

    //  Test unmapping
    sharedString->UnMapBackingBuffer();
    if (sharedString->GetBackingBuffer() != nullptr)
    {
        std::printf("sharedString->GetBackingBffer() not nullptr after call to UnMapBackingBuffer");
        return ktl::status::unsuccessful;
    }

    if (sharedString->Compare(KBasicStringView<Char>(TEST_TEXT(""))) != 0)
    {
        std::printf("sharedString does not show equality to the empty string under Compare after call to UnMapBackingBuffer");
        return ktl::status::unsuccessful;
    }

    //  Test sharedString copy constructor
    sharedString = nullptr;
    status = KBasicSharedBufferString<Char>::Create(
        sharedString,
        buffer,
        *g_Allocator,
        KTL_TAG_TEST
        );

    if (sharedString->Compare(buffer) != 0)
    {
        std::printf("sharedString does not show equality to the entire string under Compare after copy constructor");
        return ktl::status::unsuccessful;
    }



    //  Map the test strings
    status = firstString.MapBackingBuffer(
        *kBuffer,
        static_cast<std::uint32_t>(std::char_traits<Char>::length(TEST_TEXT("First.string"))),         // Length in chars
        static_cast<std::uint32_t>(std::char_traits<Char>::length(TEST_TEXT("...")) * sizeof(Char)),  // Offset
        UINT32_MAX  // Can be expanded
        );
    if (! ktl::status::succeeded(status))
    {
        std::printf("Failed to map firstString: %x", status);
        return status;
    }

    if (firstString.Compare(KBasicStringView<Char>(TEST_TEXT("First.string"))) != 0)
    {
        std::printf("firstString does not show equality to mapped region under Compare");
        return ktl::status::unsuccessful;
    }

    status = secondString.MapBackingBuffer(
        *kBuffer,
        static_cast<std::uint32_t>(std::char_traits<Char>::length(TEST_TEXT("Second.string"))),
        static_cast<std::uint32_t>((firstString.Length() + 3) * sizeof(Char)),
        static_cast<std::uint32_t>(std::char_traits<Char>::length(TEST_TEXT("Second.string"))) // do not allow expansion
        );
    if (! ktl::status::succeeded(status))
    {
        std::printf("Failed to map secondString: %x", status);
        return status;
    }

    if (secondString.Compare(KBasicStringView<Char>(TEST_TEXT("Second.string"))) != 0)
    {
        std::printf("secondString does not show equality to mapped region under Compare");
        return ktl::status::unsuccessful;
    }


    //  Test valid append
    res = firstString.AppendChar('X');
    if (! res)
    {
        std::printf("AppendChar failed for expandable string");
        return ktl::status::unsuccessful;
    }

    if (firstString.Compare(KBasicStringView<Char>(TEST_TEXT("First.stringX"))) != 0
        || secondString.Compare(KBasicStringView<Char>(TEST_TEXT("Xecond.string"))) != 0)
    {
        std::printf("AppendChar showed incorrect behavior");
        return ktl::status::unsuccessful;
    }


    //  Test invalid append
    res = secondString.AppendChar('~');
    if (res)
    {
        std::printf("AppendChar succeeded for non-expandable string");
        return ktl::status::unsuccessful;
    }


    //  Test too-small max length
    status = secondString.MapBackingBuffer(
        *kBuffer,
        2,      //  length
        0,      //  offset
        1       //  max length < string length
        );
    if (ktl::status::succeeded(status))
    {
        std::printf("MapBackingBuffer succeeded with too-small max length: %x", status);
        return ktl::status::unsuccessful;
    }


    //  Test offset beyond end of kbuffer
    status = secondString.MapBackingBuffer(
        *kBuffer,
        1,
        kBuffer->QuerySize() + 1,
        2);
    if (ktl::status::succeeded(status))
    {
        std::printf("MapBackingBuffer succeeded with offset larger than kbuffer length: %x", status);
        return ktl::status::unsuccessful;
    }


    //  Test the copy constructor
    KBasicStringView<Char> toCopy = KBasicStringView<Char>(TEST_TEXT("Copy me"));
    KBasicBufferString<Char> fromCopy(
        KtlSystem::GlobalNonPagedAllocator(),
        toCopy
        );

    status = fromCopy.Status();
    if (! ktl::status::succeeded(status))
    {
        std::printf("Copy constructor for KBufferString failed: %x", status);
        return status;
    }

    if (toCopy.Compare(fromCopy) != 0)
    {
        std::printf("KBufferString does not show equality to copied KStringView under Compare");
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode DateConversions()
{
    std::int64_t Now = 0x01cd0c461bbd3253;

    KBasicLocalString<Char, 128> Str;

    {
        if (!Str.FromSystemTimeToIso8601(Now))
        {
            return ktl::status::unsuccessful;
        }

        Str.SetNullTerminator();

        if (Str.Compare(KBasicStringView<Char>(TEST_TEXT("2012-03-27T18:19:11Z"))) != 0)
        {
            return ktl::status::unsuccessful;
        }
    }

    //* Append test
    {
        Str.Clear();
        Str.Concat(TEST_TEXT("Current System Time: "));

        auto const sizeOfPreamble = Str.Length();

        if (!Str.FromSystemTimeToIso8601(Now, true))
        {
            return ktl::status::unsuccessful;
        }

        Str.SetNullTerminator();

        if (Str.RightString(Str.Length() - sizeOfPreamble).Compare(KBasicStringView<Char>(TEST_TEXT("2012-03-27T18:19:11Z"))) != 0)
        {
            return ktl::status::unsuccessful;
        }
    }
    return ktl::status::success;
}

ktl::StatusCode
AnsiConversion()
{
    // Convert from ANSI and check.
    //
    constexpr char Tmp[] = "This is a regular string";

    KLocalString<128> Uni;
    Uni.CopyFromAnsi(Tmp, 24);
    Uni.SetNullTerminator();

    if (Uni.Compare(KStringView(L"This is a regular string")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Uni.EnsureBOM();

    if (!Uni.HasBOM())
    {
       return ktl::status::unsuccessful;
    }
    return ktl::status::success;

}

ktl::StatusCode
UnicodeStringTest()
{
    wchar_t text[] = L"TEST";
    opensf::utf16::counted_string Str1{sizeof(text) - sizeof(wchar_t), sizeof(text), text};

    KStringView V(Str1);

    if (V.IsNullTerminated() == false)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode SearchAndReplace()
{
    // Base test

    KBasicLocalString<Char, 256> Buf;
    Buf.CopyFrom(KBasicStringView<Char>(TEST_TEXT("The cat was a good cat.")));

    std::uint32_t Count;
    bool Res = Buf.Replace(KBasicStringView<Char>(TEST_TEXT("cat")), KBasicStringView<Char>(TEST_TEXT("Dog")), Count);

    if (!Res || Buf.Compare(KBasicStringView<Char>(TEST_TEXT("The Dog was a good Dog."))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = Buf.Replace(KBasicStringView<Char>(TEST_TEXT("Dog")), KBasicStringView<Char>(TEST_TEXT("Doggy")), Count);
    if (!Res || Buf.Compare(KBasicStringView<Char>(TEST_TEXT("The Doggy was a good Doggy."))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Res = Buf.Replace(KBasicStringView<Char>(TEST_TEXT("Doggy")), KBasicStringView<Char>(TEST_TEXT("X")), Count);
    if (!Res || Buf.Compare(KBasicStringView<Char>(TEST_TEXT("The X was a good X."))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    // Now replace with nothing.
    Res = Buf.Replace(KBasicStringView<Char>(TEST_TEXT("X")), KBasicStringView<Char>(), Count);
    if (!Res || Buf.Compare(KBasicStringView<Char>(TEST_TEXT("The  was a good ."))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    Buf.SetNullTerminator();

    Buf.Clear();
    Buf.Concat(' ');
    Res = Buf.Replace(KBasicStringView<Char>(TEST_TEXT(" ")), KBasicStringView<Char>(), Count);
    if (!Res || Buf.Length() != 0)
    {
        return ktl::status::unsuccessful;
    }

    // Verify a partial replacement.

    KBasicLocalString<Char, 11> Test;
    Test.CopyFrom(KBasicStringView<Char>(TEST_TEXT("abcdefghaj")));

    Res = Test.Replace(KBasicStringView<Char>(TEST_TEXT("a")), KBasicStringView<Char>(TEST_TEXT("X")), Count);
    Res = Test.Replace(KBasicStringView<Char>(TEST_TEXT("X")), KBasicStringView<Char>(TEST_TEXT("zz")), Count);


    return ktl::status::success;
}

template<class Char>
ktl::StatusCode PrependTests()
{
    KBasicStringView<Char> v1(TEST_TEXT("DEFG"));
    KBasicStringView<Char> empty;
    KBasicLocalString<Char, 128> v2;

    v2.CopyFrom(KBasicStringView<Char>(TEST_TEXT("ABC")));
    v2.Prepend(v1);

    if (v2.Compare(KBasicStringView<Char>(TEST_TEXT("DEFGABC"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    v2.Prepend(empty);
    if (v2.Compare(KBasicStringView<Char>(TEST_TEXT("DEFGABC"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBasicDynString<Char> d1(*g_Allocator);
    d1.Prepend(v2);
    if (d1.Compare(KBasicStringView<Char>(TEST_TEXT("DEFGABC"))) != 0)
    {
        return ktl::status::unsuccessful;
    }
    d1.Prepend(KBasicStringView<Char>(TEST_TEXT("XYZ")));
    if (d1.Compare(KBasicStringView<Char>(TEST_TEXT("XYZDEFGABC"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    d1.Concat(KBasicStringView<Char>(TEST_TEXT("123")));
    if (d1.Compare(KBasicStringView<Char>(TEST_TEXT("XYZDEFGABC123"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    d1.AppendChar('g');
    if (d1.Compare(KBasicStringView<Char>(TEST_TEXT("XYZDEFGABC123g"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    d1.PrependChar('i');
    if (d1.Compare(KBasicStringView<Char>(TEST_TEXT("iXYZDEFGABC123g"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    d1.Concat(KBasicStringView<Char>(TEST_TEXT("TheEnd")));
    if (d1.Compare(KBasicStringView<Char>(TEST_TEXT("iXYZDEFGABC123gTheEnd"))) != 0)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode DynReplace()
{
    KBasicDynString<Char> Str(*g_Allocator);

    if (!Str.Concat(KBasicStringView<Char>(TEST_TEXT("abcdbefgba"))))
    {
        return ktl::status::insufficient_resources;
    }

    std::uint32_t ReplacementCount = 0;
    if (!Str.Replace(KBasicStringView<Char>(TEST_TEXT("a")), KBasicStringView<Char>(TEST_TEXT("xx")), ReplacementCount, true))
    {
        return ktl::status::insufficient_resources;
    }

    if (ReplacementCount != 2)
    {
        return ktl::status::unsuccessful;
    }

    if (!Str.Replace(KBasicStringView<Char>(TEST_TEXT("b")), KBasicStringView<Char>(TEST_TEXT("ZZ")), ReplacementCount, true))
    {
        return ktl::status::insufficient_resources;
    }

    if (ReplacementCount != 3)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode StripWhitespace()
{
    KBasicStringView<Char> const test(TEST_TEXT("\r\n\t test; ;\n\r \n"));

    KBasicStringView<Char> copy;

    copy = test;
    copy.StripWs(true, false);
    if (copy.Compare(TEST_TEXT("test; ;\n\r \n")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    copy = test;
    copy.StripWs(false, true);
    if (copy.Compare(TEST_TEXT("\r\n\t test; ;")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    copy = test;
    copy.StripWs(true, true);
    if (copy.Compare(TEST_TEXT("test; ;")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    copy = test;
    copy.StripWs(false, false);
    if (copy.Compare(test) != 0)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

template<class Char>
ktl::StatusCode MeasureThisTests()
{
    // Prove MeasureThis() on a const str works right; MeasureThis() is called internally in this case
    {
        KBasicStringView<Char>                 testStr(TEST_TEXT("123456789012345678901"));
        expect(testStr.Length() == 21) << fatal;
        expect(testStr.IsNullTerminated()) << fatal;
        expect(testStr.BufferSizeInChars() == 22) << fatal;
    }

    // Prove MeasureThis() on a str works with an over specificed
    // buffer length and when zero terminated
    {
        Char buffer[25]{};
        std::ranges::copy(TEST_TEXT("123456789012345678901"), buffer);
        KBasicStringView<Char> testStr(buffer, std::size(buffer), 0);
        expect(testStr.MeasureThis()) << fatal;
        expect(testStr.Length() == 21) << fatal;
        expect(testStr.IsNullTerminated()) << fatal;
        expect(testStr.BufferSizeInChars() == 25) << fatal;
    }

    // Prove MeasureThis() on a str works when not zero terminated
    {
        auto buffer = std::to_array(TEST_TEXT("123456789012345678901"));
        KBasicStringView<Char> testStr(buffer.data(), 15, 0);
        expect(!testStr.MeasureThis()) << fatal;
        expect(testStr.Length() == 15) << fatal;
        expect(!testStr.IsNullTerminated()) << fatal;
        expect(testStr.BufferSizeInChars() == 15) << fatal;
    }

    return ktl::status::success;
}

template<class Char>
void CompareEdgeTests()
{
    // Prove basic Compare < and > works
    {
        KBasicStringView<Char>                 testStr1(TEST_TEXT("123456789012345678901"));
        KBasicStringView<Char>                 testStr2(TEST_TEXT("123456789012345678900"));      // less than
        KBasicStringView<Char>                 testStr3(TEST_TEXT("123456789012345678902"));      // greater than

        expect(testStr1.Compare(testStr2) == 1) << fatal;
        expect(testStr1.Compare(testStr3) == -1) << fatal;

        KStringView x(L"test_key_00003");
        KStringView y(L"test_key_00001");
        expect(x.Compare(y) == 1) << fatal;
        expect(y.Compare(x) == -1) << fatal;
    }

    // Prove Compare < and > works for subset equal strings
    {
        KBasicStringView<Char>                 testStr1(TEST_TEXT("123456789012345678901"));
        KBasicStringView<Char>                 testStr2(TEST_TEXT("12345678901234567890"));       // shorter
        KBasicStringView<Char>                 testStr3(TEST_TEXT("1234567890123456789012"));     // longer

        expect(testStr1.Compare(testStr2) == 1) << fatal;
        expect(testStr1.Compare(testStr3) == -1) << fatal;
    }
}

#undef TEST_TEXT

namespace
{
    const boost::ut::suite<"KStringView"> tests = []
    {
        using boost::ut::operator""_test;
        g_Allocator = &KtlSystem::GlobalNonPagedAllocator();
        "KStringView/CompareEdge"_test = [] { CompareEdgeTests<wchar_t>(); };
        "KStringView/CompareEdgeA"_test = [] { CompareEdgeTests<char>(); };
        "KStringView/DynReplace"_test = [] { expect(ktl::status::succeeded(DynReplace<wchar_t>())); };
        "KStringView/DynReplaceA"_test = [] { expect(ktl::status::succeeded(DynReplace<char>())); };
        "KStringView/StripWhitespace"_test = [] { expect(ktl::status::succeeded(StripWhitespace<wchar_t>())); };
        "KStringView/StripWhitespaceA"_test = [] { expect(ktl::status::succeeded(StripWhitespace<char>())); };
        "KStringView/PrependTests"_test = [] { expect(ktl::status::succeeded(PrependTests<wchar_t>())); };
        "KStringView/PrependTestsA"_test = [] { expect(ktl::status::succeeded(PrependTests<char>())); };
        "KStringView/KWStringInterop"_test = [] { expect(ktl::status::succeeded(KWStringInterop())); };
        "KStringView/UnencodeEscapeTest"_test = [] { expect(ktl::status::succeeded(UnencodeEscapeTest<wchar_t>())); };
        "KStringView/UnencodeEscapeTestA"_test = [] { expect(ktl::status::succeeded(UnencodeEscapeTest<char>())); };
        "KStringView/ConstructorsTest"_test = [] { expect(ktl::status::succeeded(ConstructorsTest<wchar_t>())); };
        "KStringView/ConstructorsTestA"_test = [] { expect(ktl::status::succeeded(ConstructorsTest<char>())); };
        "KStringView/SearchTests"_test = [] { expect(ktl::status::succeeded(SearchTests<wchar_t>())); };
        "KStringView/SearchTestsA"_test = [] { expect(ktl::status::succeeded(SearchTests<char>())); };
        "KStringView/InsertRemoveConcat"_test = [] { expect(ktl::status::succeeded(InsertRemoveConcat<wchar_t>())); };
        "KStringView/InsertRemoveConcatA"_test = [] { expect(ktl::status::succeeded(InsertRemoveConcat<char>())); };
        "KStringView/FindAndMatchTest"_test = [] { expect(ktl::status::succeeded(FindAndMatchTest<wchar_t>())); };
        "KStringView/FindAndMatchTestA"_test = [] { expect(ktl::status::succeeded(FindAndMatchTest<char>())); };
        "KStringView/GuidConvert"_test = [] { expect(ktl::status::succeeded(GuidConvert<wchar_t>())); };
        "KStringView/GuidConvertA"_test = [] { expect(ktl::status::succeeded(GuidConvert<char>())); };
        "KStringView/LeftRightSub"_test = [] { expect(ktl::status::succeeded(LeftRightSub<wchar_t>())); };
        "KStringView/LeftRightSubA"_test = [] { expect(ktl::status::succeeded(LeftRightSub<char>())); };
        "KStringView/Conversions"_test = [] { expect(ktl::status::succeeded(Conversions<wchar_t>())); };
        "KStringView/ConversionsA"_test = [] { expect(ktl::status::succeeded(Conversions<char>())); };
        "KStringView/Conversions2"_test = [] { expect(ktl::status::succeeded(Conversions2<wchar_t>())); };
        "KStringView/Conversions2A"_test = [] { expect(ktl::status::succeeded(Conversions2<char>())); };
        "KStringView/KLocalStringTests"_test = [] { expect(ktl::status::succeeded(KLocalStringTests<wchar_t>())); };
        "KStringView/KLocalStringTestsA"_test = [] { expect(ktl::status::succeeded(KLocalStringTests<char>())); };
        "KStringView/KDynStringTests"_test = [] { expect(ktl::status::succeeded(KDynStringTests<wchar_t>())); };
        "KStringView/KDynStringTestsA"_test = [] { expect(ktl::status::succeeded(KDynStringTests<char>())); };
        "KStringView/KStringTests"_test = [] { expect(ktl::status::succeeded(KStringTests<wchar_t>())); };
        "KStringView/KStringTestsA"_test = [] { expect(ktl::status::succeeded(KStringTests<char>())); };
        "KStringView/KBufferStringTests"_test = [] { expect(ktl::status::succeeded(KBufferStringTests<wchar_t>())); };
        "KStringView/KBufferStringTestsA"_test = [] { expect(ktl::status::succeeded(KBufferStringTests<char>())); };
        "KStringView/DateConversions"_test = [] { expect(ktl::status::succeeded(DateConversions<wchar_t>())); };
        "KStringView/DateConversionsA"_test = [] { expect(ktl::status::succeeded(DateConversions<char>())); };
        "KStringView/AnsiConversion"_test = [] { expect(ktl::status::succeeded(AnsiConversion())); };
        "KStringView/SearchAndReplace"_test = [] { expect(ktl::status::succeeded(SearchAndReplace<wchar_t>())); };
        "KStringView/SearchAndReplaceA"_test = [] { expect(ktl::status::succeeded(SearchAndReplace<char>())); };
        "KStringView/UnicodeStringTest"_test = [] { expect(ktl::status::succeeded(UnicodeStringTest())); };
        "KStringView/MeasureThisTests"_test = [] { expect(ktl::status::succeeded(MeasureThisTests<wchar_t>())); };
        "KStringView/MeasureThisTestsA"_test = [] { expect(ktl::status::succeeded(MeasureThisTests<char>())); };
    };
}
