/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    KXmlParser.cpp

    Description:
      Kernel Tempate Library (KTL) XML Parser base class implementation

    History:
      NOTE: This is a direct port of FWXML originally written by raymcc
      richhas          16-Jan-2012         Initial version.

--*/

module;
#include <cstdint>

module opensf.ktl.xml;
import std;

ktl::StatusCode
KXmlParser::Create(/* [out] */ KXmlParser::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    Result = new (AllocationTag, Allocator) KXmlParser();
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }
    
    return ktl::status::success;
}

KXmlParser::KXmlParser()
{
}

KXmlParser::~KXmlParser()
{
}

ktl::StatusCode
KXmlParser::Parse(/* [in][size_is(Size)] */ wchar_t* Src, /* [in] */ std::uint32_t Size, /* [in] */ IHook& HookToUse)
{
    Reset();
    _Hook = &HookToUse;
    _Start = Src;
    _CurrentPos = _Start;
    _LastValid = _Start + Size;

    ktl::StatusCode    status = RecognizeXmlHeader();       // Won't fail if not present
    if (ktl::status::succeeded(status))
    {
        status = RecognizeElement();
        if (ktl::status::succeeded(status))
        {
            status = _Hook->Done(false);
        }
    }

    if (!ktl::status::succeeded(status))
    {
        ktl::Invariant(ktl::status::succeeded(_Hook->Done(true)), "ktl::status::succeeded(_Hook->Done(true))");
    }

    return status;
}

void KXmlParser::Reset()
{
    _Start = 0;
    _CurrentPos = 0;
    _LastValid = 0;
    _LineNumber = 1;
    _CharPos = 1;
}

std::uint32_t
KXmlParser::GetFailedLine()
{
    return _LineNumber;
}

std::uint32_t
KXmlParser::GetFailedCharaterPosition()
{
    return _CharPos;
}

ktl::StatusCode
KXmlParser::RecognizeIdent2(/* [out][size_is(IdentLen)] */ wchar_t*& Ident, /* [out] */ std::uint32_t& IdentLen, /* [out][nullable_result][size_is(NsPrefixLen)] */ wchar_t*& NsPrefix, /* [out] */ std::uint32_t& NsPrefixLen)
{
    ktl::StatusCode    status = ktl::status::success;
    wchar_t       c;
    bool nsfound = false;

    Ident = 0;
    NsPrefix = 0;
    IdentLen = 0;
    NsPrefixLen = 0;

    //
    // Well, it *looks* like we might be in business. But
    // we can trust nobody to give us good XML, so we'll just
    // check that first character and see if it's true W3C.
    //
    status = Peek(c);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    if (!LegalIdent_FirstChar(c))
    {
        return K_STATUS_XML_INVALID_NAME;
    }

    Ident = (wchar_t*)_CurrentPos;
    IdentLen++;

    status = Next();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    //
    //  Well, let's try to go for the whole name.
    //
    #pragma warning(disable:4127)   // C4127: conditional expression is constant
    while(true)
    {
        status = Peek(c);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        if (c == L':')
        {
            if (nsfound)
            {
                return K_STATUS_XML_SYNTAX_ERROR;   // Two namespaces? hardly.
            }

            // If here, we have been recognizing a namespace prefix instead
            // of an element without knowing it.  Such deception deserves a brain transplant.
            // We'll do an identity switch.
            nsfound = true;
            NsPrefix = Ident;
            NsPrefixLen = IdentLen;
            IdentLen = 0;

            status = Next();
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            Ident = (wchar_t*) _CurrentPos;
            continue;
        }

        else if (!LegalIdent_Char(c))
        {
            break;
        }
        else
        {
            IdentLen++;
        }

        status = Next();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }

    return (nsfound && (IdentLen == 0)) ? K_STATUS_XML_SYNTAX_ERROR : ktl::status::success;
}

ktl::StatusCode
                
KXmlParser::RecognizeQString(/* [out][size_is(Len)] */ wchar_t*& Target, /* [out] */ std::uint32_t& Len)
{
    ktl::StatusCode    status = ktl::status::success;
    wchar_t       chStart;

    Target = 0;
    Len = 0;

    status = Peek(chStart);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    if ((chStart != L'"') && (chStart != L'\''))
    {
        return K_STATUS_XML_INVALID_ATTRIBUTE;
    }

    status = Next();     // Skip open quote
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    Target = (wchar_t*)_CurrentPos;
    
    #pragma warning(disable:4127)   // C4127: conditional expression is constant
    while (true)
    {
        wchar_t       c;

        status = Peek(c);       // Next char
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = Next();        // Move forward
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        if (c == chStart)       // If close quote, we're done
        {
            break;
        }

        Len++;
    }

    return ktl::status::success;
}


//
//  Recognizes all the attributes for a given element
//
ktl::StatusCode
KXmlParser::RecognizeAttributes(/* [in] */ bool HeaderAttributes)
{
    ktl::StatusCode        status = ktl::status::success;

    wchar_t*          name = 0;
    wchar_t*          nsPrefix = 0;
    wchar_t*          textValue = 0;
    std::uint32_t           nameLength;
    std::uint32_t           nsPrefixLength;
    std::uint32_t           textValueLength;
    wchar_t           c;

    status = StripWs();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    while (ktl::status::succeeded(status = Peek(c)) && (c != L'>') && (c != L'?') && (c != L'/'))
    {
        status = RecognizeIdent2(name, nameLength, nsPrefix, nsPrefixLength);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = StripWs();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        wchar_t c1;
        status = Peek(c1);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        if (c1 != L'=')
        {
            return K_STATUS_XML_INVALID_ATTRIBUTE;
        }

        status = Next();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = StripWs();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = RecognizeQString(textValue, textValueLength);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = StripWs();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = _Hook->AddAttribute(HeaderAttributes, nsPrefix, nsPrefixLength, name, nameLength, textValue, textValueLength);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = _Hook->CloseAllAttributes();
    return status;
}

//
//  Recognizes an element.  A precondition is that any comments have been stripped
//  and that the current position is < followed by a legal ident char.  This should
//  be ensured by the prior caller.  This code strips trailing comments or comments
//  within the content so that each new recursive call meets this precondition.
//
ktl::StatusCode
KXmlParser::RecognizeElement()
{
    //* Local stack frame for this function. This is used to implement a look aside stack
    //  for this function to avoid potential stack overflow issues when running in the 
    //  kernel.

    class StackFrame
    {
    public:
        ktl::StatusCode        status;
        wchar_t*          eltok;
        wchar_t*          elnstok;
        wchar_t*          endeltok;
        wchar_t*          endelnstok;

        std::uint32_t           eltokLength;
        std::uint32_t           elnstokLength;
        std::uint32_t           endeltokLength;
        std::uint32_t           endelnstokLength;
        bool namespaceSeen;

        wchar_t const*    startElement;
        wchar_t const*    endElement;
        wchar_t           c;
        wchar_t           c1;

    public:
        StackFrame(wchar_t const* StartElement)
        {
            status = ktl::status::success;
            namespaceSeen = false;
            startElement = StartElement;
            endElement = nullptr;
        }

    private:
        StackFrame() {}
    };

    // Allocate local stack
    constexpr auto size = sizeof(StackFrame) * MaxNestedElements;
    static_assert(size <= UINT32_MAX);
    KUniquePtr<std::byte> storage(new (KTL_TAG_XMLPARSER, GetThisAllocator()) std::byte[size]);
    auto* const stack = reinterpret_cast<StackFrame*>(storage.get());

    if (stack == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    StackFrame*         csf = stack + MaxNestedElements;        // current stack frame pointer
    ktl::StatusCode            result = ktl::status::success;

    // Local redirect macros
    #define $return(s)  result = s; goto PopStack;
    #define eltok csf->eltok
    #define elnstok csf->elnstok
    #define endeltok csf->endeltok
    #define endelnstok csf->endelnstok
    #define eltokLength csf->eltokLength
    #define elnstokLength csf->elnstokLength
    #define endeltokLength csf->endeltokLength
    #define endelnstokLength csf->endelnstokLength
    #define namespaceSeen csf->namespaceSeen
    #define startElement csf->startElement
    #define endElement csf->endElement
    #define c csf->c
    #define c1 csf->c1

    // Trap recursive calls
    #define RecognizeElement() goto PushStack; ReturnFromNestedCall:


PushStack:
    // Create new stack frame
    csf -= 1;

    ktl::DebugAssert([&] { return csf > stack; });
    if (csf == stack)
    {
        return K_STATUS_XML_PARSER_LIMIT;           // Stack overflow
    }
    #define return BUGGGG

    new(csf) StackFrame(_CurrentPos);
    {
        //
        // This is where the evil starts.  We must be positioned
        // on the '<' and a legal ident by the previous code.
        // Relying on friends in previous code is risky but we'll do it in this case.
        //
        csf->status = Peek(c);
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        if (c != L'<')
        {
            $return(K_STATUS_XML_SYNTAX_ERROR);
        }

        csf->status = Next();
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        csf->status = RecognizeIdent2(eltok, eltokLength, elnstok, elnstokLength);
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        csf->status = _Hook->OpenElement(elnstok, elnstokLength, eltok, eltokLength, startElement);
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        csf->status = RecognizeAttributes(false);
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        //
        // Check for wimpy element with no content.
        //
        if (PeekMultiple(csf->status, L"/>", 2) && ktl::status::succeeded(csf->status))
        {
            csf->status = SkipNext(2);       // strip "/>"
            if (!ktl::status::succeeded(csf->status))
            {
                $return(csf->status);
            }

            endElement = _CurrentPos;
            csf->status = StripComments();
            if (!ktl::status::succeeded(csf->status))
            {
                $return(csf->status);
            }

            std::uint64_t       eleSize = endElement - startElement;
            ktl::Invariant(eleSize <= UINT32_MAX, "eleSize <= UINT32_MAX");

            csf->status = _Hook->CloseElement((std::uint32_t)eleSize);
            if (!ktl::status::succeeded(csf->status))
            {
                $return(csf->status);
            }

            $return(ktl::status::success);
        }
        else if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        //
        // If here, we have a standard element with content.
        //
        csf->status = Peek(c);
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }
        if (c != L'>')
        {
            $return(K_STATUS_XML_SYNTAX_ERROR);
        }

        csf->status = Next();
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        // Content for this element can be interlaced with child elements.
        #pragma warning(disable:4127)   // C4127: conditional expression is constant
        while(true)
        {
            csf->status = Peek(c);
            if (!ktl::status::succeeded(csf->status))
            {
                $return(csf->status);
            }

            csf->status = Peek(c1, 1);
            if (!ktl::status::succeeded(csf->status))
            {
                $return(csf->status);
            }

            if (c == L'<' && LegalIdent_FirstChar(c1))
            {
                // Hmm. We are now at the '<' symbol. Any comments in the content will have
                // been removed, so we are either about to close the element, or recurse into
                // a child element.

                RecognizeElement();
                csf->status = result;
                if (!ktl::status::succeeded(csf->status))
                {
                    $return(csf->status);
                }
            }
            else if (PeekMultiple(csf->status, L"</", 2) && ktl::status::succeeded(csf->status))
            {
                //we are at the end of this element
                break;
            }
            else
            {
                // Recognize  content for this element
                csf->status = RecognizeContent();
                if (!ktl::status::succeeded(csf->status))
                {
                    $return(csf->status);
                }
            }
        }
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }
    
        //we are at the end of this element
        csf->status = SkipNext(2);       // Strip "</"
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        csf->status = RecognizeIdent2(endeltok, endeltokLength, endelnstok, endelnstokLength);
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        if ((endeltokLength != eltokLength) ||
            (StrNCmp(endeltok, eltok, std::min(endeltokLength, eltokLength)) != 0) ||
            (endelnstokLength != elnstokLength) ||
            (StrNCmp(endelnstok, elnstok, std::min(endelnstokLength, elnstokLength)) != 0))
        {
            $return(K_STATUS_XML_MISMATCHED_ELEMENT);
        }

        csf->status = Peek(c);
        if (c != L'>')
        {
            $return(K_STATUS_XML_SYNTAX_ERROR);
        }

        csf->status = Next();
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        endElement = _CurrentPos;

        // Strip trailing ws and comments.... may hit end-of-file in the process!  That's OK!
        csf->status = StripComments();
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        std::uint64_t   eleSize = endElement - startElement;
        ktl::Invariant(eleSize <= UINT32_MAX, "eleSize <= UINT32_MAX");
        csf->status = _Hook->CloseElement((std::uint32_t)eleSize);
        if (!ktl::status::succeeded(csf->status))
        {
            $return(csf->status);
        }

        $return(ktl::status::success);
    }

PopStack:
    #undef $return
    #undef return
    #undef eltok
    #undef elnstok
    #undef endeltok
    #undef endelnstok
    #undef eltokLength
    #undef elnstokLength
    #undef endeltokLength
    #undef endelnstokLength
    #undef namespaceSeen
    #undef startElement
    #undef endElement
    #undef c
    #undef c1
    #undef RecognizeElement

    if (csf == &stack[MaxNestedElements - 1])
    {
        // At TOS - time to return
        return result;
    }

    csf++;
    ktl::Invariant(csf < &stack[MaxNestedElements], "csf < &stack[MaxNestedElements]");
    goto ReturnFromNestedCall;
}

ktl::StatusCode
KXmlParser::StripComments()
{
    ktl::StatusCode status = StripWs();

    if (!ktl::status::succeeded(status) && (status != K_STATUS_XML_END_OF_INPUT))
    {
        return status;
    }

    bool commentStripped;
    while (ktl::status::succeeded(status = StripComment(commentStripped)) && commentStripped)
    {
        status = StripWs();
        if (!ktl::status::succeeded(status))
        {
            if (status != K_STATUS_XML_END_OF_INPUT)
            {
                return(status);
            }

            break;
        }
    }
    if (!ktl::status::succeeded(status) && (status != K_STATUS_XML_END_OF_INPUT))
    {
        return status;
    }

    return ktl::status::success;
}

ktl::StatusCode
KXmlParser::RecognizeXmlHeader()
{
    ktl::StatusCode        status = ktl::status::success;
    wchar_t           c;

    StripWs();

    // Assume < is the current position
    if (!ktl::status::succeeded((status = Peek(c, 1))) || (c != L'?'))
    {
        return status;
    }

    status = SkipNext(2);           // Strip "<?"
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    wchar_t*      xmlIdent = nullptr;
    std::uint32_t       xmlIdentLen = 0;
    wchar_t*      ns = nullptr;
    std::uint32_t       nsLen = 0;

    status = RecognizeIdent2(xmlIdent, xmlIdentLen, ns, nsLen);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    if ((xmlIdentLen != 3) || (StrNCmp(xmlIdent, L"xml", 3) != 0))
    {
        return K_STATUS_XML_HEADER_ERROR;
    }

    status = RecognizeAttributes(true);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = Peek(c);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }
    if (c != L'?')
    {
        return K_STATUS_XML_HEADER_ERROR;
    }

    status = Next();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = Peek(c);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }
    if (c != L'>')
    {
        return K_STATUS_XML_HEADER_ERROR;
    }

    status = Next();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = StripWs();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    bool commentStripped;
    while (ktl::status::succeeded(status = StripComment(commentStripped)) && commentStripped)
    {
        status = StripWs();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }

    return status;
}

const wchar_t* KXmlParser::CDATA_BEGIN_TAG = L"<![CDATA[";
const wchar_t* KXmlParser::CDATA_END_TAG = L"]]>";

ktl::StatusCode
KXmlParser::RecognizeCDATA(/* [out] */ bool& Result)
{
    Result = false;

    if (_CurrentPos + 8 >= _LastValid)
    {
        return ktl::status::success;
    }

    if (_CurrentPos[0] == L'<' &&
        _CurrentPos[1] == L'!' &&
        _CurrentPos[2] == L'[' &&
        _CurrentPos[3] == L'C' &&
        _CurrentPos[4] == L'D' &&
        _CurrentPos[5] == L'A' &&
        _CurrentPos[6] == L'T' &&
        _CurrentPos[7] == L'A' &&
        _CurrentPos[8] == L'[')
    {
        //now we are in valid CDATA section skip <!CDATA[
        if (_CurrentPos + 9 >= _LastValid)
        {
            return K_STATUS_XML_END_OF_INPUT;
        }

        _CurrentPos += 9;
        _CharPos += 9;

        #pragma warning(disable:4127)   // C4127: conditional expression is constant
        while (true)
        {
            if (_CurrentPos+3 >= _LastValid)
            {
                return K_STATUS_XML_END_OF_INPUT;
            }
            if (( _CurrentPos[2] == L']')||( _CurrentPos[2] == L'>'))
            {
                if ( (_CurrentPos[0] == L']') &&
                     (_CurrentPos[1] == L']') &&
                     (_CurrentPos[2] == L'>'))
                {
                    _CurrentPos += 3;
                    _CharPos += 3;
                    Result = true;
                    return ktl::status::success;
                }
                else
                {
                    _CurrentPos += 1;
                    _CharPos += 1;
                }
            }
            else
            {
                _CurrentPos += 3;
                _CharPos += 3;
            }
        }
    }
    return ktl::status::success;
}

ktl::StatusCode
KXmlParser::RecognizeContent()
{
    ktl::StatusCode    status = ktl::status::success;
    wchar_t       c;
    std::uint64_t   len = 0;
    wchar_t*      beginPos = (wchar_t*)_CurrentPos;
    bool preserveWhitespace = _Hook->ElementWhitespacePreserved();

    #pragma warning(disable:4127)   // C4127: conditional expression is constant
    while(true)
    {
        status = Peek(c);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        if (c == L'<')
        {
             //recognize content from pBeginPos to m_pCurrentPos
            len = _CurrentPos - beginPos;
            if (len > 0)
            {
                if (!preserveWhitespace)
                {
                    // Trim any whitespace from front and end of the value the the hook
                    // says the current element does NOT preseve it
                    while ((len > 0) && (IsSpace(*_CurrentPos)))
                    {
                        // Trim trailing whitespace
                        _CurrentPos--;
                        len--;
                    }

                    while ((len > 0) && (IsSpace(*beginPos)))
                    {
                        // Trim leading whitespace
                        beginPos++;
                        len--;
                    }

                    if (len == 0)
                    {
                        ktl::DebugAssert([&] { return beginPos == _CurrentPos; });
                        continue;
                    }
                }

                if (len > 0)
                {
                    ktl::Invariant(len <= UINT32_MAX, "len <= UINT32_MAX");
                    status = _Hook->AddContent(1, XSDTYPE_string, beginPos, (std::uint32_t)len);
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }
                }
            }
            beginPos = (wchar_t*)_CurrentPos;

            bool haveCDATA;
            if (ktl::status::succeeded(status = RecognizeCDATA(haveCDATA)) && haveCDATA)
            {
                //
                // Adding CDATA as part of the content
                //
                len = _CurrentPos - beginPos - CDATA_START_LENGTH - CDATA_END_LENGTH;

                ktl::Invariant(len <= UINT32_MAX, "len <= UINT32_MAX");
                status = _Hook->AddContent(1, XSDTYPE_CDATA, beginPos + CDATA_START_LENGTH, (std::uint32_t)len);
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                beginPos = (wchar_t*)_CurrentPos;
                continue;
            }
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            bool strippedComment;
            if (ktl::status::succeeded(status = StripComment(strippedComment)) && strippedComment)
            {
                //
                // Add comment as part of the content
                //
                beginPos = (wchar_t*)_CurrentPos;
                continue;
            }
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            wchar_t       c1;
            status = Peek(c);
            if (!ktl::status::succeeded(status))
            {
                return status;
            }
            status = Peek(c1, 1);
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            if (c == L'<' && LegalIdent_FirstChar(c1))
            {
                //valid start of the child element break
               break;
            }
            else if ((c == L'<' && c1 == L'/'))
            {
                //valid end of the current element break
                break;
            }

            //
            //if < does not imply cdata, comment, element or end of element then its
            //syntax error

            return K_STATUS_XML_SYNTAX_ERROR;
        }

        status = Next();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }

    return ktl::status::success;
}


