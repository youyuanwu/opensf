/*++

Copyright (c) Microsoft Corporation

Module Name:

    KVariantTests.cpp

Abstract:

    This file contains test case implementations.

--*/

import std;
import opensf.ktl;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

KAllocator* g_Allocator = nullptr;


// {13AE2A2F-D87B-4796-8694-621C3A908D30}
static const opensf::guid Test_GUID_1 =
{ 0x13ae2a2f, 0xd87b, 0x4796, { 0x86, 0x94, 0x62, 0x1c, 0x3a, 0x90, 0x8d, 0x30 } };

// {13AE2A2F-D87B-4796-8694-621C3A908D32}
static const opensf::guid Test_GUID_2 =
{ 0x13ae2a2f, 0xd87b, 0x4796, { 0x86, 0x94, 0x62, 0x1c, 0x3a, 0x90, 0x8d, 0x32 } };


// BasicNumericTest
//
// Test construction of all types except SPtr-based
//
ktl::StatusCode BasicNumericTests()
{
    std::printf("Basic numeric tests\n");

    KVariant vEmpty;
    KVariant v1(std::uint32_t{100});
    KVariant v2(std::int32_t{200});
    KVariant v3(std::int64_t{300});
    KVariant v4(std::uint64_t{400});

    KVariant v5 = vEmpty;
    if (!v5.IsEmpty())
    {
        return ktl::status::unsuccessful;
    }

    v5 = v1;
    if (v5.Type() != KVariant::Type_ULONG || static_cast<std::uint32_t>(v5) != 100)
    {
        return ktl::status::unsuccessful;
    }

    v5 = v2;
    if (v5.Type() != KVariant::Type_LONG || static_cast<std::int32_t>(v5) != 200)
    {
        return ktl::status::unsuccessful;
    }

    v5 = v3;
    if (v5.Type() != KVariant::Type_LONGLONG || static_cast<std::int64_t>(v5) != 300)
    {
        return ktl::status::unsuccessful;
    }

    v5 = v4;
    if (v5.Type() != KVariant::Type_ULONGLONG || static_cast<std::uint64_t>(v5) != 400)
    {
        return ktl::status::unsuccessful;
    }

    std::printf("BasicNumericTests() passed\n");

    v5 = (opensf::guid) Test_GUID_1;

    if (opensf::guid(v5) == Test_GUID_2)
    {
        return ktl::status::unsuccessful;
    }

    if (opensf::guid(v5) != Test_GUID_1)
    {
        return ktl::status::unsuccessful;
    }

    v5.Clear();
    if (!v5.IsEmpty())
    {
        return ktl::status::unsuccessful;
    }


    KVariant b1(std::uint8_t{true});
    b1 = std::uint8_t{false};

    std::uint8_t x = true;
    KVariant b2(x);

    b2 = b1;

    if (b2.Type() != KVariant::Type_BOOLEAN || static_cast<std::uint8_t>(b2) != false)
    {
        return ktl::status::unsuccessful;
    }

    KVariant test;

    b2.CloneTo(test, *g_Allocator);

    KVariant b3(test);
    b2 = b3;

    if (b2.Type() != KVariant::Type_BOOLEAN || static_cast<std::uint8_t>(b2) != false)
    {
        return ktl::status::unsuccessful;
    }
    return ktl::status::success;
}

//
//  BasicCopyConstructTests
//
//  Test all bitwise copy constructors
//
ktl::StatusCode
BasicCopyConstructTests()
{
    KVariant vEmpty;
    KVariant v1(std::uint32_t{100});
    KVariant v2(std::int32_t{200});
    KVariant v3(std::int64_t{300});
    KVariant v4(std::uint64_t{400});
    KVariant v5(Test_GUID_1);

    KVariant cv0(vEmpty);
    KVariant cv1(v1);
    KVariant cv2(v2);
    KVariant cv3(v3);
    KVariant cv4(v4);
    KVariant cv5(v5);

    if (cv0.Type() != KVariant::Type_EMPTY)
    {
        return ktl::status::unsuccessful;
    }

    KVariant ce2;
    ce2 = cv1;
    ce2 = cv0;
    if (ce2.Type() != KVariant::Type_EMPTY)
    {
        return ktl::status::unsuccessful;
    }


    if (cv1.Type() != KVariant::Type_ULONG || static_cast<std::uint32_t>(cv1) != 100)
    {
        return ktl::status::unsuccessful;
    }

    if (cv2.Type() != KVariant::Type_LONG || static_cast<std::int32_t>(cv2) != 200)
    {
        return ktl::status::unsuccessful;
    }

    if (cv3.Type() != KVariant::Type_LONGLONG || static_cast<std::int64_t>(cv3) != 300)
    {
        return ktl::status::unsuccessful;
    }

    if (cv4.Type() != KVariant::Type_ULONGLONG || static_cast<std::uint64_t>(cv4) != 400)
    {
        return ktl::status::unsuccessful;
    }

    if (cv5.Type() != KVariant::Type_GUID || opensf::guid(cv5) != Test_GUID_1)
    {
        return ktl::status::unsuccessful;
    }

    KMemRef mref;
    mref._Address = &cv5;

    mref._Param = 99;
    mref._Size = 98;
    KVariant v10(mref);
    KVariant v11;
    v11 = v10;
    KVariant v9(v11);
    v10 = v9;
    v9.Clear();
    v10 = v11;

    if (v10.Type() != KVariant::Type_KMemRef)
    {
        return ktl::status::unsuccessful;
    }

    if (KMemRef(v10)._Address != &cv5 || KMemRef(v10)._Param != 99 || KMemRef(v10)._Size != 98)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}


//////////////////////////////////////////////////////////////////////////////////////


ktl::StatusCode
DateTimeTests()
{
    KDateTime dtStart(KDateTime::Now());
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    KDateTime dtStop(KDateTime::Now());

    KDuration Elapsed = dtStop - dtStart;

    // LONGLONG Milliseconds =
        Elapsed.Milliseconds();

    KVariant v1(dtStart);

    if (v1.Type() != KVariant::Type_KDateTime)
    {
        return ktl::status::unsuccessful;
    }

    KVariant v2;
    v2 = Elapsed;
    KVariant v3(v2);
    v1 = v3;

    if (v2.Type() != KVariant::Type_KDuration)
    {
        return ktl::status::unsuccessful;
    }

    if (KDuration(v2) != KDuration(Elapsed))
    {
        return ktl::status::unsuccessful;
    }

    KString::SPtr Tmp;
    if (!v2.ToString(*g_Allocator, Tmp))
    {
        return ktl::status::unsuccessful;
    }

    std::printf("Duration string is %s\n", Utf16To8(static_cast<wchar_t*>(*Tmp)).c_str());

    if (v1.Type() != KVariant::Type_KDuration)
    {
        return ktl::status::unsuccessful;
    }

    v1 = dtStart;

    if (KDateTime(v1) != KDateTime(dtStart))
    {
        return ktl::status::unsuccessful;
    }

    KVariant dt(Elapsed);

    for (std::uint32_t i = 0;i < 100; i++)
    {
        KDuration More;
        More.SetSeconds(45);
        dt = (KDuration(dt) += More);

        KString::SPtr Tmp1;
        if (!dt.ToString(*g_Allocator, Tmp1))
        {
            return ktl::status::unsuccessful;
        }

        std::printf("Duration string is %s\n", Utf16To8(static_cast<wchar_t*>(*Tmp1)).c_str());


        KVariant vReverse = KVariant::Create(
            *Tmp1,
            KVariant::Type_KDuration,
            *g_Allocator
            );

        if (!vReverse)
        {
            return ktl::status::unsuccessful;
        }

        if (KDuration(vReverse) != KDuration(dt))
        {
            return ktl::status::unsuccessful;
        }
    }

    std::printf("DateTime tests passed\n");
    return ktl::status::success;
}

ktl::StatusCode
BasicStringTests()
{
   // Allocate a KString::SPtr
   KString::SPtr Str = KString::Create(L"ABCD", *g_Allocator);


   KVariant v1;
   KVariant v2(Str);

   v1 = v2;
   v2.Clear();

   // Assign
   KString::SPtr Str2 = v1;
   v1.Clear();

   v2 = Str2;

   if (KString::SPtr(v2)->Compare(KStringView(L"ABCD")) != 0)
   {
       return ktl::status::unsuccessful;
   }

   // Reassign

   KString::SPtr Str3 = KString::Create(L"XXXX", *g_Allocator);
   KString::SPtr Str4 = KString::Create(L"YYYY", *g_Allocator);

   v2 = Str3;
   v1 = Str4;

   v1 = v2;
   v2 = Str;
   v2 = v1;

   if (KString::SPtr(v2)->Compare(KStringView(L"XXXX")) != 0)
   {
       return ktl::status::unsuccessful;
   }

   // Wipe out the string and make it a number

   v1 = std::int32_t{33};

   if (static_cast<std::int32_t>(v1) != std::int32_t{33})
   {
        return ktl::status::unsuccessful;
   }

   std::printf("Basic string tests passed\n");

   // Clone tests

   KVariant s1(Str);

   KVariant s2;
   if (!s1.CloneTo(s2, *g_Allocator))
   {
      return ktl::status::unsuccessful;
   }

   if (KString::SPtr(s2)->Compare(*KString::SPtr(s1)) != 0)
   {
      return ktl::status::unsuccessful;
   }

   KString::SPtr(s2)->ReplaceChar(0, L'X');
   KString::SPtr(s2)->ReplaceChar(3, L'Z');

   if (KString::SPtr(s2)->Compare(*KString::SPtr(s1)) == 0)
   {
      return ktl::status::unsuccessful;
   }

   KVariant s3;
   s3 = s2;            // assign
   KVariant s4(s3);    // copy cons truct

   if (KString::SPtr(s4)->Compare(KStringView(L"XBCZ")) != 0)
   {
      return ktl::status::unsuccessful;
   }

   if (KString::SPtr(s1)->Compare(KStringView(L"ABCD")) != 0)
   {
      return ktl::status::unsuccessful;
   }

   const opensf::utf16::counted_string& Ustr = (opensf::utf16::counted_string) s1;
   KWString x(KtlSystem::GlobalNonPagedAllocator(), Ustr);

   if (x.Compare(KWString(KtlSystem::GlobalNonPagedAllocator(), L"ABCD")) != 0)
   {
      return ktl::status::unsuccessful;
   }

   // KVariant string creation ambiguity

   KVariant t1 = KVariant::Create(L"abc", *g_Allocator);

   KVariant t2 = KVariant::Create(KStringView(L"abcd"), *g_Allocator);

   KStringView xx = t2;
   if (!xx.IsNullTerminated())
   {
       return ktl::status::unsuccessful;
   }
   ((KStringView&)t1).ReplaceChar(0, L'x');

   if (((KStringView&)t1).Compare(KStringView(L"xbc")) != 0)
   {
       return ktl::status::unsuccessful;
   }

   return ktl::status::success;
}


ktl::StatusCode
ConvertTests()
{
    {
     KVariant v1_a(std::int32_t{10});

     std::int64_t v1_b;
     if (!v1_a.Convert(v1_b) || v1_b != 10)
     {
        return ktl::status::unsuccessful;
     }

     std::uint64_t v1_c;
     if (!v1_a.Convert(v1_c) || v1_c != 10)
     {
         return ktl::status::unsuccessful;
     }

     std::uint32_t v1_d;
     if (!v1_a.Convert(v1_d) || v1_d != 10)
     {
        return ktl::status::unsuccessful;
     }
    }

    {
     KVariant v1_a(std::int64_t{10});

     std::int32_t v1_b;
     if (!v1_a.Convert(v1_b) || v1_b != 10)
     {
        return ktl::status::unsuccessful;
     }

     std::uint64_t v1_c;
     if (!v1_a.Convert(v1_c) || v1_c != 10)
     {
         return ktl::status::unsuccessful;
     }

     std::uint32_t v1_d;
     if (!v1_a.Convert(v1_d) || v1_d != 10)
     {
        return ktl::status::unsuccessful;
     }
    }

    {
     KVariant v1_a(std::uint32_t{10});

     std::int32_t v1_b;
     if (!v1_a.Convert(v1_b) || v1_b != 10)
     {
        return ktl::status::unsuccessful;
     }

     std::uint64_t v1_c;
     if (!v1_a.Convert(v1_c) || v1_c != 10)
     {
         return ktl::status::unsuccessful;
     }

     std::int64_t v1_d;
     if (!v1_a.Convert(v1_d) || v1_d != 10)
     {
        return ktl::status::unsuccessful;
     }
    }


    {
     KVariant v1_a(std::uint64_t{10});

     std::int32_t v1_b;
     if (!v1_a.Convert(v1_b) || v1_b != 10)
     {
        return ktl::status::unsuccessful;
     }

     std::int64_t v1_c;
     if (!v1_a.Convert(v1_c) || v1_c != 10)
     {
         return ktl::status::unsuccessful;
     }

     std::uint32_t v1_d;
     if (!v1_a.Convert(v1_d) || v1_d != 10)
     {
        return ktl::status::unsuccessful;
     }
    }

    KVariant v2(std::int64_t{123});
    KString::SPtr v2str;
    if (!v2.ToString(*g_Allocator, v2str))
    {
        return ktl::status::unsuccessful;
    }

    if (v2str->Compare(KStringView(L"123")) != 0)
    {
        return ktl::status::unsuccessful;
    }


    //

    KVariant str = KVariant::Create(L"123", *g_Allocator);

    std::int32_t n1;
    std::uint32_t n2;
    std::int64_t n3;
    std::uint64_t n4;
    str.Convert(n1);
    str.Convert(n2);
    str.Convert(n3);
    str.Convert(n4);

    if (n1 != 123 || n2 != 123 || n3 != 123 || n4 != 123)
    {
        return ktl::status::unsuccessful;
    }

    str = KVariant::Create(L"{13AE2A2F-D87B-4796-8694-621C3A908D30}", *g_Allocator);

    opensf::guid g;
    if (!str.Convert(g))
    {
        return ktl::status::unsuccessful;
    }

    if (g != Test_GUID_1)
    {
        return ktl::status::unsuccessful;
    }

    str = KVariant::Create(L"http://www.google.com", *g_Allocator);

    KUri::SPtr Tmp;
    if (!str.Convert(*g_Allocator, Tmp))
    {
        return ktl::status::unsuccessful;
    }

    if (!Tmp->IsValid())
    {
        return ktl::status::unsuccessful;
    }

    if (Tmp->Get(KUriView::eHost).Compare(KStringView(L"www.google.com")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KBuffer::SPtr Buf;
    if (!str.Convert(*g_Allocator, Buf))
    {
        return ktl::status::unsuccessful;
    }

    KStringView ViewOfBuf((wchar_t*)Buf->GetBuffer(), Buf->QuerySize()/2, (Buf->QuerySize()/2)-1);

    if (ViewOfBuf.Compare(KStringView(L"http://www.google.com")) != 0)
    {
        return ktl::status::unsuccessful;
    }
    return ktl::status::success;
}

ktl::StatusCode
KBufferTests()
{
    KBuffer::SPtr Tmp;
    ktl::StatusCode Res = KBuffer::Create(1024, Tmp, *g_Allocator);

    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    std::memset(Tmp->GetBuffer(), 'Z', 1024);


    KVariant t(Tmp);

    KVariant x;
    x = t;
    KVariant z(x);
    t.Clear();
    x.Clear();

    KBuffer::SPtr Buf = (KBuffer::SPtr) z;


    return ktl::status::success;

}

ktl::StatusCode
UriTests()
{
    KUriView v(L"http://google.com");
    KUri::SPtr Tmp;

    ktl::StatusCode Res = KUri::Create(v, *g_Allocator, Tmp);

    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    KVariant u1;
    u1 = Tmp;
    KVariant u2(u1);
    u1.Clear();

    KUri::SPtr TheUri = (KUri::SPtr) u2;

    std::printf("URI = %s\n", Utf16To8(static_cast<wchar_t const*>(*TheUri)).c_str());

    KUriView Test = u2;

    std::printf("URI = %s\n", Utf16To8(static_cast<wchar_t const*>(u2)).c_str());

    KVariant x;
    u2.CloneTo(x, *g_Allocator);
    u2.Clear();

    std::printf("URI = %s\n", Utf16To8(static_cast<wchar_t const*>(x)).c_str());

    KVariant vv = KVariant::Create(KStringView(L"http://www.bing.com"), KVariant::Type_KUri_SPtr, *g_Allocator);
    if (!vv)
    {
        return ktl::status::unsuccessful;
    }

    std::printf("URI = %s\n", Utf16To8(static_cast<wchar_t const*>(vv)).c_str());

    return ktl::status::success;
}

ktl::StatusCode
ToStringTests()
{
    KVariant v1;
    KString::SPtr Str;

    if (!v1.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    if (Str->Compare(KStringView(L"")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KVariant v2(std::int32_t{12});
    if (!v2.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }

    if (Str->Compare(KStringView(L"12")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KVariant v3(std::int64_t{-13});
    if (!v3.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    if (Str->Compare(KStringView(L"-13")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KVariant v4(std::uint32_t{14});
    if (!v4.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    if (Str->Compare(KStringView(L"14")) != 0)
    {
        return ktl::status::unsuccessful;
    }


    KVariant v5(std::uint64_t{1500});
    if (!v5.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    if (Str->Compare(KStringView(L"1500")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KVariant v6(Test_GUID_1);
    if (!v6.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    if (Str->CompareNoCase(KStringView(L"{13AE2A2F-D87B-4796-8694-621C3A908D30}")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KVariant v7(std::uint8_t{true});
    if (!v7.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    if (Str->CompareNoCase(KStringView(L"true")) != 0)
    {
        return ktl::status::unsuccessful;
    }
    v7 = std::uint8_t{false};
    if (!v7.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    if (Str->CompareNoCase(KStringView(L"False")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KDateTime t(KDateTime::Now());
    KVariant vt(t);
    if (!vt.ToString(*g_Allocator, Str))
    {
        return ktl::status::unsuccessful;
    }
    std::printf("The date is %s\n", Utf16To8(static_cast<wchar_t*>(*Str)).c_str());

    KString::SPtr Str2;
    if (!vt.ToString(*g_Allocator, Str2))
    {
        return ktl::status::unsuccessful;
    }
    std::printf("The recreated date is %s\n", Utf16To8(static_cast<wchar_t*>(*Str2)).c_str());


    return ktl::status::success;
}


// Basic string tests

ktl::StatusCode Test2(KAllocator& Alloc)
{
    KVariant v1 = KVariant::Create(KStringView(L"A string"), KVariant::Type_KString_SPtr, Alloc);
    wchar_t const* Test = L"A string";
    KVariant v2;
    KVariant v3(v1);

    wchar_t* pTest = static_cast<wchar_t*>(v1);
    if (std::wcscmp(Test, pTest) != 0)
    {
        std::printf("FAILURE: Test2() (a) Basic comparison failed\n");
        return ktl::status::unsuccessful;
    }

    v2 = v1;

    if (std::wcscmp(Test, v2) != 0)
    {
        std::printf("FAILURE: Test2() (b) Basic comparison failed\n");
        return ktl::status::unsuccessful;
    }

    if (std::wcscmp(Test, v3) != 0)
    {
        std::printf("FAILURE: Test2() (c) Basic comparison failed\n");
        return ktl::status::unsuccessful;
    }

    opensf::utf16::counted_string pu = v3;

    if (std::wcscmp(pu.Buffer, Test) != 0)
    {
        std::printf("FAILURE: Test3() (d) Basic comparison failed\n");
        return ktl::status::unsuccessful;
    }

    v3 = std::uint32_t{33};

    if (static_cast<std::uint32_t>(v3) != 33)
    {
        std::printf("FAILURE: Test4() (e) Conversion to new type failed\n");
        return ktl::status::unsuccessful;
    }

    v3 = v2;

    if (std::wcscmp(Test, v3) != 0)
    {
        std::printf("FAILURE: Test2() (f) Conversion back to string failed\n");
        return ktl::status::unsuccessful;
    }

    std::printf("Test2() Succeeded\n");
    return ktl::status::success;

}


ktl::StatusCode ExecuteSubtests(KAllocator& Alloc)
{
    ktl::StatusCode Result;

    Result = Test2(Alloc);
    if (!ktl::status::succeeded(Result))
    {
        return Result;
    }

    std::printf("KVariant tests completed\n");

    return ktl::status::success;
}

namespace
{
    const boost::ut::suite<"KVariant"> tests = []
    {
        using boost::ut::operator""_test;
        g_Allocator = &KtlSystem::GlobalNonPagedAllocator();
        "KVariant/BasicNumericTests"_test = [] { expect(ktl::status::succeeded(BasicNumericTests())); };
        "KVariant/BasicCopyConstructTests"_test = [] { expect(ktl::status::succeeded(BasicCopyConstructTests())); };
        "KVariant/BasicStringTests"_test = [] { expect(ktl::status::succeeded(BasicStringTests())); };
        "KVariant/ToStringTests"_test = [] { expect(ktl::status::succeeded(ToStringTests())); };
        "KVariant/DateTimeTests"_test = [] { expect(ktl::status::succeeded(DateTimeTests())); };
        "KVariant/KBufferTests"_test = [] { expect(ktl::status::succeeded(KBufferTests())); };
        "KVariant/UriTests"_test = [] { expect(ktl::status::succeeded(UriTests())); };
        "KVariant/ConvertTests"_test = [] { expect(ktl::status::succeeded(ConvertTests())); };
    };
}
