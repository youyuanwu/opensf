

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
#define K$CHAR CHAR
#define K$CHARSIZE 1
#define K$LPCSTR LPCSTR
#define K$PCHAR PCHAR
#define K$STRING(s) s

#else
#define K$KStringView KStringView
#define K$KDynString KDynString
#define K$KString KString
#define K$KBufferString KBufferString
#define K$KSharedBufferString KSharedBufferString
#define K$CHAR WCHAR
#define K$CHARSIZE 2
#define K$LPCSTR LPCWSTR
#define K$PCHAR PWCHAR
#define K$STRING(s) L##s
#endif

const ULONG K$KStringView::MaxIso8601DateTime;
const ULONG K$KStringView::MaxIso8601Duration;
const ULONG K$KStringView::Max64BitNumString;
const ULONG K$KStringView::Max32BitNumString;
const ULONG K$KStringView::MaxBooleanString;
const ULONG K$KStringView::MaxGuidString;
const ULONG K$KStringView::GuidLengthInChars;
const ULONG K$KStringView::MaxStandardType; // Largest of the above for properly sized temp work buffers used for conversion
const ULONG K$KStringView::MaxLength;

//  KStringView::ToGUID
//
//
BOOLEAN
K$KStringView::ToGUID(
    __out GUID& Dest
    ) const
{
    if (IsNull() || _LenInChars != GuidLengthInChars) { return FALSE; }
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
VOID
K$KStringView::UnencodeEscapeChars()
{
    if (IsEmpty())
    {
        return;
    }

    ULONG  NewLength = _LenInChars;
    K$PCHAR Src = _Buffer;
    K$PCHAR Dest = _Buffer;
    K$PCHAR Last = _Buffer + _LenInChars;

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
        ULONG v1, v2;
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
BOOLEAN
K$KStringView::FromGUID(
    __in const GUID& Src,
    __in BOOLEAN DoAppend
    )
{
    if (!DoAppend) { Clear(); }
    if (_BufLenInChars - _LenInChars < GuidLengthInChars) { return FALSE; }
    auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(Src);
    std::copy(text.begin(), text.end(), _Buffer + _LenInChars);
    _LenInChars += GuidLengthInChars;
    return TRUE;
}


//
//  KStringView::ToULONGLONG
//
BOOLEAN
K$KStringView::ToULONGLONG(
    __out ULONGLONG& Destination
    ) const
{
    return ktl::detail::parse_integer(AsView(), Destination);
}


//
//  KStringView::FromLONGLONG
//
BOOLEAN
K$KStringView::FromLONGLONG(
    __in LONGLONG Src,
    __in BOOLEAN DoAppend
    )
{
    if (!DoAppend) { Clear(); }
    if (IsNull()) { return FALSE; }
    auto length = ktl::detail::format_integer(std::span(_Buffer, _BufLenInChars).subspan(_LenInChars), Src, 10);
    _LenInChars += length;
    return length != 0;
}


//
//  KStringView::ToLONGLONG
//
BOOLEAN
K$KStringView::ToLONGLONG(
    __out LONGLONG& Destination
    ) const
{
    return ktl::detail::parse_integer(AsView(), Destination);
}


//
//  KStringView::FromULONGLONG
//
BOOLEAN
K$KStringView::FromULONGLONG(
    __in ULONGLONG Src,
    __in BOOLEAN EncodeAsHex,
    __in BOOLEAN DoAppend
    )
{
    if (!DoAppend) { Clear(); }
    if (IsNull()) { return FALSE; }
    auto length = ktl::detail::format_integer(std::span(_Buffer, _BufLenInChars).subspan(_LenInChars),
        Src, EncodeAsHex ? 16 : 10, EncodeAsHex);
    _LenInChars += length;
    return length != 0;
}

//
//  KStringView::CompareNoCase
//
LONG
K$KStringView::CompareNoCase(
    __in K$KStringView const & Comparand
    ) const
{
    ULONG Temp;
    
    return(CompareNoCase(Comparand, Temp));
}

//
//  KStringView::CompareNoCase
//
LONG
K$KStringView::CompareNoCase(
    __in K$KStringView const & Comparand,
    __out ULONG& Index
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

    ULONG Max = _LenInChars > Comparand._LenInChars ? Comparand._LenInChars : _LenInChars;
    for (Index = 0; Index < Max; Index++)
    {
        K$CHAR c1 = CharToUpper(_Buffer[Index]);
        K$CHAR c2 = CharToUpper(Comparand._Buffer[Index]);
        LONG Diff = c1 - c2;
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
LONG
KStringView::CompareNoCaseAnsi(
    __in_ecount_opt(CharsToCompare) CHAR const * TestBuffer,
    __in ULONG CharsToCompare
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
    for (ULONG ix = 0; ix < CharsToCompare; ix++)
    {
        WCHAR c1 = CharToUpper(_Buffer[ix]);
        WCHAR c2 = CharToUpper(TestBuffer[ix]);
        LONG Diff = c1 - c2;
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




BOOLEAN K$KStringView::MatchUntil(const K$KStringView& delimiters, K$KStringView& result) const
{
    if (delimiters.IsNull() || IsEmpty()) { result.Zero(); return FALSE; }
    auto text = AsView();
    auto end = text.find_first_of(delimiters.AsView());
    result = *this;
    result.SetLength(static_cast<ULONG>(text.substr(0, end).size()));
    return TRUE;
}

BOOLEAN K$KStringView::MatchWhile(const K$KStringView& accepted, K$KStringView& result) const
{
    if (accepted.IsNull() || IsEmpty()) { result.Zero(); return FALSE; }
    auto text = AsView();
    auto end = text.find_first_not_of(accepted.AsView());
    result = *this;
    result.SetLength(static_cast<ULONG>(text.substr(0, end).size()));
    return TRUE;
}

BOOLEAN K$KStringView::FromSystemTimeToIso8601(LONGLONG time, BOOLEAN append)
try
{
    if (IsNull()) { return FALSE; }
    auto offset = append ? _LenInChars : 0;
    auto length = format_timestamp(std::span(_Buffer, _BufLenInChars).subspan(offset), time);
    if (!length) { return FALSE; }
    _LenInChars = static_cast<ULONG>(offset + length);
    return TRUE;
}
catch (const std::bad_alloc&) { return FALSE; }

BOOLEAN K$KStringView::ToDurationFromTime(LONGLONG time)
try
{
    if (IsNull()) { return FALSE; }
    auto length = format_duration(std::span(_Buffer, _BufLenInChars).subspan(_LenInChars), time);
    if (!length) { return FALSE; }
    _LenInChars += static_cast<ULONG>(length);
    SetNullTerminator();
    return TRUE;
}
catch (const std::bad_alloc&) { return FALSE; }

BOOLEAN K$KStringView::ToTimeFromDuration(LONGLONG& time) const
{
    return parse_duration(AsView(), time);
}

BOOLEAN
K$KStringView::Search(
    __in K$KStringView const & Target,
    __out ULONG& Pos,
    __in ULONG  StartPos
    ) const
{
    if (Target.IsEmpty()) { return FALSE; }
    auto index = AsView().find(Target.AsView(), StartPos);
    if (index == std::basic_string_view<K$CHAR>::npos) { return FALSE; }
    Pos = static_cast<ULONG>(index);
    return TRUE;
}

BOOLEAN
K$KStringView::RSearch(
    __in K$KStringView const& Target,
    __in ULONG& Pos,
    __in ULONG  LimitPos
    ) const
{
    if (Target.IsEmpty()) { return FALSE; }
    auto text = AsView();
    if (LimitPos < text.size()) { text = text.substr(0, LimitPos + 1); }
    auto index = text.rfind(Target.AsView());
    if (index == text.npos) { return FALSE; }
    Pos = static_cast<ULONG>(index);
    return TRUE;
}


BOOLEAN
K$KStringView::Replace(
    __in  K$KStringView const & Target,
    __in  K$KStringView const & Replacement,
    __out ULONG& ReplacementCount,
    __in  BOOLEAN ReplaceAll
    )
{
    ReplacementCount = 0;
    ULONG StartPos = 0;

    if (IsEmpty() || Target.Length() == 0)
    {
        return FALSE;
    }

    for (;;)
    {
        ULONG Locus;
        BOOLEAN Res = Search(Target, Locus, StartPos);
        if (!Res)
        {
            // We're done.  The target wasn't present.
            //
            return TRUE;
        }

        // If here, there is an occurrence. First determine if it will fit.
        //
        ULONG NetChange = Replacement.Length() - Target.Length();
        if (_LenInChars + NetChange > _BufLenInChars)
        {
            return FALSE;   // Won't fit.
        }

        // If here, we can do the replacement.
        //
        Res = Remove(Locus, Target.Length());
        if (!Res)
        {
            return FALSE;
        }
        if (Replacement.Length())
        {
            Res = Insert(Locus, Replacement);
            if (!Res)
            {
                return FALSE;
            }
        }
        if (ReplaceAll == FALSE)
        {
            break;
        }

        ReplacementCount++;
        StartPos = (Locus + Replacement.Length());
    }

    return TRUE;
}


//
// Shared strings retain KTL ownership; their writable storage belongs to KDynString.
K$KString::K$KString() : K$KDynString(GetThisAllocator()) {}
K$KString::~K$KString() = default;

NTSTATUS K$KString::Create(K$KString::SPtr& result, KAllocator& allocator, ULONG capacity)
{
    result = Create(allocator, capacity);
    return result ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
}

NTSTATUS K$KString::Create(K$KString::SPtr& result, KAllocator& allocator,
                          const K$KStringView& source, BOOLEAN terminate)
{
    auto copy = Create(allocator);
    if (!copy || (!source.IsNull() && !copy->CopyFrom(source, terminate)))
    {
        result = nullptr;
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    if (source.IsNull() && terminate) { result = nullptr; return STATUS_UNSUCCESSFUL; }
    result = std::move(copy);
    return STATUS_SUCCESS;
}

NTSTATUS K$KString::Create(K$KString::SPtr& result, KAllocator& allocator, K$LPCSTR text, BOOLEAN terminate)
{
    return Create(result, allocator, K$KStringView(text), terminate);
}

K$KString::SPtr K$KString::Create(KAllocator& allocator)
{
    return _new(KTL_TAG_BUFFERED_STRINGVIEW, allocator) K$KString;
}

K$KString::SPtr K$KString::Create(KAllocator& allocator, ULONG capacity)
{
    auto result = Create(allocator);
    if (!result || !result->Resize(capacity)) { return nullptr; }
    return result;
}

K$KString::SPtr K$KString::Clone(BOOLEAN terminate) const
{
    return Create(*this, GetThisAllocator(), terminate);
}

K$KString::SPtr K$KString::Create(K$LPCSTR text, KAllocator& allocator, BOOLEAN terminate)
{
    if (!text || !*text) { return nullptr; }
    return Create(K$KStringView(text), allocator, terminate);
}

K$KString::SPtr K$KString::Create(const K$KStringView& source, KAllocator& allocator, BOOLEAN terminate)
{
    if (source.IsNull()) { return nullptr; }
    K$KString::SPtr result;
    Create(result, allocator, source, terminate);
    return result;
}

#if !defined(K$AnsiStringTarget)
NTSTATUS KString::Create(KString::SPtr& result, KAllocator& allocator, const UNICODE_STRING& source, BOOLEAN terminate)
{
    return Create(result, allocator, KStringView(source), terminate);
}

KString::SPtr KString::Create(UNICODE_STRING& source, KAllocator& allocator, BOOLEAN terminate)
{
    if (!source.Length) { return nullptr; }
    return Create(KStringView(source), allocator, terminate);
}
#endif

NTSTATUS
K$KBufferString::MapBackingBuffer(
    __in KBuffer& Buffer,
    __in ULONG StringLengthInChars,
    __in ULONG ByteOffset,
    __in ULONG MaxStringLengthInChars
    )
{
    ULONG kBufferSize = Buffer.QuerySize();
    if (kBufferSize < ByteOffset)  //  Offset starts beyond end of buffer
    {
        return STATUS_INVALID_PARAMETER_3;
    }

    ULONG remainingBufferLengthInChars = (kBufferSize - ByteOffset) / K$CHARSIZE;
    ULONG bufferLengthInChars = __min(remainingBufferLengthInChars, MaxStringLengthInChars);
    if (bufferLengthInChars < StringLengthInChars)  //  String size is larger than allowed buffer region
    {
        return STATUS_INVALID_PARAMETER_2;
    }

    PVOID stringPtr = static_cast<PCHAR>(Buffer.GetBuffer()) + ByteOffset;

    _KBuffer = &Buffer;
    _Buffer = static_cast<K$PCHAR>(stringPtr);
    _BufLenInChars = bufferLengthInChars;
    _LenInChars = StringLengthInChars;

    return STATUS_SUCCESS;
}

VOID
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
    __in KAllocator& Allocator,
    __in K$KStringView const & ToCopy
    )
{
    NTSTATUS status = STATUS_SUCCESS;
    KBuffer::SPtr buffer;

    status = KBuffer::Create(
        ToCopy.LengthInBytes(),
        buffer,
        Allocator
        );

    if (! NT_SUCCESS(status))
    {
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        SetConstructorStatus(status);
        return;
    }

    KMemCpySafe(buffer->GetBuffer(), buffer->QuerySize(), (PVOID) ToCopy, ToCopy.LengthInBytes());
    status = MapBackingBuffer(*buffer, ToCopy.Length());

    SetConstructorStatus(status);
}

K$KSharedBufferString::K$KSharedBufferString()
{
}

K$KSharedBufferString::~K$KSharedBufferString()
{
}

NTSTATUS
K$KSharedBufferString::Create(
    __out K$KSharedBufferString::SPtr& SharedString,
    __in KAllocator& Alloc,
    __in ULONG AllocationTag
    )
{
    K$KSharedBufferString::SPtr sharedString;

    SharedString = nullptr;

    sharedString = _new(AllocationTag, Alloc) K$KSharedBufferString();
    if (! sharedString)
    {
        NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, NULL, 0, 0);
        return status;
    }

    SharedString = std::move(sharedString);
    return STATUS_SUCCESS;
}

FAILABLE
K$KSharedBufferString::K$KSharedBufferString(
    __in KAllocator& Allocator,
    __in K$KStringView const & ToCopy
    )
    :
        K$KBufferString(Allocator, ToCopy)
{
}

NTSTATUS
K$KSharedBufferString::Create(
    __out K$KSharedBufferString::SPtr& SharedString,
    __in K$KStringView const & ToCopy,
    __in KAllocator& Alloc,
    __in ULONG AllocationTag
    )
{
    K$KSharedBufferString::SPtr sharedString;

    SharedString = nullptr;

    sharedString = _new(AllocationTag, Alloc) K$KSharedBufferString(Alloc, ToCopy);
    if (! sharedString)
    {
        NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, NULL, 0, 0);
        return status;
    }
    if (! NT_SUCCESS(sharedString->Status()))
    {
        return sharedString->Status();
    }

    SharedString = std::move(sharedString);
    return STATUS_SUCCESS;
}


#undef K$KStringView 
#undef K$KDynString 
#undef K$KString 
#undef K$KBufferString
#undef K$KSharedBufferString
#undef K$CHAR 
#undef K$CHARSIZE 
#undef K$LPCSTR 
#undef K$PCHAR 
#undef K$STRING
