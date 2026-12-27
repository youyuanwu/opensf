// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringLiteral.h"

import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace std;

Common::StringLiteral const TraceType("StringUtilityTests");
namespace StringUtilityTests
{


static void TrimExtraCharacters()
{
    wstring trimmedString1 = StringUtility::LimitNumberOfCharacters(wstring(L"2+3-4+5-6+7"), L'+', 2);
    expect(trimmedString1 == wstring(L"2+3-4+5-6")) << fatal;

    wstring trimmedString2 = StringUtility::LimitNumberOfCharacters(wstring(L"aabb"), L'b', 0);
    expect(trimmedString2 == wstring(L"aa")) << fatal;

    wstring trimmedString3 = StringUtility::LimitNumberOfCharacters(wstring(L"babb"), L'b', 0);
    expect(trimmedString3 == wstring(L"")) << fatal;

    wstring trimmedString4 = StringUtility::LimitNumberOfCharacters(wstring(L"bacb"), L'c', 1);
    expect(trimmedString4 == wstring(L"bacb")) << fatal;
}

static void RemoveDotAndGetDouble()
{
    wstring trimmedString1 = StringUtility::LimitNumberOfCharacters(wstring(L"17.03.1-ee-3"), L'.', 1);
    double trimmedDouble1 = 0.0;
    expect(trimmedString1 == wstring(L"17.03")) << fatal;
    expect(StringUtility::TryFromWString<double>(trimmedString1, trimmedDouble1)) << fatal;
    expect(trimmedDouble1 == 17.03) << fatal;

    wstring trimmedString2 = StringUtility::LimitNumberOfCharacters(wstring(L"17.06.2-ce-4"), L'.', 1);
    double trimmedDouble2 = 0.0;
    expect(trimmedString2 == wstring(L"17.06")) << fatal;
    expect(StringUtility::TryFromWString<double>(trimmedString2, trimmedDouble2)) << fatal;
    expect(trimmedDouble2 == 17.06) << fatal;
}

static void SmokeAreEqualCaseInsensitive()
{
    expect(StringUtility::AreEqualCaseInsensitive(L"Test UPPER/lower", L"TEST upper/LOWER")) << fatal;
    expect(!(StringUtility::AreEqualCaseInsensitive(L"aaa", L" Aaa"))) << fatal;
    expect(!(StringUtility::AreEqualCaseInsensitive(L"aaa", L"aAb"))) << fatal;
}

static void SmokeAreEqualPrefixPartCaseInsensitive()
{
    expect(StringUtility::AreEqualPrefixPartCaseInsensitive(wstring(L"servicefabric:/test"), wstring(L"ServiceFabric:/test"), L':')) << fatal;
    expect(StringUtility::AreEqualPrefixPartCaseInsensitive(wstring(L"servicefabric:/test"), wstring(L"ServiceFabric:/test"), L':')) << fatal;
    expect(StringUtility::AreEqualPrefixPartCaseInsensitive(wstring(L"serviceFabric:/test"), wstring(L"ServiceFabric:/test"), L':')) << fatal;
    expect(StringUtility::AreEqualPrefixPartCaseInsensitive(string("Random1_Run"), string("random1_Run"), '_')) << fatal;
    expect(StringUtility::AreEqualPrefixPartCaseInsensitive(string("Random1:Run"), string("random1:Run"), '_')) << fatal;
    expect(!(StringUtility::AreEqualPrefixPartCaseInsensitive(wstring(L"random1"), wstring(L"random2"), L','))) << fatal;
    expect(!(StringUtility::AreEqualPrefixPartCaseInsensitive(wstring(L"random1:x"), wstring(L"random1:y"), L':'))) << fatal;
    expect(!(StringUtility::AreEqualPrefixPartCaseInsensitive(string("random1:"), string("random1:y"), ':'))) << fatal;
    expect(!(StringUtility::AreEqualPrefixPartCaseInsensitive(string("random1:Run"), string("random1:run"), ':'))) << fatal;
    expect(!(StringUtility::AreEqualPrefixPartCaseInsensitive(string("Random1:Run"), string("random1:run"), ':'))) << fatal;
}

static void SmokeIsLessCaseInsensitive()
{
    expect(StringUtility::IsLessCaseInsensitive(L"zzza", L"zzzb")) << fatal;
    expect(!(StringUtility::IsLessCaseInsensitive(L"denial", L"deniAl"))) << fatal;
    expect(StringUtility::IsLessCaseInsensitive(L"mArket", L"mbA")) << fatal;
    expect(!(StringUtility::IsLessCaseInsensitive(L"cast", L"Bast"))) << fatal;
    expect(StringUtility::IsLessCaseInsensitive(L"b", L"C")) << fatal;
    expect(StringUtility::IsLessCaseInsensitive(L"alt", L"Blt")) << fatal;
}

static void SmokeContains1()
{
    string big = "Section one-two";
    expect(StringUtility::Contains(big, string("one"))) << fatal;
    expect(StringUtility::ContainsCaseInsensitive(big, string("OnE"))) << fatal;
    expect(!(StringUtility::Contains(big, string("OnE")))) << fatal;
}

static void SmokeContains2()
{
    wstring big = L"Section one-two";
    expect(StringUtility::Contains(big, wstring(L"one"))) << fatal;
    expect(StringUtility::ContainsCaseInsensitive(big, wstring(L"OnE"))) << fatal;
    expect(!(StringUtility::Contains(big, wstring(L"OnE")))) << fatal;
}

static void SmokeSplit1()
{
    wstring input = L" a,,  , string  with,    spaces and ,";
    vector<wstring> tokens;
    StringUtility::Split<wstring>(input, tokens, L" ");

    vector<wstring> vect;
    vect.push_back(L"a,,");
    vect.push_back(L",");
    vect.push_back(L"string");
    vect.push_back(L"with,");
    vect.push_back(L"spaces");
    vect.push_back(L"and");
    vect.push_back(L",");
            
    expect(tokens == vect) << fatal;
}

static void SmokeSplit2()
{
    wstring input = L" a,,  , string  with,    spaces and ,";
    vector<wstring> tokens;
    StringUtility::Split<wstring>(input, tokens, L",");
            
    vector<wstring> vect;
    vect.push_back(L" a");
    vect.push_back(L"  ");
    vect.push_back(L" string  with");
    vect.push_back(L"    spaces and ");
            
    expect(tokens == vect) << fatal;
}

static void SmokeSplit3()
{
    wstring input = L" a,,  , string  with,    spaces and ,";
    vector<wstring> tokens;
    StringUtility::Split<wstring>(input, tokens, L", ");

    vector<wstring> vect;
    vect.push_back(L"a");
    vect.push_back(L"string");
    vect.push_back(L"with");
    vect.push_back(L"spaces");
    vect.push_back(L"and");
            
    expect(tokens == vect) << fatal;
}

static void SmokeSplit4()
{
    wstring input = L" a string without any separators";
    vector<wstring> tokens;
    StringUtility::Split<wstring>(input, tokens, L";");
            
    vector<wstring> vect;
    vect.push_back(L" a string without any separators");
            
    expect(tokens == vect) << fatal;
}

static void SmokeSplit5()
{
    wstring input = L" a string without any separators";
    wstring token1;
    wstring token2;
    StringUtility::SplitOnce<wstring,wchar_t>(input, token1, token2, L';');
            
    expect(token1 == input) << fatal;
    expect(token2 == L"") << fatal;
}


static void SmokeSplit6()
{
    wstring input = L" a string without any separators";
    wstring token1;
    wstring token2;
    StringUtility::SplitOnce<wstring,wchar_t>(input, token1, token2, L':');
            
    expect(token1 == input) << fatal;
    expect(token2 == L"") << fatal;
}

static void SmokeSplit7()
{
    wstring input = L"HeaderName: HeaderValue";
    wstring token1;
    wstring token2;
    StringUtility::SplitOnce<wstring,wchar_t>(input, token1, token2, L':');
            
    expect(token1 == L"HeaderName") << fatal;
    expect(token2 == L" HeaderValue") << fatal;
}


static void SmokeSplit8()
{
    wstring input = L"SOAPAction: \"http://tempuri.org/samples\"";
    wstring token1;
    wstring token2;
    StringUtility::SplitOnce<wstring,wchar_t>(input, token1, token2, L':');
            
    expect(token1 == L"SOAPAction") << fatal;
    expect(token2 == L" \"http://tempuri.org/samples\"") << fatal;
}
        
static void SmokeTrimWhitespace1()
{
    wstring input = L"  \t      \ttest   whitespace     removal    \r\n";
    wstring output = L"test   whitespace     removal";
    StringUtility::TrimWhitespaces(input);
    expect(input == output) << fatal;
}

static void SmokeTrimWhitespace2()
{
    wstring input = L"  \t  \n   Just at the beginning";
    wstring output = L"Just at the beginning";
    StringUtility::TrimWhitespaces(input);
    expect(input == output) << fatal;
}

static void SmokeTrimSpace1()
{
    wstring input = L"        ";
    wstring output = L"";
    StringUtility::TrimSpaces(input);
    expect(input == output) << fatal;
}

static void SmokeTrimSpace2()
{
    wstring input = L"Just at the end        ";
    wstring output = L"Just at the end";
    StringUtility::TrimSpaces(input);
    expect(input == output) << fatal;
}

static void SmokeToUpper1()
{
    wstring input = L"This is a string like ANY other.";
    wstring output = L"THIS IS A STRING LIKE ANY OTHER.";
    StringUtility::ToUpper(input);
    expect(input == output) << fatal;
}

static void SmokeToUpper2()
{
    string input = "This is a string like ANY other.";
    string output = "THIS IS A STRING LIKE ANY OTHER.";
    StringUtility::ToUpper(input);
    expect(input == output) << fatal;
}

static void SmokeToLower1()
{
    wstring input = L"This is ANOTHER string like ANY other.";
    wstring output = L"this is another string like any other.";
    StringUtility::ToLower(input);
    expect(input == output) << fatal;
}

static void SmokeToLower2()
{
    string input = "This is ANOTHER string like ANY other.";
    string output = "this is another string like any other.";
    StringUtility::ToLower(input);
    expect(input == output) << fatal;
}

static void StartsWithEndsWith()
{
    string s1 = "test";
    expect(StringUtility::StartsWith(s1, string("t"))) << fatal;
    expect(StringUtility::StartsWith(s1, string("test"))) << fatal;
    expect(!StringUtility::StartsWith(s1, string("test1"))) << fatal;

    wstring const text(L"a\0bc", 4);
    expect(StringUtility::StartsWith(text, WStringLiteral(L"a\0b"))) << fatal;
    expect(!StringUtility::StartsWith(text, WStringLiteral(L"a\0x"))) << fatal;
    expect(StringUtility::EndsWith(text, wstring(L"\0bc", 3))) << fatal;

    expect(StringUtility::EndsWithCaseInsensitive(s1, string("T"))) << fatal;
    expect(StringUtility::EndsWithCaseInsensitive(s1, string("Test"))) << fatal;
    expect(!StringUtility::EndsWithCaseInsensitive(s1, string("*Test"))) << fatal;
}

static void UtfConversion()
{
    const wstring utf16Input = L"this is a test string";
    string utf8Output;
    StringUtility::Utf16ToUtf8(utf16Input, utf8Output);
    Trace.WriteInfo(TraceType, "utf8Output = {0}", utf8Output); 

    const string utf8OutputExpected = "this is a test string";
    expect(utf8Output == utf8OutputExpected) << fatal;

    wstring utf16Output;
    StringUtility::Utf8ToUtf16(utf8Output, utf16Output);
    Trace.WriteInfo(TraceType, "utf16Output =  {0}", utf16Output); 
    expect(utf16Output == utf16Input) << fatal;
}

static void Utf16StringGrowth()
{
    wstring text = L"SF: ";
    text.append(L"\U0001F30D service fabric");
    auto utf8 = StringUtility::Utf16ToUtf8(text);
    expect(utf8 == "SF: \xF0\x9F\x8C\x8D service fabric") << fatal;
    expect(StringUtility::Utf8ToUtf16(utf8) == text) << fatal;
}

static void Utf8ToUtf16ReusesOutputAcrossAsciiAndUnicode()
{
    wstring output = L"previous contents";
    StringUtility::Utf8ToUtf16(string("A\0\x7f", 3), output);
    expect(output == wstring(L"A\0\x7f", 3)) << fatal;

    StringUtility::Utf8ToUtf16("node=\xc2\x80\xf0\x9f\x8c\x8d", output);
    expect(output == L"node=\x80\U0001F30D") << fatal;

    StringUtility::Utf8ToUtf16("", output);
    expect(output.empty()) << fatal;
}

static void CompareDigitsAsNumbers()
{
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)0, (const wchar_t*)L"ac") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)0, (const wchar_t*)0) == 0) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"a", (const wchar_t*)0) == 1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab", (const wchar_t*)L"ac") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab", (const wchar_t*)L"a") == 1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers(L"1", L"2") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"0001", (const wchar_t*)L"2") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"10", (const wchar_t*)L"2") == 1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"10", (const wchar_t*)L"0002") == 1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab1", (const wchar_t*)L"ab2") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab0001", (const wchar_t*)L"ab2") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab10", (const wchar_t*)L"ab2") == 1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab0a", (const wchar_t*)L"ab0a") == 0) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab000a", (const wchar_t*)L"ab0a") == 0) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab2a", (const wchar_t*)L"ab11a") == -1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab222a", (const wchar_t*)L"ab222c") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab000222a", (const wchar_t*)L"ab222c") == -1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab000222a000", (const wchar_t*)L"ab222a00") == 0) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"ab000222a10", (const wchar_t*)L"ab222a002") == 1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"2", (const wchar_t*)L"10") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"10", (const wchar_t*)L"2") == 1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"UD2", (const wchar_t*)L"UD10") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"UD10", (const wchar_t*)L"UD2") == 1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"fabric:/UD/2", (const wchar_t*)L"fabric:/UD/10") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"fabric:/UD/10", (const wchar_t*)L"fabric:/UD/2") == 1) << fatal;

    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"fabric:/UD/UD2", (const wchar_t*)L"fabric:/UD/UD10") == -1) << fatal;
    expect(StringUtility::CompareDigitsAsNumbers((const wchar_t*)L"fabric:/UD/UD10", (const wchar_t*)L"fabric:/UD/UD2") == 1) << fatal;
}

static const boost::ut::suite<"StringUtilityTests"> tests = []
{
    using boost::ut::operator""_test;
    "StringUtilityTests/TrimExtraCharacters"_test = TrimExtraCharacters;
    "StringUtilityTests/RemoveDotAndGetDouble"_test = RemoveDotAndGetDouble;
    "StringUtilityTests/SmokeAreEqualCaseInsensitive"_test = SmokeAreEqualCaseInsensitive;
    "StringUtilityTests/SmokeAreEqualPrefixPartCaseInsensitive"_test = SmokeAreEqualPrefixPartCaseInsensitive;
    "StringUtilityTests/SmokeIsLessCaseInsensitive"_test = SmokeIsLessCaseInsensitive;
    "StringUtilityTests/SmokeContains1"_test = SmokeContains1;
    "StringUtilityTests/SmokeContains2"_test = SmokeContains2;
    "StringUtilityTests/SmokeSplit1"_test = SmokeSplit1;
    "StringUtilityTests/SmokeSplit2"_test = SmokeSplit2;
    "StringUtilityTests/SmokeSplit3"_test = SmokeSplit3;
    "StringUtilityTests/SmokeSplit4"_test = SmokeSplit4;
    "StringUtilityTests/SmokeSplit5"_test = SmokeSplit5;
    "StringUtilityTests/SmokeSplit6"_test = SmokeSplit6;
    "StringUtilityTests/SmokeSplit7"_test = SmokeSplit7;
    "StringUtilityTests/SmokeSplit8"_test = SmokeSplit8;
    "StringUtilityTests/SmokeTrimWhitespace1"_test = SmokeTrimWhitespace1;
    "StringUtilityTests/SmokeTrimWhitespace2"_test = SmokeTrimWhitespace2;
    "StringUtilityTests/SmokeTrimSpace1"_test = SmokeTrimSpace1;
    "StringUtilityTests/SmokeTrimSpace2"_test = SmokeTrimSpace2;
    "StringUtilityTests/SmokeToUpper1"_test = SmokeToUpper1;
    "StringUtilityTests/SmokeToUpper2"_test = SmokeToUpper2;
    "StringUtilityTests/SmokeToLower1"_test = SmokeToLower1;
    "StringUtilityTests/SmokeToLower2"_test = SmokeToLower2;
    "StringUtilityTests/StartsWithEndsWith"_test = StartsWithEndsWith;
    "StringUtilityTests/UtfConversion"_test = UtfConversion;
    "StringUtilityTests/Utf16StringGrowth"_test = Utf16StringGrowth;
    "StringUtilityTests/Utf8ToUtf16ReusesOutputAcrossAsciiAndUnicode"_test = Utf8ToUtf16ReusesOutputAcrossAsciiAndUnicode;
    "StringUtilityTests/CompareDigitsAsNumbers"_test = CompareDigitsAsNumbers;
};
}
