// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/NamingUri.h"
#include <stddef.h>
#include <windows.h>
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/File.h"
#include "Common/IntegerTypes.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"
#include <cstdlib>

import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    using namespace std;

    StringLiteral const TestSource("NamingUriTest");

    class NamingUriTest
    {
    protected:
        void UriTestHelper(wstring const & filename, bool expectedSuccess);
        static void CheckIsNotValidNamingUri(wstring const & path);
        static void EscapeUnescapeTest(wstring const &originalUri);
    };

    namespace NamingUriTestSuite
    {
    struct Cases : NamingUriTest
    {
        void NamingUriCreation();
        void NamingUriToString();
        void NamingUriParse();
        void IsNamingUri();
        void RootName();
        void ParentName();
        void IsPrefixOf();
        void InvalidCharacterTest();
        void UnsupportedUriTest();
        void SupportedUriTest();
        void EscapeTest();
        void UrlEscapeTest();
        void NamingUriCannonicalizationTest();
        void NamingUriTryCombine();
    };

    void Cases::NamingUriCreation()
    {
        NamingUri name1(L"Iris/Hydra");
        NamingUri name2(L"Iris/Awakening");
        NamingUri name3(L"Lunatica/New_Shores");
        NamingUri name4(L"Lunatica");

        expect(name1.Authority == name2.Authority) << fatal;
        expect(name3.Authority == name4.Authority) << fatal;
        expect(!(name1 == name3)) << fatal;
        expect(!(name1 == name2)) << fatal;
        NamingUri nameCopy = name1;
        expect(nameCopy == name1) << fatal;
    }

    void Cases::NamingUriToString()
    {
        NamingUri name1(L"Nightwish/Oceanborn");
        NamingUri name2(NamingUri::RootAuthority);
        NamingUri name3(L"Nightwish");
        std::wstring text1(L"fabric:/Nightwish/Oceanborn");
        std::wstring text2(L"fabric:");
        std::wstring text3(L"fabric:/Nightwish");
        expect(name1.ToString() == text1) << fatal;
        expect(name2.ToString() == text2) << fatal;
        expect(name3.ToString() == text3) << fatal;
        expect(!(name1.ToString() == text2)) << fatal;
        expect(!(name1.ToString() == text3)) << fatal;
        expect(!(name2.ToString() == text3)) << fatal;

        NamingUri ts;
        expect(ts.TryParse(L"fabric:/alexisonfire", ts)) << fatal;
        expect(L"fabric:/alexisonfire" == ts.ToString()) << fatal;
    }

    void Cases::NamingUriParse()
    {
        std::wstring text1(L"fabric:/apocalyptica/Reflections");
        std::wstring text2(L"fabric:/apocalyptica");
        std::wstring text3(L"fabric:");
        std::wstring text4(L"http://msdn.microsoft.com");
        std::wstring text5(L"fabric:/apocalyptica/Reflections/");
        std::wstring text6(L"fabric://authority");
        std::wstring text1p(L"fabric:/apocalyptica/Reflections");
        std::wstring text2p(L"fabric:/apocalyptica");
        std::wstring text3p(L"fabric:");

        NamingUri temp(NamingUri::RootAuthority);

        expect(NamingUri::TryParse(text1, temp)) << fatal;
        expect(temp.ToString() == text1p) << fatal;
        expect(NamingUri::TryParse(text2, temp)) << fatal;
        expect(temp.ToString() == text2p) << fatal;
        expect(NamingUri::TryParse(text3, temp)) << fatal;
        expect(temp.ToString() == text3p) << fatal;

        temp = NamingUri(NamingUri::RootAuthority);
        expect(temp.ToString() == L"fabric:") << fatal;

        expect(!(NamingUri::TryParse(text4, temp))) << fatal;
        expect(temp.ToString() == L"fabric:") << fatal;
        expect(!(NamingUri::TryParse(text5, temp))) << fatal;
        expect(temp.ToString() == L"fabric:") << fatal;
        expect(!(NamingUri::TryParse(text6, temp))) << fatal;
        expect(temp.ToString() == L"fabric:") << fatal;
    }

    void Cases::IsNamingUri()
    {
        expect(NamingUri::IsNamingUri(NamingUri())) << fatal;
        expect(NamingUri::IsNamingUri(Uri(L"fabric", L"", L"a"))) << fatal;
        expect(NamingUri::IsNamingUri(Uri(L"fabric", L"", L"a/b"))) << fatal;
        expect(NamingUri::IsNamingUri(Uri(L"fabric", L"", L"a/b#c"))) << fatal;
        expect(NamingUri::IsNamingUri(Uri(L"fabric", L"", L"a/b{c}"))) << fatal;
        expect(!(NamingUri::IsNamingUri(Uri(L"fabric", L"x", L"a")))) << fatal;
        expect(!(NamingUri::IsNamingUri(Uri(L"ns", L"x", L"a")))) << fatal;
    }

    void Cases::RootName()
    {
        NamingUri one(L"one");
        NamingUri two(L"one/two");
        NamingUri three(L"one/three");
        NamingUri four(L"four");
        NamingUri five(L"four/five");

        expect(one.GetAuthorityName() == two.GetAuthorityName()) << fatal;
        expect(one.GetAuthorityName() == three.GetAuthorityName()) << fatal;
        expect(!(one.GetAuthorityName() == four.GetAuthorityName())) << fatal;
        expect(!(one.GetAuthorityName() == five.GetAuthorityName())) << fatal;

        expect(!(five.GetAuthorityName() == two.GetAuthorityName())) << fatal;
        expect(!(five.GetAuthorityName() == three.GetAuthorityName())) << fatal;
        expect(five.GetAuthorityName() == four.GetAuthorityName()) << fatal;
        expect(five.GetAuthorityName() == five.GetAuthorityName()) << fatal;
    }

    void Cases::ParentName()
    {
        NamingUri one(L"Nickelback");
        NamingUri oneA(L"Nickelback/a");
        NamingUri oneB(L"Nickelback/a/b");
        NamingUri oneC(L"Nickelback/a/b/c");

        expect(oneC.GetParentName() == oneB) << fatal;
        expect(oneB.GetParentName() == oneA) << fatal;
        expect(oneA.GetParentName() == one) << fatal;
        expect(one.GetParentName() == NamingUri::RootNamingUri) << fatal;
    }

    void Cases::IsPrefixOf()
    {
        NamingUri empty;
        NamingUri a;
        NamingUri aB;
        NamingUri ab;
        NamingUri ab_c;
        NamingUri ab_cD;
        NamingUri ab_cd;
        NamingUri ab_cd_e;
        NamingUri ab_cd_eF;
        NamingUri ab_cd_ef;
        NamingUri ab_cd_ef_0;
        NamingUri ab_cd_ef_01;

        expect(NamingUri::TryParse(L"fabric:", empty)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/a", a)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/aB", aB)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab", ab)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/c", ab_c)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/cD", ab_cD)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/cd", ab_cd)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/cd/e", ab_cd_e)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/cd/eF", ab_cd_eF)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/cd/ef", ab_cd_ef)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/cd/ef#0", ab_cd_ef_0)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/ab/cd/ef#01", ab_cd_ef_01)) << fatal;

        // Authority
        expect(!(a.IsPrefixOf(a))) << fatal;
        expect(!(a.IsPrefixOf(aB))) << fatal;
        expect(!(a.IsPrefixOf(ab))) << fatal;
        expect(!(a.IsPrefixOf(ab_c))) << fatal;
        expect(!(a.IsPrefixOf(ab_cd_e))) << fatal;
        expect(!(a.IsPrefixOf(ab_cd_ef_0))) << fatal;

        expect(!(aB.IsPrefixOf(a))) << fatal;
        expect(!(aB.IsPrefixOf(aB))) << fatal;
        expect(!(aB.IsPrefixOf(ab))) << fatal;
        expect(!(aB.IsPrefixOf(ab_c))) << fatal; // case-sensitive authority
        expect(!(aB.IsPrefixOf(ab_cD))) << fatal; // case-sensitive authority
        expect(!(aB.IsPrefixOf(ab_cd_e))) << fatal; // case-sensitive authority
        expect(!(aB.IsPrefixOf(ab_cd_eF))) << fatal; // case-sensitive authority
        expect(!(aB.IsPrefixOf(ab_cd_ef_0))) << fatal; // case-sensitive authority

        expect(ab.IsPrefixOf(ab_c)) << fatal;
        expect(ab.IsPrefixOf(ab_cD)) << fatal;
        expect(ab.IsPrefixOf(ab_cd_e)) << fatal;
        expect(ab.IsPrefixOf(ab_cd_eF)) << fatal;
        expect(ab.IsPrefixOf(ab_cd_ef_0)) << fatal;

        // One segment
        expect(!(ab_c.IsPrefixOf(ab))) << fatal;
        expect(!(ab_c.IsPrefixOf(ab_c))) << fatal;
        expect(!(ab_c.IsPrefixOf(ab_cD))) << fatal;
        expect(!(ab_c.IsPrefixOf(ab_cd_e))) << fatal;
        expect(!(ab_c.IsPrefixOf(ab_cd_eF))) << fatal;
        expect(!(ab_c.IsPrefixOf(ab_cd_ef_0))) << fatal;

        expect(!(ab_cD.IsPrefixOf(ab))) << fatal;
        expect(!(ab_cD.IsPrefixOf(ab_c))) << fatal;
        expect(!(ab_cD.IsPrefixOf(ab_cD))) << fatal;
        expect(!(ab_cD.IsPrefixOf(ab_cd_e))) << fatal;
        expect(!(ab_cD.IsPrefixOf(ab_cd_eF))) << fatal;
        expect(!(ab_cD.IsPrefixOf(ab_cd_ef_0))) << fatal;

        expect(ab_cd.IsPrefixOf(ab_cd_e)) << fatal;
        expect(ab_cd.IsPrefixOf(ab_cd_eF)) << fatal;
        expect(ab_cd.IsPrefixOf(ab_cd_ef_0)) << fatal;

        // Two segments
        expect(!(ab_cd_e.IsPrefixOf(ab_cd))) << fatal;
        expect(!(ab_cd_e.IsPrefixOf(ab_cd_e))) << fatal;
        expect(!(ab_cd_e.IsPrefixOf(ab_cd_eF))) << fatal;
        expect(!(ab_cd_e.IsPrefixOf(ab_cd_ef_0))) << fatal;

        expect(!(ab_cd_eF.IsPrefixOf(ab_cd))) << fatal;
        expect(!(ab_cd_eF.IsPrefixOf(ab_cd_e))) << fatal;
        expect(!(ab_cd_eF.IsPrefixOf(ab_cd_eF))) << fatal;
        expect(!(ab_cd_eF.IsPrefixOf(ab_cd_ef_0))) << fatal;

        expect(ab_cd_ef.IsPrefixOf(ab_cd_ef_0)) << fatal;

        // Fragment
        expect(!(ab_cd_ef_0.IsPrefixOf(ab_cd_ef))) << fatal;
        expect(!(ab_cd_ef_0.IsPrefixOf(ab_cd_ef_0))) << fatal;
        expect(!(ab_cd_ef_0.IsPrefixOf(ab_cd_ef_01))) << fatal;
    }

    void Cases::InvalidCharacterTest()
    {
        NamingUri uri;
        expect(!(NamingUri::TryParse(L"fabric:/Ara\bKus", uri))) << fatal;
        expect(NamingUri::TryParse(L"fabric:/SunnO)))", uri)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan", uri)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan", uri)) << fatal;
        expect(L"fabric:/The_Dillinger_Escape_Plan" == uri.ToString()) << fatal; // case-sensitive authority
        expect(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/Calculating_Infinity", uri)) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/Calculating_Infinity/", uri))) << fatal;
        expect(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/Calculating_Infinity/*#..", uri)) << fatal;
        expect(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/Calculating_Infinity/Jim_Fear", uri)) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/Calculating_Infinity/Jim_Fear/", uri))) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/", uri))) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan//Miss_Machine", uri))) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan///Miss_Machine", uri))) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/Miss_Machine//Unretrofied", uri))) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:/The_Dillinger_Escape_Plan/Miss_Machine/Unretrofied//", uri))) << fatal;
        // Cannot have subnames at the root authority
        expect(!(NamingUri::TryParse(L"fabric:///The_Dillinger_Escape_Plan", uri))) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:///The_Dillinger_Escape_Plan/Ire_Works", uri))) << fatal;
        expect(!(NamingUri::TryParse(L"fabric:////The_Dillinger_Escape_Plan", uri))) << fatal;

        for (auto it = NamingUri::ReservedTokenDelimiters->begin(); it != NamingUri::ReservedTokenDelimiters->end(); ++it)
        {
            CheckIsNotValidNamingUri(wformatString("a{0}", *it));
            CheckIsNotValidNamingUri(wformatString("a/b{0}c", *it));
        }
    }

    void Cases::UnsupportedUriTest()
    {
        Trace.WriteInfo(TestSource, "UnsupportedUriTest");

        UriTestHelper(L"UnsupportedUris.txt", false);
    }

    void Cases::SupportedUriTest()
    {
        Trace.WriteInfo(TestSource, "SupportedUriTest");

        UriTestHelper(L"SupportedUris.txt", true);
    }

    void Cases::EscapeTest()
    {
        wstring input;
        wstring result1;
        wstring result2;

        input = L"host`~!@$^&*()-_=+[{]}\\|;:'\",<.> /path`~!@$^&*()-_=+[{]}\\|;:'\",<.> ";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"host%60~!@$%5E%26*()-_=+%5B%7B%5D%7D%5C%7C;:'%22,%3C.%3E%20/path%60~!@$%5E%26*()-_=+%5B%7B%5D%7D%5C%7C;:'%22,%3C.%3E%20") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"host space/path space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"host%20space/path%20space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"host space/path space?query space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"host%20space/path%20space?query space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"host space/path space#fragment space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"host%20space/path%20space#fragment space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"host space/path space?query space#fragment space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"host%20space/path%20space?query space#fragment space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http:/host space/path space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http:/host%20space/path%20space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host space/path space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host space/path%20space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http:///host space/path space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http:///host%20space/path%20space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host/{path}";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host/%7Bpath%7D") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host/123&456";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host/123%26456") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host/[12.3,45.6]";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host/%5B12.3,45.6%5D") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host/123 456";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host/123%20456") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host space/path1 space/path2 space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host space/path1%20space/path2%20space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host space/path1 space/path2 space?query space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host space/path1%20space/path2%20space?query space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host space/path1 space/path2 space#segment space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host space/path1%20space/path2%20space#segment space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host space/path1 space/path2 space?query space#segment space";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host space/path1%20space/path2%20space?query space#segment space") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;

        input = L"http://host@[]/path1@[]/path2@[]?query@[]#segment@[]";
        NamingUri::EscapeString(input, result1);
        expect(result1 == L"http://host@[]/path1@%5B%5D/path2@%5B%5D?query@[]#segment@[]") << fatal;
        NamingUri::UnescapeString(result1, result2);
        expect(result2 == input) << fatal;
    }

    void Cases::UrlEscapeTest()
    {
        wstring input;
        wstring expectedEncoded;
        wstring encodingResult;
        wstring decodingResult;

        input = L"$---+---,---:---;---=---@";
        expectedEncoded = L"%24---%2B---%2C---%3A---%3B---%3D---%40";
        NamingUri::UrlEscapeString(input, encodingResult);
        expect(encodingResult == expectedEncoded) << fatal;
        NamingUri::UnescapeString(expectedEncoded, decodingResult);
        expect(decodingResult == input) << fatal;

        input = L"&---/---\\---?---#---<--->---[---]---{---}---|---^";
        expectedEncoded = L"%26---%2F---%5C---%3F---%23---%3C---%3E---%5B---%5D---%7B---%7D---%7C---%5E";
        NamingUri::UrlEscapeString(input, encodingResult);
        expect(encodingResult == expectedEncoded) << fatal;
        NamingUri::UnescapeString(expectedEncoded, decodingResult);
        expect(decodingResult == input) << fatal;

        input = L"None-of-this-should-be-encoded";
        expectedEncoded = L"None-of-this-should-be-encoded";
        NamingUri::UrlEscapeString(input, encodingResult);
        expect(encodingResult == expectedEncoded) << fatal;
        NamingUri::UnescapeString(expectedEncoded, decodingResult);
        expect(decodingResult == input) << fatal;

        input = L"$";
        expectedEncoded = L"%24";
        NamingUri::UrlEscapeString(input, encodingResult);
        expect(encodingResult == expectedEncoded) << fatal;
        NamingUri::UnescapeString(expectedEncoded, decodingResult);
        expect(decodingResult == input) << fatal;

        // Do a check to make sure that the EscapeString method on which UrlEscapeString is based is actually called
        input = L" ";
        expectedEncoded = L"%20";
        NamingUri::UrlEscapeString(input, encodingResult);
        expect(encodingResult == expectedEncoded) << fatal;
        NamingUri::UnescapeString(expectedEncoded, decodingResult);
        expect(decodingResult == input) << fatal;
    }

    void Cases::NamingUriCannonicalizationTest()
    {
        Trace.WriteInfo(TestSource, "NamingUriCannonicalizationTest");

        // These URI's must be escaped
// LINUXTODO
#if !defined(PLATFORM_UNIX)
        NamingUriTest::EscapeUnescapeTest(L"fabric:/اعددالكلماتعددالويبمثيلخدمة");
#endif
        NamingUriTest::EscapeUnescapeTest(L"fabric:/My app with space");
    }

    void Cases::NamingUriTryCombine()
    {
        Trace.WriteInfo(TestSource, "*** NamingUriTryCombine");

        NamingUri result;
        NamingUri prefix(L"a");

        expect(prefix.TryCombine(L"", result)) << fatal;
        expect(result == NamingUri(L"a")) << fatal;

        expect(result.TryCombine(L"b", result)) << fatal;
        expect(result == NamingUri(L"a/b")) << fatal;

        expect(result.TryCombine(L"", result)) << fatal;
        expect(result == NamingUri(L"a/b")) << fatal;

        expect(result.TryCombine(L"c", result)) << fatal;
        expect(result == NamingUri(L"a/b/c")) << fatal;

        expect(!(result.TryCombine(L"/", result))) << fatal;
    }

    static const boost::ut::suite<"NamingUriTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "NamingUriTestSuite/NamingUriCreation"_test = [] { Cases().NamingUriCreation(); };
        "NamingUriTestSuite/NamingUriToString"_test = [] { Cases().NamingUriToString(); };
        "NamingUriTestSuite/NamingUriParse"_test = [] { Cases().NamingUriParse(); };
        "NamingUriTestSuite/IsNamingUri"_test = [] { Cases().IsNamingUri(); };
        "NamingUriTestSuite/RootName"_test = [] { Cases().RootName(); };
        "NamingUriTestSuite/ParentName"_test = [] { Cases().ParentName(); };
        "NamingUriTestSuite/IsPrefixOf"_test = [] { Cases().IsPrefixOf(); };
        "NamingUriTestSuite/InvalidCharacterTest"_test = [] { Cases().InvalidCharacterTest(); };
        "NamingUriTestSuite/UnsupportedUriTest"_test = [] { Cases().UnsupportedUriTest(); };
        "NamingUriTestSuite/SupportedUriTest"_test = [] { Cases().SupportedUriTest(); };
        "NamingUriTestSuite/EscapeTest"_test = [] { Cases().EscapeTest(); };
        "NamingUriTestSuite/UrlEscapeTest"_test = [] { Cases().UrlEscapeTest(); };
        "NamingUriTestSuite/NamingUriCannonicalizationTest"_test = [] { Cases().NamingUriCannonicalizationTest(); };
        "NamingUriTestSuite/NamingUriTryCombine"_test = [] { Cases().NamingUriTryCombine(); };
    };
    }

    void NamingUriTest::UriTestHelper(wstring const & filename, bool expectedSuccess)
    {
        wstring srcDirectory = Directory::GetCurrentDirectory();
	    wstring bins;
        if (Environment::GetEnvironmentVariableW(L"_NTTREE", bins, Common::NOTHROW()))
        {
            srcDirectory = Path::Combine(bins, L"FabricUnitTests");
        }
	    // RunCITs will end up setting current directory to FabricUnitTests\log
	    else if (StringUtility::EndsWith<wstring>(srcDirectory, L"log"))
        {
            srcDirectory = Path::Combine(srcDirectory, L"..\\");
        }

        File file;
        auto error = file.TryOpen(Path::Combine(srcDirectory, filename));
        expect(error.IsSuccess()) << fatal;

        auto fileSize = file.size();

        vector<char> buffer(static_cast<size_t>(fileSize));

        DWORD bytesRead;

        error = file.TryRead2(reinterpret_cast<void*>(buffer.data()), static_cast<int>(fileSize), bytesRead);

        expect(error.IsSuccess()) << fatal;
        expect(static_cast<int64>(bytesRead) == fileSize) << fatal;

        error = file.Close2();

        expect(error.IsSuccess()) << fatal;

        vector<wchar_t> wbuffer(buffer.size());

        int written = MultiByteToWideChar(
          CP_UTF8,
          MB_ERR_INVALID_CHARS,
          buffer.data(),
          static_cast<int>(buffer.size()),
          wbuffer.data(),
          static_cast<int>(wbuffer.size()));

        expect(static_cast<size_t>(written) == buffer.size()) << fatal;

        wbuffer.push_back(0);
        vector<wstring> namesToParse;

        StringUtility::Split<wstring>(wstring(wbuffer.data()), namesToParse, L"\n\r");

        vector<wstring> failedNames;

        for (auto iter = namesToParse.begin(); iter != namesToParse.end(); ++iter)
        {
            wstring const & toParse = *iter;

            // skip comments
            if (StringUtility::StartsWith<wstring>(toParse, L"#"))
            {
                continue;
            }

            NamingUri parsedName;

            bool success = NamingUri::TryParse(toParse, parsedName);
            if (success == expectedSuccess)
            {
                Trace.WriteInfo(TestSource, "{0}", toParse);
            }
            else
            {
                Trace.WriteWarning(TestSource, "{0}", toParse);
                failedNames.push_back(toParse);
            }
        }

        Trace.WriteInfo(TestSource, "Failed names count = {0}", failedNames.size());

        expect(failedNames.empty()) << fatal;
    }

    void NamingUriTest::CheckIsNotValidNamingUri(wstring const & path)
    {
        Trace.WriteNoise(TestSource, "CheckIsNotValidNamingUri {0}", path);
        expect(!(NamingUri::IsNamingUri(Uri(L"fabric:", L"", path)))) << fatal;

        wstring name = wformatString("fabric:/{0}", path);
        Trace.WriteNoise(TestSource, "CheckIsNotValidNamingUri {0}", name);
        NamingUri uri;
        expect(!(NamingUri::TryParse(name, uri))) << fatal;
    }

    void NamingUriTest::EscapeUnescapeTest(wstring const &originalUri)
    {
        wstring escapedUri;

        Trace.WriteInfo(TestSource, "EscapeUnescapeTest for {0}", originalUri);

        auto errorCode = NamingUri::EscapeString(originalUri, escapedUri);
        expect(errorCode.IsSuccess()) << fatal;

        // URI must have been escaped, so confirm that it is not the same as the original uri.
        expect(!(StringUtility::AreEqualCaseInsensitive(originalUri, escapedUri))) << fatal;

        wstring unescapedUri;
        errorCode = NamingUri::UnescapeString(escapedUri, unescapedUri);
        expect(errorCode.IsSuccess()) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(originalUri, unescapedUri)) << fatal;
    }
}
