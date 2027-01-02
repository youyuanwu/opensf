/*++

Copyright (c) Microsoft Corporation

Module Name:

    KUriTests.cpp

Abstract:

    This file contains test case implementations.

--*/

import std;
import opensf.ktl;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

KAllocator* g_Allocator = nullptr;

wchar_t const* LegalUris[] =
{
    L"foo#",

    // Mainline simple cases

    L"foo-2://",
    L"foo:",
    L"foo+1:",
    L"foo.a.b://",

    L"foo://b",
    L"foo://b/c"
    L"foo://bb/cc"

    // Schemeless

    L"foo",
    L"foo/a",
    L"foo#",
    L"foo?#",
    L"foo?a#b",
    L"124abc/foo"

    L"//foo",
    L"//foo/a",

    // Complex authority

    L"foo://b.a",
    L"foo://b.a:80",
    L"foo://[fe80::202:b3ff:fe1e:8329]",      // ipv6 inset
    L"foo://[fe80::202:b3ff:fe1e:8329]:80",
    L"foo://121.32.355.12:80",

    // Fragment weirdness

    L"foo:#",
    L"foo://#",
    L"foo://b#",
    L"foo://b/c#",
    L"foo://bb/cc#"

    L"foo:#f",
    L"foo://#f",
    L"foo://b#f",
    L"foo://b/c#f",
    L"foo://bb/cc#f",

    // Query string

    L"foo://b/cc?",
    L"foo://b/cc?a",
    L"foo://b/cc?ab",
    L"foo://b/cc?abc=def",

    // Delimiters

    L"foo://b/cc?abc=def&xyz=123",
    L"foo://b/cc?abc=def|xyz=123",
    L"foo://b/cc?abc=def,xyz=123",
    L"foo://b/cc?abc=def;xyz=123",
    L"foo://b/cc?abc=def+xyz=123",

    // Authorityless

    L"foo:b",
    L"foo:b/c",
    L"foo:/bb/cc",
    L"foo:./bb/cc",
    L"foo:../bb/cc",

    // Weird
    L"foo://",
    L"http://fred/"
    L"//fred/"

};

wchar_t const* IllegalUris[] =
{
    L"foo~x://a",
    L"1foo://a",
    L"foo://[abc]",
    L"foo:/[abc]"
};


void PrintStr(KStringView& v)
{
    std::printf("%s", Utf16To8(v.AsView()).c_str());
}

void DumpUri(
    /* [in] */ KDynUri& Uri
    )
{
    std::printf("\n---Uri Parse Result:---\n");
    std::printf("IsValid    = %s\n", Uri.IsValid() ? "TRUE" : "FALSE");
    if (!Uri.IsValid())
    {
        std::printf("!!! Error at position %u\n", Uri.GetErrorPosition());
    }
    std::printf("StdQueryStr= %s\n", Uri.HasStandardQueryString() ? "TRUE" : "FALSE");

    std::printf("Raw         = ");
    PrintStr(Uri.Get(KUriView::eRaw));
    std::printf("\n");

    std::printf("Scheme      = ");
    PrintStr(Uri.Get(KUriView::eScheme));
    std::printf("\n");

    std::printf("Path        = ");
    PrintStr(Uri.Get(KUriView::ePath));
    std::printf("\n");

    if (Uri.Has(KUri::ePath))
    {
        for (std::uint32_t i = 0; i < Uri.GetSegmentCount(); i++)
        {
            KStringView s;
            Uri.GetSegment(i, s);
            std::printf("    Segment [%u] = ", i);
            PrintStr(s);
            std::printf("\n");
        }
    }

    std::printf("Authority   = ");
    PrintStr(Uri.Get(KUriView::eAuthority));
    std::printf("\n");

    std::printf("Host        = ");
    PrintStr(Uri.Get(KUriView::eHost));
    std::printf("\n");

    std::printf("Port        = %u", Uri.GetPort());
    std::printf("\n");

    std::printf("QueryString = ");
    PrintStr(Uri.Get(KUriView::eQueryString));
    std::printf("\n");

    std::printf("Fragment    = ");
    PrintStr(Uri.Get(KUriView::eFragment));
    std::printf("\n");

    if (Uri.Has(KUriView::eQueryString) && Uri.HasStandardQueryString())
    {
        for (std::uint32_t i = 0; i < Uri.GetQueryStringParamCount(); i++)
        {
            KStringView p, v;
            Uri.GetQueryStringParam(i, p, v);

            std::printf("Query string [%u]  : ", i);
            PrintStr(p);
            std::printf(" = ");
            PrintStr(v);
            std::printf("\n");
        }
    }


    std::printf("----------------------------------\n");
}


ktl::StatusCode ValidationSuite()
{
    for (auto uri : LegalUris)
    {
        KStringView x(uri);
        KUriView vv(x);
        if (!vv.IsValid())
        {
            return ktl::status::unsuccessful;
        }
    }

    return ktl::status::success;
}


ktl::StatusCode BasicKUriViewTest()
{
    KUriView v1(L"http://foo:82/a/b?x=y#ff");
    if (v1.IsEmpty() || !v1.IsValid())
    {
        return ktl::status::unsuccessful;
    }

    KStringView sc = v1.Get(KUriView::eScheme);
    if (sc.Compare(KStringView(L"http")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KStringView host = v1.Get(KUriView::eHost);
    if (host.Compare(KStringView(L"foo")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    auto const Port = v1.GetPort();
    if (Port != 82)
    {
        return ktl::status::unsuccessful;
    }

    KStringView auth = v1.Get(KUriView::eAuthority);
    if (auth.Compare(KStringView(L"foo:82")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KStringView path = v1.Get(KUriView::ePath);
    if (path.Compare(KStringView(L"a/b")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KStringView q = v1.Get(KUriView::eQueryString);
    if (q.Compare(KStringView(L"x=y")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KStringView fr = v1.Get(KUriView::eFragment);
    if (fr.Compare(KStringView(L"ff")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}


ktl::StatusCode BasicKUriViewTest_Const()
{
    const KUriView v1(L"http://foo:82/a/b?x=y#ff");
    if (v1.IsEmpty() || !v1.IsValid())
    {
        return ktl::status::unsuccessful;
    }

    const KStringView sc = v1.Get(KUriView::eScheme);
    if (sc.Compare(KStringView(L"http")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    const KStringView host = v1.Get(KUriView::eHost);
    if (host.Compare(KStringView(L"foo")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    auto const Port = v1.GetPort();
    if (Port != 82)
    {
        return ktl::status::unsuccessful;
    }

    const KStringView auth = v1.Get(KUriView::eAuthority);
    if (auth.Compare(KStringView(L"foo:82")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    const KStringView path = v1.Get(KUriView::ePath);
    if (path.Compare(KStringView(L"a/b")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    const KStringView q = v1.Get(KUriView::eQueryString);
    if (q.Compare(KStringView(L"x=y")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    const KStringView fr = v1.Get(KUriView::eFragment);
    if (fr.Compare(KStringView(L"ff")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

void
ComparisonOperatorTests()
{
    KUriView uri1(L"fabric:/a");
    KUriView uri2(L"fabric:/a");
    KUriView uri3(L"fabric:/b");

    expect(uri1 == uri2) << fatal;
    expect((uri1 == uri3) == false) << fatal;

    expect(uri1 != uri3) << fatal;
    expect((uri1 != uri2) == false) << fatal;
}


ktl::StatusCode KUriViewTest2()
{
    KUriView v1(L"http://foo:82/a/b");
    if (v1.IsEmpty() || !v1.IsValid())
    {
        return ktl::status::unsuccessful;
    }

    KStringView sc = v1.Get(KUriView::eScheme);
    if (sc.Compare(KStringView(L"http")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KStringView host = v1.Get(KUriView::eHost);
    if (host.Compare(KStringView(L"foo")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    auto const Port = v1.GetPort();
    if (Port != 82)
    {
        return ktl::status::unsuccessful;
    }

    KStringView auth = v1.Get(KUriView::eAuthority);
    if (auth.Compare(KStringView(L"foo:82")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    KStringView path = v1.Get(KUriView::ePath);
    if (path.Compare(KStringView(L"a/b")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    if (v1.Has(KUriView::eFragment))
    {
        return ktl::status::unsuccessful;
    }

    if (v1.Has(KUriView::eQueryString))
    {
        return ktl::status::unsuccessful;
    }


    KUriView v2(L"http://foo:82/a/b");

    if (!v2.Compare(KUriView::eScheme, v1))
    {
        return ktl::status::unsuccessful;
    }

    if (!v2.Compare(KUriView::ePath, v1))
    {
        return ktl::status::unsuccessful;
    }

    KUriView v3(L"http://foo:82/c/b");
    if (v3.Compare(KUriView::ePath, v1))
    {
        return ktl::status::unsuccessful;
    }

    if (v3.Compare(v1) == true)
    {
        return ktl::status::unsuccessful;
    }

    if (v3.Compare(KUriView(L"http://foo:82/c/b")) == false)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

ktl::StatusCode KDynUriViewTest()
{
    KDynUri v2(KStringView(L"http://foo:82/a/bc?a1=b2|c3=d4"), *g_Allocator);
    KDynUri v1(*g_Allocator);
    v1.Set(v2);

    if (v1.IsEmpty() || !v1.IsValid())
    {
        return ktl::status::unsuccessful;
    }

    if (v1.GetSegmentCount() != 2)
    {
        return ktl::status::unsuccessful;
    }


    KStringView seg;
    v1.GetSegment(0, seg);
    if (seg.Compare(KStringView(L"a")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    v1.GetSegment(1, seg);
    if (seg.Compare(KStringView(L"bc")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    auto const QCount = v1.GetQueryStringParamCount();
    if (QCount != 2)
    {
        return ktl::status::unsuccessful;
    }

    KStringView p, v;

    v1.GetQueryStringParam(0, p, v);
    if (p.Compare(KStringView(L"a1")) != 0)
    {
        return ktl::status::unsuccessful;
    }
    if (v.Compare(KStringView(L"b2")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    v1.GetQueryStringParam(1, p, v);
    if (p.Compare(KStringView(L"c3")) != 0)
    {
        return ktl::status::unsuccessful;
    }
    if (v.Compare(KStringView(L"d4")) != 0)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}


ktl::StatusCode
GetRelativeUri()
{
    KUri::SPtr RootUri;
    ktl::StatusCode Res;

    // Create two URIs for the sample

    Res = KUri::Create(KStringView(L"rvdtcp://foo:5003/rvd"), *g_Allocator, RootUri);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    KUri::SPtr FullUri;
    Res = KUri::Create(KStringView(L"rvdtcp://foo:5003/rvd/xx/yy/zz"), *g_Allocator, FullUri);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }


    // Now assuming we have the two URIs, get string view of the root

    KStringView RootView = RootUri->Get(KUriView::eRaw);

    KDynString Buf(*g_Allocator);
    if (!Buf.CopyFrom(FullUri->Get(KUriView::eRaw)))
    {
        return ktl::status::insufficient_resources;
    }

    std::uint32_t Pos = 0;
    if (!Buf.Search(RootView, Pos, 0) || Pos != 0)  // Check that the URIs have the same prefix
    {
        return ktl::status::internal_error;   // URIs don't have the same prefix
    }

    Buf.Remove(0, RootView.Length() + 1);    // Already a KStringView so you can just use this
                                             // The +1 gets read of the leading slash
    Buf.SetNullTerminator();            // May or may not be necessary depending on what you do with it

    // Do whatever with it if you want a KWString

    KWString ResultString(*g_Allocator);

    ResultString = Buf;
    return ktl::status::success;
}



ktl::StatusCode
KUriTest()
{
    KUri::SPtr PUri;
    ktl::StatusCode Res;

    Res = KUri::Create(KStringView(L"http://foo:82/a/bc?a1=b2|c3=d4"), *g_Allocator, PUri);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    if (!PUri->IsValid())
    {
        return ktl::status::unsuccessful;
    }

    if (PUri->GetSegmentCount() != 2)
    {
        return ktl::status::unsuccessful;
    }

    KUri::SPtr Copy;

    Res = PUri->Clone(Copy);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    if (PUri->Compare(*Copy) != true)
    {
        return ktl::status::unsuccessful;
    }

    KUri::SPtr Uri2;
    Res = KUri::Create(KStringView(L"http://foo:81/a/bc?a1=b2|c3=d4"), *g_Allocator, Uri2);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    // Only differs by port
    //
    if (PUri->Compare(*Uri2) == true)
    {
        return ktl::status::unsuccessful;
    }

    if (PUri->Compare(KUriView::eScheme | KUriView::eHost | KUriView::ePath | KUriView::eQueryString, *Uri2) != true)
    {
        return ktl::status::unsuccessful;
    }

    // Comparison operator test
    //
    if (*PUri != *Copy)
    {
        return ktl::status::unsuccessful;
    }

    if (*PUri <= *Uri2)
    {
        return ktl::status::unsuccessful;
    }

    if (*Uri2 >= *PUri)
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

ktl::StatusCode
PrefixTests()
{
    KDynUri Base(KStringView(L"foo://a/b"), *g_Allocator);

    KDynUri Candidate1(KStringView(L"foo://a/b?x=y"), *g_Allocator);
    KDynUri Candidate2(KStringView(L"foo://a/b"), *g_Allocator);
    KDynUri Candidate3(KStringView(L"foo://a/b/c"), *g_Allocator);
    KDynUri Candidate4(KStringView(L"foo://a/b/c#af"), *g_Allocator);
    KDynUri Candidate5(KStringView(L"foo://a/b#af"), *g_Allocator);

    KDynUri Candidate6(KStringView(L"foo://a/c"), *g_Allocator);
    KDynUri Candidate7(KStringView(L"foo://a:9/b/c"), *g_Allocator);
    KDynUri Candidate8(KStringView(L"fox://a/b/c"), *g_Allocator);


    if (Base.IsPrefixFor(Candidate1) != true)
    {
        return ktl::status::unsuccessful;
    }

    if (Base.IsPrefixFor(Candidate2) != true)
    {
        return ktl::status::unsuccessful;
    }

    if (Base.IsPrefixFor(Candidate3) != true)
    {
        return ktl::status::unsuccessful;
    }

    if (Base.IsPrefixFor(Candidate4) != true)
    {
        return ktl::status::unsuccessful;
    }

    if (Base.IsPrefixFor(Candidate5) != true)
    {
        return ktl::status::unsuccessful;
    }

    // These should not match

    if (Base.IsPrefixFor(Candidate6) == true)
    {
        return ktl::status::unsuccessful;
    }

    if (Base.IsPrefixFor(Candidate7) == true)
    {
        return ktl::status::unsuccessful;
    }

    if (Base.IsPrefixFor(Candidate8) == true)
    {
        return ktl::status::unsuccessful;

    }

    // Test case from driver

    KDynUri RvdTestBase(KStringView(L"rvd://343659C03-01:5005"), *g_Allocator);
    KDynUri Other(KStringView(L"rvd://343659C03-01:5005/csi/{c43c8c05-0648-3d30-8d70-2b075e3092f0}"), *g_Allocator);

    if (RvdTestBase.IsPrefixFor(Other) == false)
    {
        return ktl::status::unsuccessful;
    }
    return ktl::status::success;
}

ktl::StatusCode
ComposeTests()
{
    KDynUri Base(KStringView(L"foo://a/b"), *g_Allocator);
    KUriView Suffix(L"x/y");

    KUri::SPtr NewUri;
    ktl::StatusCode Res = KUri::Create(Base, Suffix, *g_Allocator, NewUri);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }
    KStringView Result = *NewUri;

    if (Result.Compare(KStringView(L"foo://a/b/x/y")) != 0)
    {
        return ktl::status::unsuccessful;
    }
    return ktl::status::success;
}

void
DumpOutput(
    /* [in] */ std::vector<KDomPath::PToken>& Output
    )
{
    std::printf("\n-------------------------\n");
    for (std::size_t i = 0; i < Output.size(); i++)
    {
        std::printf("Item [%zu] ", i);

        switch (Output[i]._IdentType)
        {
            case KDomPath::eNone:
                std::printf(" : <no type; internal error>\n");
                break;

            case KDomPath::eElement:
                std::printf(" : element\n");
                break;

            case KDomPath::eAttribute:
                std::printf(" : attribute\n");
                break;

            case KDomPath::eArrayElement:
                {
                    std::printf(" : array ");
                    if (Output[i]._LiteralIndex == -1)
                    {
                        std::printf(" ; bounds unspecified\n");
                    }
                    else
                    {
                        std::printf(" ; literal index (%d)\n", Output[i]._LiteralIndex);
                    }
                }
                break;

        }

        std::printf("   Ident = '%s'\n", Utf16To8(Output[i]._Ident).c_str());
        if (!Output[i]._NsPrefix.empty())
        {
            std::printf("   Ns    = %s\n", Utf16To8(Output[i]._NsPrefix).c_str());
        }
        else
        {
            std::printf("   Ns    = (empty)\n");
        }
    }
}


ktl::StatusCode KDomPathTests()
{
    wchar_t const* GoodPaths[] = {
        L"xns:ab",
        L"a/@xns:ccc",
        L"a/b/c[1]/d[2]/@x",
        L"ab[2]/@x",
        L"aa/bb[]",
        L"ab",
        L"a/b",
        L"a/b.c/c_d",
        L"a/b/@x",
        L"a/b/c[1]/@x",
        L"a/ns1:b/c[1]/ns2:d[2]/@ns3:x"
        };

    wchar_t const* BadPaths[] = {
        L"",
        L"/a",
        L"a/b/",
        L"//",
        L"a/b/@@x",
        L"a/b/c[0]/@x@",
        L"a/b/c]/@x",
        L"a/[b]/c[1]/d[2]/@x"
        L"a/ns1::b/"
        };

    for (auto path : GoodPaths)
    {
        KDomPath p(path);
        std::vector<KDomPath::PToken> ParseOutput;

        ktl::StatusCode Res = p.Parse(ParseOutput);

        if (!ktl::status::succeeded(Res))
        {
            return Res;
        }

        DumpOutput(ParseOutput);
    }

    for (auto path : BadPaths)
    {
        KDomPath p(path);
        std::vector<KDomPath::PToken> ParseOutput;

        ktl::StatusCode Res = p.Parse(ParseOutput);

        if (ktl::status::succeeded(Res))
        {
            return ktl::status::internal_error;
        }
    }

    return ktl::status::success;
}

ktl::StatusCode
SuffixTests()
{
    ktl::StatusCode Status;
    KDynUri Tmp1(*g_Allocator);

    Status = Tmp1.Set(KStringView(L"foo://basic/uri"));

    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    KUri::SPtr Main;

    Status = KUri::Create(Tmp1, *g_Allocator, Main);
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    Tmp1.Clear();
    Status = Tmp1.Set(KStringView(L"foo://basic/uri/longer/than/original"));
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    KDynUri Diff(*g_Allocator);
    Status = Main->GetSuffix(Tmp1, Diff);
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    if (!Diff.Compare(KUriView(L"longer/than/original")))
    {
        return ktl::status::unsuccessful;
    }

    // Test query string & fragment


    Tmp1.Clear();
    Status = Tmp1.Set(KStringView(L"foo://basic/uri/longer/than/original?q1=v1&q2=v2#frag"));
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    Status = Main->GetSuffix(Tmp1, Diff);
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    if (!Diff.Compare(KUriView(L"longer/than/original?q1=v1&q2=v2#frag")))
    {
        return ktl::status::unsuccessful;
    }


    // This test failed originally using Winfab URLs
    //
    KDynUri LongUri(*g_Allocator);

    Status = LongUri.Set(KStringView(L"http://RAYMCCMOBILE8:80/pav/svc/fabric:/rvd/testnodeservice:129905745079993957"));
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    Status = Tmp1.Set(KStringView(L"http://RAYMCCMOBILE8:80/pav/svc/fabric:/rvd/testnodeservice:129905745079993957"));
    Diff.Clear();
    Status = LongUri.GetSuffix(Tmp1, Diff);
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    //
    // Root URI
    //
    KDynUri RootUri(*g_Allocator);

    Status = RootUri.Set(KStringView(L"http://fred/"));
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    Status = Tmp1.Set(KStringView(L"http://fred/nodes/mynode/blah"));
    Diff.Clear();
    Status = RootUri.GetSuffix(Tmp1, Diff);
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    KDynUri RootUri2(*g_Allocator);

    Status = RootUri2.Set(KStringView(L"//fred/"));
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }

    Status = Tmp1.Set(KStringView(L"//fred/nodes/mynode/blah"));
    Diff.Clear();
    Status = RootUri2.GetSuffix(Tmp1, Diff);
    if (!ktl::status::succeeded(Status))
    {
        return ktl::status::unsuccessful;
    }


    return ktl::status::success;
}

ktl::StatusCode
WildcardTests()
{
    KUriView Auth(L"foo://*/blah/blah2");
    KUriView Test(L"foo://auth/blah/blah2");
    KUriView Test2(L"foo://xx/blah/blah2");

    if (Auth.Compare(Test))
    {
        return ktl::status::unsuccessful;
    }

    if (Auth.Compare(KUriView::eLiteralHost, Test))
    {
        return ktl::status::unsuccessful;
    }

    if (!Auth.Compare(KUriView::eHost, Test))
    {
        return ktl::status::unsuccessful;
    }

    if (!Auth.Compare(KUriView::eHost, Test2))
    {
        return ktl::status::unsuccessful;
    }

    if (!Auth.Compare(KUriView::eScheme | KUriView::ePath, Test))
    {
        return ktl::status::unsuccessful;
    }

    return ktl::status::success;
}

extern std::span<char const* const> KtlTestArguments;

namespace
{
    const boost::ut::suite<"KUri"> tests = []
    {
        using boost::ut::operator""_test;
        g_Allocator = &KtlSystem::GlobalNonPagedAllocator();
        // Preserve the console's positional URI inspector alongside bext-ut filters.
        if (KtlTestArguments.size() == 2)
        {
            std::string_view argument(KtlTestArguments[1]);
            if (!argument.starts_with('-') && !argument.starts_with("KUri/") && !argument.contains('*'))
            {
                auto text = Utf8To16(argument);
                KDynUri uri(*g_Allocator);
                uri.Set(KStringView(text.c_str()));
                DumpUri(uri);
                return;
            }
        }

        "KUri/WildcardTests"_test = [] { expect(ktl::status::succeeded(WildcardTests())); };
        "KUri/SuffixTests"_test = [] { expect(ktl::status::succeeded(SuffixTests())); };
        "KUri/KDomPathTests"_test = [] { expect(ktl::status::succeeded(KDomPathTests())); };
        "KUri/ComposeTests"_test = [] { expect(ktl::status::succeeded(ComposeTests())); };
        "KUri/PrefixTests"_test = [] { expect(ktl::status::succeeded(PrefixTests())); };
        "KUri/GetRelativeUri"_test = [] { expect(ktl::status::succeeded(GetRelativeUri())); };
        "KUri/ValidationSuite"_test = [] { expect(ktl::status::succeeded(ValidationSuite())); };
        "KUri/BasicKUriViewTest"_test = [] { expect(ktl::status::succeeded(BasicKUriViewTest())); };
        "KUri/BasicKUriViewTest_Const"_test = [] { expect(ktl::status::succeeded(BasicKUriViewTest_Const())); };
        "KUri/ComparisonOperatorTests"_test = [] { ComparisonOperatorTests(); };
        "KUri/KUriViewTest2"_test = [] { expect(ktl::status::succeeded(KUriViewTest2())); };
        "KUri/KDynUriViewTest"_test = [] { expect(ktl::status::succeeded(KDynUriViewTest())); };
        "KUri/KUriTest"_test = [] { expect(ktl::status::succeeded(KUriTest())); };
    };
}
