// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringUtility.h"
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Global.h"
#include "Common/ParameterValidator.h"
#include "Common/ThreadRandom.h"
#include "Common/StringLiteral.h"
#include "Common/TextWriter.h"
#include "Common/Throw.h"
#include "Common/VariableArgument.h"

import std;
import opensf.os.error;

namespace Common
{
    int StringUtility::CompareCaseInsensitive(wchar_t const * a, wchar_t const * b)
    {
#if defined(PLATFORM_UNIX)
        return wcscasecmp(a, b);
#else
        return _wcsicmp(a, b);
#endif
    }

    std::wstring StringUtility::FormatValue(VariableArgument const & item)
    {
        std::wstring result;
        StringWriter(result).Write(item);
        return result;
    }

    template <>
    bool StringUtility::TryFromWString<bool>(std::wstring const & string, /* [out] */ bool & parsed)
    {
        if (AreEqualCaseInsensitive(string, L"true"))
        {
            parsed = true;
            return true;
        }
        if (AreEqualCaseInsensitive(string, L"false"))
        {
            parsed = false;
            return true;
        }

        std::wstringstream inputStream(string);
        return TraceParseReturn(!(inputStream >> parsed).fail(), __FUNCTION__, string, "bool");
    }

    void StringUtility::ToUpper(std::string & str)
    {
        std::transform(str.begin(), str.end(), str.begin(), ToUpperChar);
    }

    void StringUtility::ToUpper(std::wstring & str)
    {
        std::transform(str.begin(), str.end(), str.begin(), ToUpperCharW);
    }

    void StringUtility::ToLower(std::string & str)
    {
        std::transform(str.begin(), str.end(), str.begin(), ToLowerChar);
    }

    void StringUtility::ToLower(std::wstring & str)
    {
        std::transform(str.begin(), str.end(), str.begin(), ToLowerCharW);
    }

    void StringUtility::TrimSpaces(std::wstring & str)
    {
        static const std::wstring space(L" ");
        Trim<std::wstring>(str, space);
    }

    void StringUtility::TrimSpaces(std::string & str)
    {
        static const std::string space(" ");
        Trim<std::string>(str, space);
    }

    void StringUtility::TrimWhitespaces(std::wstring & str)
    {
        static const std::wstring whitespaces(L" \t\r\n");
        Trim<std::wstring>(str, whitespaces);
    }

    void StringUtility::TrimWhitespaces(std::string & str)
    {
        static const std::string whitespaces(" \t\r\n");
        Trim<std::string>(str, whitespaces);
    }

    void StringUtility::GenerateRandomString(int length, std::wstring & randomString)
    {
        static constexpr wchar_t allowedChars[] =
            L"0123456789"
            L"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            L"abcdefghijklmnopqrstuvwxyz";

        constexpr std::size_t numberOfPossibilities = std::size(allowedChars) - 1;
        for (int i = 0; i < length; ++i)
        {
            randomString += allowedChars[ThreadRandom::Next(numberOfPossibilities)];
        }
    }

#ifdef PLATFORM_UNIX
    using Utf16Unit = char16_t;
#else
    using Utf16Unit = unsigned short;
#endif
    using Utf16Converter = std::wstring_convert<std::codecvt_utf8_utf16<Utf16Unit>, Utf16Unit>;

    void StringUtility::Utf16ToUtf8(std::wstring const & utf16String, std::string & utf8String)
    {
        Utf16Converter convertor;
        utf8String = convertor.to_bytes(reinterpret_cast<Utf16Unit const *>(utf16String.c_str()));
    }

    std::string StringUtility::Utf16ToUtf8(std::wstring const & utf16String)
    {
        std::string utf8String;
        Utf16ToUtf8(utf16String, utf8String);
        return utf8String;
    }

    void StringUtility::Utf8ToUtf16(std::string const & utf8String, std::wstring & utf16String)
    {
        if (std::all_of(utf8String.begin(), utf8String.end(), [](unsigned char c) { return c < 0x80; }))
        {
            utf16String.assign(utf8String.begin(), utf8String.end());
            return;
        }

        Utf16Converter convertor;
        utf16String.clear();
        for (auto const & ch : convertor.from_bytes(utf8String))
        {
            utf16String.push_back(ch);
        }
    }

    std::wstring StringUtility::Utf8ToUtf16(std::string const & utf8String)
    {
        std::wstring utf16String;
        Utf8ToUtf16(utf8String, utf16String);
        return utf16String;
    }

    void StringUtility::UnicodeToAnsi(std::wstring const &uniString, std::string &dst)
    {
#if defined(PLATFORM_UNIX)
        Utf16ToUtf8(uniString, dst);
#else
        wchar_t const *str = uniString.c_str();
        DWORD size = WideCharToMultiByte(CP_ACP, 0, str, -1, NULL, 0, NULL, NULL);
        system_error_if_not(size, opensf::os::last_error_code(), "Size of UnicodeToAnsi string would have been 0.");
        std::vector<char> buffer(size + 2, '\0');
        size = ::WideCharToMultiByte(CP_ACP, 0, str, -1, &buffer[0], size + 1, NULL, NULL);
        system_error_if_not(size, opensf::os::last_error_code(), "Size of UnicodeToAnsi string would have been 0.");
        dst = &buffer[0];
#endif
    }

    SfResult StringUtility::LpcwstrToWstring(wchar_t const * ptr, bool acceptNull, /* [in][out] */ std::wstring & output)
    {
        return LpcwstrToWstring2(ptr, acceptNull, output).ToHResult();
    }

    SfResult StringUtility::LpcwstrToWstring(wchar_t const * ptr, bool acceptNull, std::size_t minSize, std::size_t maxSize, /* [in][out] */ std::wstring & output)
    {
        return LpcwstrToWstring2(ptr, acceptNull, minSize, maxSize, output).ToHResult();
    }

    ErrorCode StringUtility::LpcwstrToWstring2(wchar_t const * ptr, bool acceptNull, /* [in][out] */ std::wstring & output)
    {
        std::size_t minSize = acceptNull ? 0 : ParameterValidator::MinStringSize;
        return StringUtility::LpcwstrToWstring2(ptr, acceptNull, minSize, ParameterValidator::MaxStringSize, output);
    }

    ErrorCode StringUtility::LpcwstrToWstring2(wchar_t const * ptr, bool acceptNull, std::size_t minSize, std::size_t maxSize, /* [in][out] */ std::wstring & output)
    {
        if (ptr == nullptr)
        {
            if (acceptNull)
            {
                output = L"";
                return ErrorCodeValue::Success;
            }
            else
            {
                return ErrorCodeValue::ArgumentNull;
            }
        }
        else
        {
            auto error = ParameterValidator::IsValid(ptr, minSize, maxSize);
            if (error.IsSuccess())
            {
                output = std::wstring(ptr);
            }

            return error;
        }
    }

    ErrorCode StringUtility::LpcwstrToTruncatedWstring(wchar_t const * ptr, bool acceptNull, std::size_t minSize, std::size_t maxSize, /* [in][out] */ std::wstring & output)
    {
        if (ptr == nullptr)
        {
            if (acceptNull)
            {
                output = L"";
                return ErrorCodeValue::Success;
            }
            else
            {
                return ErrorCodeValue::ArgumentNull;
            }
        }
        else
        {
            std::size_t length = 0;
            auto error = ParameterValidator::IsValidTruncated(ptr, minSize, length);
            if (!error.IsSuccess())
            {
                return error;
            }

            if (length <= maxSize)
            {
                output = std::wstring(ptr);
            }
            else
            {
                // Need to truncate the string as it's longer than allowed size.
                output = std::wstring(ptr, maxSize);
                ReplaceEndWithTruncateMarker(output);
            }

            return ErrorCode::Success();
        }
    }

    bool StringUtility::TruncateIfNeeded(/* [in] */ std::wstring & s, std::size_t maxSize)
    {
        if (s.size() <= maxSize)
        {
            return false;
        }

        s.resize(maxSize);
        ReplaceEndWithTruncateMarker(s);
        return true;
    }
    
    bool StringUtility::TruncateStartIfNeeded(/* [in] */ std::wstring & s, std::size_t maxSize)
    {
        if (s.size() <= maxSize)
        {
            return false;
        }

        s.erase(0, s.size() - maxSize);
        ReplaceStartWithTruncateMarker(s);
        return true;
    }

    std::wstring StringUtility::LimitNumberOfCharacters(/* [in] */ const std::wstring &s, wchar_t token, std::size_t maxSize)
    {
        std::size_t position = 0;
        std::size_t numberOfOccurences = 0;

        for (; position < s.size(); ++position)
        {
            if (s[position] == token)
            {
                ++numberOfOccurences;
                if (numberOfOccurences > maxSize)
                {
                    break;
                }
            }
        }

        return s.substr(0, position);
    }

    void StringUtility::ReplaceEndWithTruncateMarker(/* [in] */ std::wstring & s)
    {
        // Replace last characters with a marker so users know the string was truncated
        static std::wstring TruncateMarker(L" [Truncated]");

        std::size_t size = s.size();
        ASSERT_IF(size <= TruncateMarker.size(), "Can't replace last characters in string with truncated marker as maxSize is too small: {0}", size);
        std::size_t replaceStart = size - TruncateMarker.size();
        s.replace(replaceStart, TruncateMarker.size(), TruncateMarker);
        
#ifdef DBG
        ASSERT_IFNOT(s.size() == size, "ReplaceEndWithTruncateMarker: initial size should be same for truncated string {0}", s);
#endif
    }
    
    void StringUtility::ReplaceStartWithTruncateMarker(/* [in] */ std::wstring & s)
    {
        // Replace first characters with a marker so users know the string was truncated
        static std::wstring TruncateMarker(L" [Truncated]");

        std::size_t size = s.size();
        ASSERT_IF(size <= TruncateMarker.size(), "Can't replace first characters in string with truncated marker as maxSize is too small: {0}", size);
        s.replace(0, TruncateMarker.size(), TruncateMarker);

#ifdef DBG
        ASSERT_IFNOT(s.size() == size, "ReplaceStartWithTruncateMarker: initial size should be same for truncated string {0}", s);
#endif
    }

    SfResult StringUtility::LpcwstrToFilePath(wchar_t const * ptr, /* [out] */ std::wstring & path)
    {
        // Allow empty paths for current directory
        return StringUtility::LpcwstrToWstring2(ptr, true, 0, ParameterValidator::MaxFilePathSize, path).ToHResult();
    }

    SfResult StringUtility::FromLPCWSTRArray(std::uint32_t count, wchar_t const ** items, /* [out] */ std::vector<std::wstring> & output)
    {
        ASSERT_IF(((count > 0) && (items == NULL)), "The items must not be null.");

        std::vector<std::wstring> temp;
        for (std::uint32_t i = 0; i < count; ++i)
        {
            std::wstring result;
            auto error = StringUtility::LpcwstrToWstring2(items[i], true /*acceptNull*/, 0 /*minStringSize*/, ParameterValidator::MaxStringSize, result);
            if (!error.IsSuccess())
            {
                return error.ToHResult();
            }

            temp.push_back(std::move(result));
        }

        output.swap(temp);
        return ErrorCodeValue::Success;
    }

    bool StringUtility::AreStringCollectionsEqualCaseInsensitive(std::vector<std::wstring> const & v1, std::vector<std::wstring> const & v2)
    {
        if (v1.size() != v2.size())
        {
            return false;
        }

        for (std::size_t ix = 0; ix < v1.size(); ++ix)
        {
            if (!StringUtility::AreEqualCaseInsensitive(v1[ix], v2[ix]))
            {
                return false;
            }
        }

        return true;
    }

    std::size_t StringUtility::GetHash(std::wstring const & value)
    {
        // Code copied from <cxcache>Microsoft.WindowsAzure.EngSys.External.Windows.sdk.9.1.0\inc\crt\stl100\locale
        // This is to make hash computation same for both windows and linux
        unsigned int val = 0;
        for (int i = 0 ; i < value.size() - 1; ++i)
        {
           val = (val << 8 | val >> 24) + value[i];
        }

        return static_cast<std::size_t>((int)(val));
    }

    bool StringUtility::StartsWith(std::wstring const & bigStr, WStringLiteral const & smallStr)
    {
        return bigStr.starts_with(std::wstring_view(smallStr.begin(), smallStr.size()));
    }

    bool operator==(StringLiteral const & lhs, StringLiteral const & rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }

        return !memcmp(lhs.begin(), rhs.begin(), lhs.size());
    }

    bool operator!=(StringLiteral const & lhs, StringLiteral const & rhs)
    {
        return !(lhs == rhs);
    }

    bool operator==(StringLiteral const & lhs, std::string const & rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }

        return !memcmp(lhs.begin(), rhs.c_str(), lhs.size());
    }

    bool operator==(std::string const & lhs, StringLiteral const & rhs)
    {
        return (rhs == lhs);
    }

    bool operator!=(StringLiteral const & lhs, std::string const & rhs)
    {
        return !(lhs == rhs);
    }

    bool operator!=(std::string const & lhs, StringLiteral const & rhs)
    {
        return !(rhs == lhs);
    }

    bool operator==(WStringLiteral const & lhs, WStringLiteral const & rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }

        return !memcmp(lhs.begin(), rhs.begin(), lhs.size() << 1);
    }

    bool operator!=(WStringLiteral const & lhs, WStringLiteral const & rhs)
    {
        return !(lhs == rhs);
    }

    bool operator==(WStringLiteral const & lhs, std::wstring const & rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }

        return !memcmp(lhs.begin(), rhs.c_str(), lhs.size() << 1);
    }

    bool operator==(std::wstring const & lhs, WStringLiteral const & rhs)
    {
        return (rhs == lhs);
    }

    bool operator!=(WStringLiteral const & lhs, std::wstring const & rhs)
    {
        return !(lhs == rhs);
    }

    bool operator!=(std::wstring const & lhs, WStringLiteral const & rhs)
    {
        return !(rhs == lhs);
    }

    bool operator==(GlobalString const & lhs, GlobalString const & rhs)
    {
        return (*lhs == *rhs);
    }

    bool operator!=(GlobalString const & lhs, GlobalString const & rhs)
    {
        return (*lhs != *rhs);
    }

    bool operator==(GlobalString const & lhs, std::string const & rhs)
    {
        return (*lhs == rhs);
    }

    bool operator==(std::string const & lhs, GlobalString const & rhs)
    {
        return (lhs == *rhs);
    }

    bool operator!=(GlobalString const & lhs, std::string const & rhs)
    {
        return (*lhs != rhs);
    }

    bool operator!=(std::string const & lhs, GlobalString const & rhs)
    {
        return (lhs != *rhs);
    }

    bool operator==(GlobalWString const & lhs, GlobalWString const & rhs)
    {
        return (*lhs == *rhs);
    }

    bool operator!=(GlobalWString const & lhs, GlobalWString const & rhs)
    {
        return (*lhs != *rhs);
    }

    bool operator==(GlobalWString const & lhs, std::wstring const & rhs)
    {
        return (*lhs == rhs);
    }

    bool operator==(std::wstring const & lhs, GlobalWString const & rhs)
    {
        return (lhs == *rhs);
    }

    bool operator!=(GlobalWString const & lhs, std::wstring const & rhs)
    {
        return (*lhs != rhs);
    }

    bool operator!=(std::wstring const & lhs, GlobalWString const & rhs)
    {
        return (lhs != *rhs);
    }
} // end namespace 
