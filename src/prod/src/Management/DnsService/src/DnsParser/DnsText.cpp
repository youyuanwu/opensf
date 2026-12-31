// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"
#include "DnsText.h"
#if defined(PLATFORM_UNIX)
#include "IDNConversionUtility.h"
#endif

import std;
import opensf.dns.text;

using namespace DNS;

const std::uint32_t MAX_DNS_LABEL_SIZE = 63;
const std::uint32_t MAX_DNS_NAME_SIZE = 255;

bool ReadDnsText(
    /* [out] */ KStringA::SPtr& spText,
    /* [in] */ KAllocator& allocator,
    /* [in] */ BinaryReader& reader
);

bool WriteDnsLabel(
    /* [out] */ KStringA::SPtr& spAsciiText,
    /* [in] */ const KStringView& text,
    /* [in] */ DnsTextEncodingType encodingType
);

bool DnsText::Skip(
    /* [in] */ BinaryReader& reader
)
{
    char length = 1;
    while (length > 0)
    {
        if (!reader.ReadByte(/*out*/length))
        {
            return false;
        }

        // label has to start with 0 0 bits (length < 64)
        // pointer has to start with 1 1 bits (length >= 192)
        // combinations 0 1 and 1 0 are unused

        if (length > MAX_DNS_LABEL_SIZE)
        {
            // Compression offset is one byte in size
            if (!reader.Skip(sizeof(char)))
            {
                return false;
            }
        }
        else
        {
            if (!reader.Skip(length))
            {
                return false;
            }
        }
    }

    return true;
}

bool DnsText::Deserialize(
    /* [out] */ KString::SPtr& spText,
    /* [out] */ DnsTextEncodingType& encodingType,
    /* [in] */ KAllocator& allocator,
    /* [in] */ BinaryReader& reader
)
{
    encodingType = DnsTextEncodingTypeInvalid;

    KString::Create(/*out*/spText, allocator, MAX_DNS_NAME_SIZE + 1);
    spText->SetNullTerminator();

    KStringA::SPtr spAsciiText;
    if (!ReadDnsText(/*out*/spAsciiText, allocator, reader))
    {
        return false;
    }

    std::string_view bytes(static_cast<LPCSTR>(*spAsciiText), spAsciiText->Length());
    if (bytes.empty() || bytes.contains('\0')) return false;
    int numberOfCharsReceived = 0;
    if (std::ranges::all_of(bytes, [](unsigned char ch) { return ch < 0x80; }))
    {
        // Prefer IDN decoding for ASCII, including punycode.
        std::wstring ascii(bytes.begin(), bytes.end());
        numberOfCharsReceived = IdnToUnicode(0, ascii.data(), static_cast<int>(ascii.size()),
            *spText, spText->BufferSizeInChars() - 1);
    }
    if (numberOfCharsReceived > 0)
    {
        encodingType = DnsTextEncodingTypeIDN;
    }
    else
    {
        auto decoded = opensf::dns::from_utf8(bytes);
        if (!decoded || decoded->size() >= spText->BufferSizeInChars()) return false;
        std::ranges::copy(*decoded, static_cast<PWCHAR>(*spText));
        numberOfCharsReceived = static_cast<int>(decoded->size());
        encodingType = DnsTextEncodingTypeUTF8;
    }

    spText->SetLength(static_cast<std::uint32_t>(numberOfCharsReceived));
    if (!spText->SetNullTerminator())
    {
        return false;
    }

    return true;
}

bool DnsText::Serialize(
    /* [out] */ KStringA::SPtr& spResult,
    /* [in] */ KAllocator& allocator,
    /* [in] */ const KStringView& text,
    /* [in] */ DnsTextEncodingType encodingType
)
{
    KStringA::Create(/*out*/spResult, allocator);

    if (!text.IsEmpty())
    {
        LPCWSTR pBuffer = static_cast<LPCWSTR>(text);
        KStringView strDot(L".");

        std::uint32_t prevPos = 0;
        std::uint32_t pos = 0;
        while (text.Search(strDot, /*out*/pos, prevPos))
        {
            const std::uint32_t length = pos - prevPos;
            KStringView strView(PWCHAR(pBuffer + prevPos), length, length);

            if (!WriteDnsLabel(/*out*/spResult, strView, encodingType))
            {
                return false;
            }

            prevPos = pos + 1;
        }

        if (prevPos < text.Length())
        {
            const std::uint32_t length = text.Length() - prevPos;
            KStringView strView(PWCHAR(pBuffer + prevPos), length, length);

            if (!WriteDnsLabel(/*out*/spResult, strView, encodingType))
            {
                return false;
            }
        }
    }

    if (!spResult->AppendChar((char)(0)))
    {
        return false;
    }

    return true;
}

bool ReadDnsText(
    /* [out] */ KStringA::SPtr& spAsciiText,
    /* [in] */ KAllocator& allocator,
    /* [in] */ BinaryReader& reader
)
{
    char length;
    if (!reader.ReadByte(/*out*/length))
    {
        return false;
    }

    KStringA::Create(/*out*/spAsciiText, allocator);

    while (length != 0)
    {
        // Do not follow compression pointers in question names.
        if (static_cast<unsigned char>(length) > MAX_DNS_LABEL_SIZE) return false;
        if (spAsciiText->Length() > 0)
        {
            if (!spAsciiText->AppendChar('.'))
            {
                return false;
            }
        }

        KBuffer::SPtr spBuffer;
        KBuffer::Create(length, /*out*/spBuffer, allocator);

        if (!reader.ReadBytes(/*out*/*spBuffer, spBuffer->QuerySize()))
        {
            return false;
        }

        KStringViewA strView(
            static_cast<char*>(spBuffer->GetBuffer()),
            spBuffer->QuerySize(),
            spBuffer->QuerySize()
        );

        if (!spAsciiText->Concat(strView))
        {
            return false;
        }

        if (!reader.ReadByte(/*out*/length))
        {
            return false;
        }
    }

    return true;
}

bool WriteDnsLabel(
    /* [out] */ KStringA::SPtr& spAsciiText,
    /* [in] */ const KStringView& text,
    /* [in] */ DnsTextEncodingType encodingType
)
{
    if (text.Length() == 0)
    {
        if (!spAsciiText->AppendChar((char)0))
        {
            return false;
        }

        return true;
    }

    // Convert the label from IDN to ACSII
    if (encodingType == DnsTextEncodingTypeIDN)
    {
        WCHAR wszAsciiLabel[MAX_DNS_LABEL_SIZE];

        std::uint32_t flags = 0;
        int numberOfChars = 0;
        numberOfChars = IdnToAscii(flags,
            text, text.Length(),
            wszAsciiLabel, std::size(wszAsciiLabel)
        );

        if (0 == numberOfChars)
        {
            return false;
        }

        if (!spAsciiText->AppendChar((char)numberOfChars))
        {
            return false;
        }

        for (int i = 0; i < numberOfChars; i++)
        {
            if (!spAsciiText->AppendChar((char)wszAsciiLabel[i]))
            {
                return false;
            }
        }
    }
    else if (encodingType == DnsTextEncodingTypeUTF8)
    {
        auto label = opensf::dns::to_utf8({static_cast<LPCWSTR>(text), text.Length()}, MAX_DNS_LABEL_SIZE);
        if (!label || !spAsciiText->AppendChar(static_cast<char>(label->size()))) return false;
        auto size = static_cast<std::uint32_t>(label->size());
        return spAsciiText->Concat(KStringViewA(label->data(), size, size));
    }

    return true;
}
