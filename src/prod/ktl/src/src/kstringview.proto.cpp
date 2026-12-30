

/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kstringview.cpp

    Description:
      Kernel Tempate Library (KTL): KStringView prototype imp

      String manipulation & conversion utilities - implemented in a type

    History:
      raymcc          27-Feb-2012         Initial version.

--*/

// Type and constant type-specfic source parameter defs
#if defined(K$AnsiStringTarget)
#define K$KStringView KStringViewA
#define K$KDynString KDynStringA
#define K$KString KStringA
#define K$KBufferString KBufferStringA
#define K$KSharedBufferString KSharedBufferStringA
#define K$CHAR char
#define K$CHARSIZE 1
#define K$STRING(s) s

#else
#define K$KStringView KStringView
#define K$KDynString KDynString
#define K$KString KString
#define K$KBufferString KBufferString
#define K$KSharedBufferString KSharedBufferString
#define K$CHAR wchar_t
#define K$CHARSIZE 2
#define K$STRING(s) L##s
#endif

const std::uint32_t K$KStringView::MaxIso8601DateTime;
const std::uint32_t K$KStringView::MaxIso8601Duration;
const std::uint32_t K$KStringView::Max64BitNumString;
const std::uint32_t K$KStringView::Max32BitNumString;
const std::uint32_t K$KStringView::MaxBooleanString;
const std::uint32_t K$KStringView::MaxGuidString;
const std::uint32_t K$KStringView::GuidLengthInChars;
const std::uint32_t K$KStringView::MaxStandardType; // Largest of the above for properly sized temp work buffers used for conversion
const std::uint32_t K$KStringView::MaxLength;

//  KStringView::ToGUID
//
//
bool
K$KStringView::ToGUID(
    /* [out] */ opensf::guid& Dest
    ) const
{
    if (IsNull() || _LenInChars != GuidLengthInChars) { return false; }
    auto text = AsView();
    Dest = {};
    return text.front() == '{' && text.back() == '}' &&
        opensf::guid_text::parse(text.substr(1, text.size() - 2), Dest);
}

//
// KStringView::UnencodeEscapeChars
//
// Removes URI-style escapes and replaces
// them with their normal equivalent characters.
//
void
K$KStringView::UnencodeEscapeChars()
{
    if (IsEmpty())
    {
        return;
    }

    std::uint32_t  NewLength = _LenInChars;
    K$CHAR* Src = _Buffer;
    K$CHAR* Dest = _Buffer;
    K$CHAR* Last = _Buffer + _LenInChars;

    for (;;)
    {
        if (Src == Last)
        {
            break;
        }

        if (*Src != '%')
        {
            *Dest++ = *Src++;
            continue;
        }

        // If here, we have a possible escape sequence.
        // We err on the side of safety and ignore escapes
        // which don't conform.
        //
        if (Last - Src < 3)
        {
            break;
        }
        K$CHAR digit1 = Src[1];
        K$CHAR digit2 = Src[2];
        std::uint32_t v1, v2;
        if (!HexDigitToULONG(digit1, v1) || !HexDigitToULONG(digit2, v2))
        {
            break;
        }
        v1 *= 16;
        v2 += v1;
        K$CHAR NewChar = (K$CHAR) v2;
        *Dest++ = NewChar;
        Src += 3;
        NewLength -= 2;
    }

    _LenInChars = NewLength;
}

//  KStringView::FromGUID
//
//
bool
K$KStringView::FromGUID(
    /* [in] */ const opensf::guid& Src,
    /* [in] */ bool DoAppend
    )
{
    if (!DoAppend) { Clear(); }
    if (_BufLenInChars - _LenInChars < GuidLengthInChars) { return false; }
    auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(Src);
    std::copy(text.begin(), text.end(), _Buffer + _LenInChars);
    _LenInChars += GuidLengthInChars;
    return true;
}


//
//  KStringView::ToULONGLONG
//
bool
K$KStringView::ToULONGLONG(
    /* [out] */ std::uint64_t& Destination
    ) const
{
    return ktl::detail::parse_integer(AsView(), Destination);
}


//
//  KStringView::FromLONGLONG
//
bool
K$KStringView::FromLONGLONG(
    /* [in] */ std::int64_t Src,
    /* [in] */ bool DoAppend
    )
{
    if (!DoAppend) { Clear(); }
    if (IsNull()) { return false; }
    auto length = ktl::detail::format_integer(std::span(_Buffer, _BufLenInChars).subspan(_LenInChars), Src, 10);
    _LenInChars += length;
    return length != 0;
}


//
//  KStringView::ToLONGLONG
//
bool
K$KStringView::ToLONGLONG(
    /* [out] */ std::int64_t& Destination
    ) const
{
    return ktl::detail::parse_integer(AsView(), Destination);
}


//
//  KStringView::FromULONGLONG
//
bool
K$KStringView::FromULONGLONG(
    /* [in] */ std::uint64_t Src,
    /* [in] */ bool EncodeAsHex,
    /* [in] */ bool DoAppend
    )
{
    if (!DoAppend) { Clear(); }
    if (IsNull()) { return false; }
    auto length = ktl::detail::format_integer(std::span(_Buffer, _BufLenInChars).subspan(_LenInChars),
        Src, EncodeAsHex ? 16 : 10, EncodeAsHex);
    _LenInChars += length;
    return length != 0;
}

//
//  KStringView::CompareNoCase
//
std::int32_t
K$KStringView::CompareNoCase(
    /* [in] */ K$KStringView const & Comparand
    ) const
{
    std::uint32_t Temp;
    
    return(CompareNoCase(Comparand, Temp));
}

//
//  KStringView::CompareNoCase
//
std::int32_t
K$KStringView::CompareNoCase(
    /* [in] */ K$KStringView const & Comparand,
    /* [out] */ std::uint32_t& Index
    ) const
{
    if (Comparand.IsNull())
    {
        if (IsNull())
        {
            return 0;
        }
        else
        {
            return 1;
        }
    }
    else
    {
        if (IsNull())
        {
            return -1;
        }
    }

    std::uint32_t Max = _LenInChars > Comparand._LenInChars ? Comparand._LenInChars : _LenInChars;
    for (Index = 0; Index < Max; Index++)
    {
        K$CHAR c1 = CharToUpper(_Buffer[Index]);
        K$CHAR c2 = CharToUpper(Comparand._Buffer[Index]);
        std::int32_t Diff = c1 - c2;
        if (Diff > 0)
        {
            return 1;
        }
        else if (Diff < 0)
        {
            return -1;
        }
    }

    if (_LenInChars > Comparand._LenInChars)
    {
        return 1;
    }
    else if (Comparand._LenInChars > _LenInChars)
    {
        return -1;
    }
    return 0;
}

#if !defined(K$AnsiStringTarget)
//
//  KStringView::CompareNoCaseAnsi
//
std::int32_t
KStringView::CompareNoCaseAnsi(
    /* [in][optional][size_is(CharsToCompare)] */ char const * TestBuffer,
    /* [in] */ std::uint32_t CharsToCompare
    ) const
{
    if (IsNull())
    {
        if (TestBuffer == nullptr)
        {
            return 0;
        }
        else return -1;
    }
    else
    {
        if (!TestBuffer)
        {
            return 1;
        }
    }

    // If here, we have some stuff to compare.
    //
    for (std::uint32_t ix = 0; ix < CharsToCompare; ix++)
    {
        wchar_t c1 = CharToUpper(_Buffer[ix]);
        wchar_t c2 = CharToUpper(TestBuffer[ix]);
        std::int32_t Diff = c1 - c2;
        if (Diff > 0)
        {
            return 1;
        }
        else if (Diff < 0)
        {
            return -1;
        }
    }

    return 0;
}
#endif




bool K$KStringView::MatchUntil(/* [in] */ const K$KStringView& delimiters, /* [out] */ K$KStringView& result) const
{
    if (delimiters.IsNull() || IsEmpty()) { result.Zero(); return false; }
    auto text = AsView();
    auto end = text.find_first_of(delimiters.AsView());
    result = *this;
    result.SetLength(static_cast<std::uint32_t>(text.substr(0, end).size()));
    return true;
}

bool K$KStringView::MatchWhile(/* [in] */ const K$KStringView& accepted, /* [out] */ K$KStringView& result) const
{
    if (accepted.IsNull() || IsEmpty()) { result.Zero(); return false; }
    auto text = AsView();
    auto end = text.find_first_not_of(accepted.AsView());
    result = *this;
    result.SetLength(static_cast<std::uint32_t>(text.substr(0, end).size()));
    return true;
}

bool K$KStringView::FromSystemTimeToIso8601(std::int64_t time, bool append)
try
{
    if (IsNull()) { return false; }
    auto offset = append ? _LenInChars : 0;
    auto length = format_timestamp(std::span(_Buffer, _BufLenInChars).subspan(offset), time);
    if (!length) { return false; }
    _LenInChars = static_cast<std::uint32_t>(offset + length);
    return true;
}
catch (const std::bad_alloc&) { return false; }

bool K$KStringView::ToDurationFromTime(std::int64_t time)
try
{
    if (IsNull()) { return false; }
    auto length = format_duration(std::span(_Buffer, _BufLenInChars).subspan(_LenInChars), time);
    if (!length) { return false; }
    _LenInChars += static_cast<std::uint32_t>(length);
    SetNullTerminator();
    return true;
}
catch (const std::bad_alloc&) { return false; }

bool K$KStringView::ToTimeFromDuration(/* [out] */ std::int64_t& time) const
{
    return parse_duration(AsView(), time);
}

bool
K$KStringView::Search(
    /* [in] */ K$KStringView const & Target,
    /* [out] */ std::uint32_t& Pos,
    /* [in] */ std::uint32_t  StartPos
    ) const
{
    if (Target.IsEmpty()) { return false; }
    auto index = AsView().find(Target.AsView(), StartPos);
    if (index == std::basic_string_view<K$CHAR>::npos) { return false; }
    Pos = static_cast<std::uint32_t>(index);
    return true;
}

bool
K$KStringView::RSearch(
    /* [in] */ K$KStringView const& Target,
    /* [in] */ std::uint32_t& Pos,
    /* [in] */ std::uint32_t  LimitPos
    ) const
{
    if (Target.IsEmpty()) { return false; }
    auto text = AsView();
    if (LimitPos < text.size()) { text = text.substr(0, LimitPos + 1); }
    auto index = text.rfind(Target.AsView());
    if (index == text.npos) { return false; }
    Pos = static_cast<std::uint32_t>(index);
    return true;
}


bool
K$KStringView::Replace(
     /* [in] */ K$KStringView const & Target,
     /* [in] */ K$KStringView const & Replacement,
    /* [out] */ std::uint32_t& ReplacementCount,
     /* [in] */ bool ReplaceAll
    )
{
    ReplacementCount = 0;
    std::uint32_t StartPos = 0;

    if (IsEmpty() || Target.Length() == 0)
    {
        return false;
    }

    for (;;)
    {
        std::uint32_t Locus;
        bool Res = Search(Target, Locus, StartPos);
        if (!Res)
        {
            // We're done.  The target wasn't present.
            //
            return true;
        }

        // If here, there is an occurrence. First determine if it will fit.
        //
        std::uint32_t NetChange = Replacement.Length() - Target.Length();
        if (_LenInChars + NetChange > _BufLenInChars)
        {
            return false;   // Won't fit.
        }

        // If here, we can do the replacement.
        //
        Res = Remove(Locus, Target.Length());
        if (!Res)
        {
            return false;
        }
        if (Replacement.Length())
        {
            Res = Insert(Locus, Replacement);
            if (!Res)
            {
                return false;
            }
        }
        if (ReplaceAll == false)
        {
            break;
        }

        ReplacementCount++;
        StartPos = (Locus + Replacement.Length());
    }

    return true;
}


//
// Shared strings retain KTL ownership; their writable storage belongs to KDynString.
K$KString::K$KString() : K$KDynString(GetThisAllocator()) {}
K$KString::~K$KString() = default;

ktl::StatusCode K$KString::Create(K$KString::SPtr& result, KAllocator& allocator, std::uint32_t capacity)
{
    result = Create(allocator, capacity);
    return result ? ktl::status::success : ktl::status::insufficient_resources;
}

ktl::StatusCode K$KString::Create(/* [out] */ K$KString::SPtr& result, /* [in] */ KAllocator& allocator,
                          /* [in] */ const K$KStringView& source, /* [in] */ bool terminate)
{
    auto copy = Create(allocator);
    if (!copy || (!source.IsNull() && !copy->CopyFrom(source, terminate)))
    {
        result = nullptr;
        return ktl::status::insufficient_resources;
    }
    if (source.IsNull() && terminate) { result = nullptr; return ktl::status::unsuccessful; }
    result = std::move(copy);
    return ktl::status::success;
}

ktl::StatusCode K$KString::Create(/* [out] */ K$KString::SPtr& result, /* [in] */ KAllocator& allocator, /* [in] */ const K$CHAR* text, /* [in] */ bool terminate)
{
    return Create(result, allocator, K$KStringView(text), terminate);
}

K$KString::SPtr K$KString::Create(/* [in] */ KAllocator& allocator)
{
    return _new(KTL_TAG_BUFFERED_STRINGVIEW, allocator) K$KString;
}

K$KString::SPtr K$KString::Create(/* [in] */ KAllocator& allocator, /* [in] */ std::uint32_t capacity)
{
    auto result = Create(allocator);
    if (!result || !result->Resize(capacity)) { return nullptr; }
    return result;
}

K$KString::SPtr K$KString::Clone(/* [in] */ bool terminate) const
{
    return Create(*this, GetThisAllocator(), terminate);
}

K$KString::SPtr K$KString::Create(const K$CHAR* text, KAllocator& allocator, bool terminate)
{
    if (!text || !*text) { return nullptr; }
    return Create(K$KStringView(text), allocator, terminate);
}

K$KString::SPtr K$KString::Create(const K$KStringView& source, KAllocator& allocator, bool terminate)
{
    if (source.IsNull()) { return nullptr; }
    K$KString::SPtr result;
    Create(result, allocator, source, terminate);
    return result;
}

#if !defined(K$AnsiStringTarget)
ktl::StatusCode KString::Create(/* [out] */ KString::SPtr& result, /* [in] */ KAllocator& allocator, /* [in] */ const opensf::utf16::counted_string& source, /* [in] */ bool terminate)
{
    return Create(result, allocator, KStringView(source), terminate);
}

KString::SPtr KString::Create(opensf::utf16::counted_string& source, KAllocator& allocator, bool terminate)
{
    if (!source.Length) { return nullptr; }
    return Create(KStringView(source), allocator, terminate);
}
#endif

ktl::StatusCode
K$KBufferString::MapBackingBuffer(
    /* [in] */ KBuffer& Buffer,
    /* [in] */ std::uint32_t StringLengthInChars,
    /* [in] */ std::uint32_t ByteOffset,
    /* [in] */ std::uint32_t MaxStringLengthInChars
    )
{
    std::uint32_t kBufferSize = Buffer.QuerySize();
    if (kBufferSize < ByteOffset)  //  Offset starts beyond end of buffer
    {
        return ktl::status::invalid_parameter_3;
    }

    std::uint32_t remainingBufferLengthInChars = (kBufferSize - ByteOffset) / K$CHARSIZE;
    std::uint32_t bufferLengthInChars = __min(remainingBufferLengthInChars, MaxStringLengthInChars);
    if (bufferLengthInChars < StringLengthInChars)  //  String size is larger than allowed buffer region
    {
        return ktl::status::invalid_parameter_2;
    }

    void* stringPtr = static_cast<char*>(Buffer.GetBuffer()) + ByteOffset;

    _KBuffer = &Buffer;
    _Buffer = static_cast<K$CHAR*>(stringPtr);
    _BufLenInChars = bufferLengthInChars;
    _LenInChars = StringLengthInChars;

    return ktl::status::success;
}

void
K$KBufferString::UnMapBackingBuffer()
{
    Zero();
    _KBuffer = nullptr;
}

KBuffer::SPtr
K$KBufferString::GetBackingBuffer() const
{
    return _KBuffer;
}

K$KBufferString::K$KBufferString()
{
    Zero();
    _KBuffer = nullptr;
}

K$KBufferString::~K$KBufferString()
{
}

FAILABLE
K$KBufferString::K$KBufferString(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ K$KStringView const & ToCopy
    )
{
    ktl::StatusCode status = ktl::status::success;
    KBuffer::SPtr buffer;

    status = KBuffer::Create(
        ToCopy.LengthInBytes(),
        buffer,
        Allocator
        );

    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        SetConstructorStatus(status);
        return;
    }

    KMemCpySafe(buffer->GetBuffer(), buffer->QuerySize(), (void*) ToCopy, ToCopy.LengthInBytes());
    status = MapBackingBuffer(*buffer, ToCopy.Length());

    SetConstructorStatus(status);
}

K$KSharedBufferString::K$KSharedBufferString()
{
}

K$KSharedBufferString::~K$KSharedBufferString()
{
}

ktl::StatusCode
K$KSharedBufferString::Create(
    /* [out] */ K$KSharedBufferString::SPtr& SharedString,
    /* [in] */ KAllocator& Alloc,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    K$KSharedBufferString::SPtr sharedString;

    SharedString = nullptr;

    sharedString = _new(AllocationTag, Alloc) K$KSharedBufferString();
    if (! sharedString)
    {
        ktl::StatusCode status = ktl::status::insufficient_resources;
        KTraceOutOfMemory(0, status, NULL, 0, 0);
        return status;
    }

    SharedString = std::move(sharedString);
    return ktl::status::success;
}

FAILABLE
K$KSharedBufferString::K$KSharedBufferString(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ K$KStringView const & ToCopy
    )
    :
        K$KBufferString(Allocator, ToCopy)
{
}

ktl::StatusCode
K$KSharedBufferString::Create(
    /* [out] */ K$KSharedBufferString::SPtr& SharedString,
    /* [in] */ K$KStringView const & ToCopy,
    /* [in] */ KAllocator& Alloc,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    K$KSharedBufferString::SPtr sharedString;

    SharedString = nullptr;

    sharedString = _new(AllocationTag, Alloc) K$KSharedBufferString(Alloc, ToCopy);
    if (! sharedString)
    {
        ktl::StatusCode status = ktl::status::insufficient_resources;
        KTraceOutOfMemory(0, status, NULL, 0, 0);
        return status;
    }
    if (! ktl::status::succeeded(sharedString->Status()))
    {
        return sharedString->Status();
    }

    SharedString = std::move(sharedString);
    return ktl::status::success;
}


#undef K$KStringView 
#undef K$KDynString 
#undef K$KString 
#undef K$KBufferString
#undef K$KSharedBufferString
#undef K$CHAR 
#undef K$CHARSIZE 
#undef K$STRING
