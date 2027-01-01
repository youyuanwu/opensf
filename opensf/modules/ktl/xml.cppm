/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.xml

    Description:
      Kernel Tempate Library (KTL) XML Parser base class defintions

    History:
      NOTE: This is a direct port of FWXML originally written by raymcc
      richhas          16-Jan-2012         Initial version.

--*/


export module opensf.ktl.xml;
import std;
export import opensf.ktl.memory;

export class KXmlParser : public KObject<KXmlParser>, public KShared<KXmlParser>
{
    friend class KShared<KXmlParser>;
    friend void ::_delete<KXmlParser>(KXmlParser*);
    KXmlParser();
    KXmlParser(KXmlParser const&) = delete;
    KXmlParser& operator=(KXmlParser const&) = delete;
    ~KXmlParser();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KXmlParser>;
    using CSPtr = KSharedPtr<KXmlParser const>;

    typedef enum  {
        XSDTYPE_string,                  // strVal
        XSDTYPE_token,                   // strVal
        XSDTYPE_byte,                    // lowest 8 bits of lVal
        XSDTYPE_unsignedByte,            // lowest 8 bits of lVal
        XSDTYPE_base64Binary,            // strVal
        XSDTYPE_hexBinary,               // strVal
        XSDTYPE_integer,                 // lVal
        XSDTYPE_int,                     // lVal
        XSDTYPE_unsignedInt,             // lVal
        XSDTYPE_long,                    // int64Val
        XSDTYPE_unsignedLong,            // int64Val
        XSDTYPE_short,                   // lowest 16 bits of lVal
        XSDTYPE_unsignedShort,           // lowest 16 bits of lVal
        XSDTYPE_double,                  // dblVal
        XSDTYPE_boolean,                 // boolVal
        XSDTYPE_time,                    // strVal
        XSDTYPE_dateTime,                // strVal
        XSDTYPE_duration,                // strVal
        XSDTYPE_date,                    // strVal
        XSDTYPE_anyURI,                  // strVal
        XSDTYPE_language,                // strVal
        XSDTYPE_CDATA                    // byte array
    }   XSDTYPE;

    //** Abstract interface implemented by parser extension
    class IHook
    {
    public:
	    virtual ~IHook() {}

        // Called when a new element is discovered - establishes a "current" element - loigcally a "push" operation
        virtual ktl::StatusCode OpenElement(
            /* [in][size_is(ElementNsLength)] */ wchar_t* ElementNs,
            /* [in] */ std::uint32_t  ElementNsLength,
            /* [in][size_is(ElementNameLength)] */ wchar_t* ElementName,
            /* [in] */ std::uint32_t  ElementNameLength,
            /* [in][string] */ const wchar_t* StartElementSection) = 0;

        // Called for every attribute on a discovered element
        virtual ktl::StatusCode AddAttribute(
            /* [in] */ bool HeaderAttributes,    // Set to true if these are the <?xml header attributes
            /* [in][size_is(AttributeNsLength)] */ wchar_t* AttributeNs,
            /* [in] */ std::uint32_t  AttributeNsLength,
            /* [in][size_is(AttributeNameLength)] */ wchar_t* AttributeName,
            /* [in] */ std::uint32_t  AttributeNameLength,
            /* [in][size_is(ValueLength)] */ wchar_t* Value,
            /* [in] */ std::uint32_t  ValueLength
            ) = 0;

        // Called when is it known that all attributes for the current element have been discovered
        virtual ktl::StatusCode CloseAllAttributes() = 0;

        virtual ktl::StatusCode AddContent(
            /* [in] */ std::uint32_t  ContentIndex,
            /* [in] */ std::uint32_t  ContentType,
            /* [in][size_is(ContentLength)] */ wchar_t* ContentText,
            /* [in] */ std::uint32_t  ContentLength
            ) = 0;

        // Called when the current element's end is has been discovered
        virtual ktl::StatusCode CloseElement(/* [in] */ std::uint32_t ElementSectionLength) = 0;

        // Called when the Parse() has completed
        virtual ktl::StatusCode Done(/* [in] */ bool Error) = 0;

        // Called for the current element to discovery the whitespace preservation rule for that element
        virtual bool ElementWhitespacePreserved() = 0;
    };

    //** Public interface
    static constexpr std::uint32_t MaxNestedElements = 64;

    // Factory
    static ktl::StatusCode
    Create(/* [out] */ KXmlParser::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag);

    // Parse Src (for the length of SizeOfSrc) for an XML document; passing the discovered XML components to
    // the provides IHook instance.
    ktl::StatusCode
    Parse(/* [in][size_is(SizeOfSrc)] */ wchar_t* Src, /* [in] */ std::uint32_t SizeOfSrc, /* [in] */ IHook& HookToUse);

    // Allow reuse of the instance.
    void
    Reset();

    // Failed line and position properties
    std::uint32_t
    GetFailedLine();

    std::uint32_t
    GetFailedCharaterPosition();

private:
    ktl::StatusCode RecognizeIdent2(/* [out][size_is(IdentLen)] */ wchar_t*& Ident, /* [out] */ std::uint32_t& IdentLen, /* [out][nullable_result][size_is(NsPrefixLen)] */ wchar_t*& NsPrefix, /* [out] */ std::uint32_t& NsPrefixLen);
    ktl::StatusCode RecognizeElement();
    ktl::StatusCode RecognizeXmlHeader();
    ktl::StatusCode RecognizeAttributes(/* [in] */ bool HeaderAttributes);
    ktl::StatusCode RecognizeQString(/* [out][size_is(Len)] */ wchar_t*& Target, /* [out] */ std::uint32_t& Len);
    ktl::StatusCode RecognizeContent();
    ktl::StatusCode RecognizeCDATA(/* [out] */ bool& Result);
    ktl::StatusCode StripComments();

    inline bool IsSpace(wchar_t Char)
    {
        return ((Char == 0x0009) ||     // HT
                (Char == 0x000A) ||     // LF
                (Char == 0x000B) ||     // VT
                (Char == 0x000C) ||     // FF
                (Char == 0x000D) ||     // CR
                (Char == 0x0020));      // or space
    }

    inline std::int32_t StrNCmp(/* [in][size_is(Size)] */ const wchar_t* String1, /* [in][size_is(Size)] */ const wchar_t* String2, /* [in] */ std::uint32_t Size)
    {
        return std::wstring_view(String1, Size).compare(std::wstring_view(String2, Size));
    }

    inline ktl::StatusCode
    Peek(wchar_t& Result, std::int32_t Offset = 0)
    {
        if (_CurrentPos + Offset >= _LastValid)
        {
            return K_STATUS_XML_END_OF_INPUT;
        }

        Result = _CurrentPos[Offset];
        return ktl::status::success;
    }

    inline bool
    PeekMultiple(/* [out] */ ktl::StatusCode& Status, /* [in][size_is(LengthToPeek)] */ wchar_t const * const TestChars, std::uint32_t LengthToPeek)
    {
        Status = ktl::status::success;

        for (std::uint32_t ix = 0; ix < LengthToPeek; ix++)
        {
            wchar_t       c;
            Status = Peek(c, ix);
            if (!ktl::status::succeeded(Status) || (TestChars[ix] != c))
            {
                return false;
            }
        }

        return true;
    }

    inline ktl::StatusCode
    Next()
    {
        if ((_CurrentPos) >= _LastValid)
        {
            return K_STATUS_XML_END_OF_INPUT;
        }

        if (*_CurrentPos == L'\n')
        {
            _LineNumber++;
            _CharPos = 0;
        }

        _CharPos++;
        _CurrentPos++;

        return ktl::status::success;
    }

    inline ktl::StatusCode
    SkipNext(std::uint32_t CharsToSkip)
    {
        ktl::StatusCode    status = ktl::status::success;

        while (CharsToSkip > 0)
        {
            status = Next();
            if (!ktl::status::succeeded (status))
            {
                return status;
            }

            CharsToSkip--;
        }

        return ktl::status::success;
    }

    inline ktl::StatusCode
    StripWs()
    {
        #pragma warning(disable:4127)   // C4127: conditional expression is constant
        while(true)
        {
            wchar_t       c;
            ktl::StatusCode    status = Peek(c);
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            if (!IsSpace(c))
            {
                return ktl::status::success;
            }

            status = Next();
            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        };
    }

    inline ktl::StatusCode
    StripComment(bool& Result)
    {
        ktl::StatusCode    status = ktl::status::success;
        wchar_t       c;

        Result = false;

        if (!ktl::status::succeeded((status = Peek(c))) || (c != L'<')) // Quick short-circuit test
        {
            return status;
        }

        static wchar_t    startComment[]  = L"<!--";
        static wchar_t    endComment[]    = L"-->";

        Result = PeekMultiple(status, &startComment[0], 4);
        if (Result)
        {
            // Have comment start
            status = SkipNext(4);           // Skip start-of-comment
            if (ktl::status::succeeded(status))
            {
                // skip comment content - stopping at the end-of-comment
                while (!PeekMultiple(status, &endComment[0], 3))
                {
                    status = Next();
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }
                }
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                status = SkipNext(3);       // Skip end-of-comment
            }

            Result = (ktl::status::succeeded(status));
        }

        return status;
    }

    /*
    From http://www.w3.org/TR/2004/REC-xml11-20040204:

    Start-tag
    [40]   STag    ::=    '<' Name (S Attribute)* S? '>'

    [4]    NameStartChar    ::=    ":" | [A-Z] | "_" | [a-z] | [#xC0-#xD6] | [#xD8-#xF6] | [#xF8-#x2FF] |
                                    [#x370-#x37D] | [#x37F-#x1FFF] | [#x200C-#x200D] | [#x2070-#x218F] | [#x2C00-#x2FEF] |
                                    [#x3001-#xD7FF] | [#xF900-#xFDCF] | [#xFDF0-#xFFFD] | [#x10000-#xEFFFF]
    [4a]   NameChar    ::=    NameStartChar | "-" | "." | [0-9] | #xB7 | [#x0300-#x036F] | [#x203F-#x2040]
    [5]    Name    ::=    NameStartChar (NameChar)*
    */

    /*
        Currently LegalIdent_FirstChar doesn't deal with supplementary code points
        (Unicode code point between U+10000 and U+EFFFF)

        Also ":" is not allowed as the first char since we treat it as
        namespace prefix separator
    */
    inline bool
    LegalIdent_FirstChar(wchar_t Char)
    {
        if (Char >= L'a' && Char <= 'z') return true;
        if (Char >= L'A' && Char <= 'Z') return true;
        if (Char == L'_') return true;
        if (Char >= 0xC0 && Char <= 0xD6) return true;
        if (Char >= 0xD8 && Char <= 0xF6) return true;
        if (Char >= 0xF8 && Char <= 0x2FF) return true;
        if (Char >= 0x370 && Char <= 0x37D) return true;
        if (Char >= 0x37F && Char <= 0x1FFF) return true;
        if (Char == 0x200C || Char == 0x200D) return true;
        if (Char >= 0x2070 && Char <= 0x218F) return true;
        if (Char >= 0x2C00 && Char <= 0x2FEF) return true;
        if (Char >= 0x3001 && Char <= 0xD7FF) return true;
        if (Char >= 0xF900 && Char <= 0xFDCF) return true;
        if (Char >= 0xFDF0 && Char <= 0xFFFD) return true;
        return false;
    }

    inline bool
    LegalIdent_Char(wchar_t Char)
    {
        if (LegalIdent_FirstChar(Char))  return true;
        if (Char >= L'0' && Char <= L'9') return true;
        if (Char == L'.' || Char == L'-' || Char == 0xB7) return true;
        if (Char >= 0x300 && Char <= 0x36F) return true;
        if (Char >= 0x203F && Char <= 0x2040) return true;
        return false;
    }

private:
    wchar_t const*    _Start;
    wchar_t const*    _CurrentPos;
    wchar_t const*    _LastValid;
    std::uint32_t           _LineNumber;
    std::uint32_t           _CharPos;
    IHook*          _Hook;

    static const std::uint32_t  CDATA_START_LENGTH = 9;
    static const std::uint32_t  CDATA_END_LENGTH = 3;
    static const wchar_t* CDATA_BEGIN_TAG;
    static const wchar_t* CDATA_END_TAG;
};
