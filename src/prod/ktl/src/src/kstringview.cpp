/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kstringview.cpp

    Description:
      Kernel Tempate Library (KTL): KStringView - WCHAR types and Ansi types

      String manipulation & conversion utilities

    History:
      raymcc          27-Feb-2012         Initial version.

--*/

module;
#include "KtlNumber.h"
#include "KtlTime.h"
#include <KtlAbi.h>
#include <ktlcommon.h>

module opensf.ktl.text;
import std;

// The legacy trace macros require the full asynchronous context definition.
namespace ktl::detail
{
    extern "C++" void trace_out_of_memory(StatusCode status, const char* function, int line, const char* file);
}

namespace
{
    template<class Char>
    std::size_t format_timestamp(std::span<Char> output, std::int64_t time)
    {
        using namespace std::chrono;
        if (time < 0 || output.size() < KStringView::MaxIso8601DateTime) { return 0; }
        auto utc = ktl::time::epoch + ktl::time::ticks{time};
        auto day = floor<days>(utc);
        year_month_day date{day};
        hh_mm_ss clock{floor<seconds>(utc) - day};
        std::array<char, KStringView::MaxIso8601DateTime> text;
        auto end = std::format_to(text.begin(), "{}-{:02}-{:02}T{:02}:{:02}:{:02}Z",
            int(date.year()), unsigned(date.month()), unsigned(date.day()),
            clock.hours().count(), clock.minutes().count(), clock.seconds().count());
        std::copy(text.begin(), end, output.begin());
        return end - text.begin();
    }

    template<class Char>
    std::size_t format_duration(std::span<Char> output, std::int64_t time)
    {
        if (time < 0) { return 0; }
        std::chrono::hh_mm_ss clock{ktl::time::ticks{time}};
        std::array<char, KStringView::MaxIso8601Duration> text;
        auto end = std::format_to(text.begin(), "PT");
        if (auto hours = clock.hours().count()) { end = std::format_to(end, "{}H", hours); }
        if (auto minutes = clock.minutes().count()) { end = std::format_to(end, "{}M", minutes); }
        end = std::format_to(end, "{}", clock.seconds().count());
        if (auto fraction = clock.subseconds().count()) { end = std::format_to(end, ".{:07}", fraction); }
        *end++ = 'S';
        auto size = static_cast<std::size_t>(end - text.begin());
        if (size > output.size()) { return 0; }
        std::copy(text.begin(), end, output.begin());
        return size;
    }

    template<class Char>
    bool parse_duration(std::basic_string_view<Char> text, std::int64_t& result)
    {
        if (text.size() < 4 || text[0] != 'P' || text[1] != 'T') { return false; }
        text.remove_prefix(2);
        std::int64_t total = 0;
        constexpr std::int64_t second = ktl::time::ticks::period::den;
        auto number = [&](std::int64_t scale)
        {
            std::size_t n = 0;
            while (n < text.size() && text[n] >= '0' && text[n] <= '9') { ++n; }
            std::int64_t value;
            if (!n || !ktl::detail::parse_integer(text.substr(0, n), value) ||
                value > (std::numeric_limits<std::int64_t>::max() - total) / scale) { return false; }
            total += value * scale;
            text.remove_prefix(n);
            return true;
        };
        if (text.contains('H'))
        {
            if (!number(3600 * second) || !text.starts_with('H')) { return false; }
            text.remove_prefix(1);
        }
        if (text.contains('M'))
        {
            if (!number(60 * second) || !text.starts_with('M')) { return false; }
            text.remove_prefix(1);
        }
        if (!number(second)) { return false; }
        if (text.starts_with('.'))
        {
            text.remove_prefix(1);
            if (text.size() < 2) { return false; }
            std::int64_t factor = second / 10;
            while (text.size() > 1)
            {
                auto digit = text.front();
                if (digit < '0' || digit > '9') { return false; }
                auto ticks = (digit - '0') * factor;
                if (ticks > std::numeric_limits<std::int64_t>::max() - total) { return false; }
                total += ticks;
                factor /= 10;
                text.remove_prefix(1);
            }
        }
        if (text.size() != 1 || text.front() != 'S') { return false; }
        result = total;
        return true;
    }
}

//  KStringView::ToGUID
//
//
template <class TChar>
bool
KBasicStringView<TChar>::ToGUID(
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
template <class TChar>
void
KBasicStringView<TChar>::UnencodeEscapeChars()
{
    if (IsEmpty())
    {
        return;
    }

    std::uint32_t  NewLength = _LenInChars;
    TChar* Src = _Buffer;
    TChar* Dest = _Buffer;
    TChar* Last = _Buffer + _LenInChars;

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
        TChar digit1 = Src[1];
        TChar digit2 = Src[2];
        std::uint32_t v1, v2;
        if (!HexDigitToULONG(digit1, v1) || !HexDigitToULONG(digit2, v2))
        {
            break;
        }
        v1 *= 16;
        v2 += v1;
        TChar NewChar = (TChar) v2;
        *Dest++ = NewChar;
        Src += 3;
        NewLength -= 2;
    }

    _LenInChars = NewLength;
}

//  KStringView::FromGUID
//
//
template <class TChar>
bool
KBasicStringView<TChar>::FromGUID(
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
template <class TChar>
bool
KBasicStringView<TChar>::ToULONGLONG(
    /* [out] */ std::uint64_t& Destination
    ) const
{
    return ktl::detail::parse_integer(AsView(), Destination);
}


//
//  KStringView::FromLONGLONG
//
template <class TChar>
bool
KBasicStringView<TChar>::FromLONGLONG(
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
template <class TChar>
bool
KBasicStringView<TChar>::ToLONGLONG(
    /* [out] */ std::int64_t& Destination
    ) const
{
    return ktl::detail::parse_integer(AsView(), Destination);
}


//
//  KStringView::FromULONGLONG
//
template <class TChar>
bool
KBasicStringView<TChar>::FromULONGLONG(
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
template <class TChar>
std::int32_t
KBasicStringView<TChar>::CompareNoCase(
    /* [in] */ KBasicStringView<TChar> const & Comparand
    ) const
{
    std::uint32_t Temp;

    return(CompareNoCase(Comparand, Temp));
}

//
//  KStringView::CompareNoCase
//
template <class TChar>
std::int32_t
KBasicStringView<TChar>::CompareNoCase(
    /* [in] */ KBasicStringView<TChar> const & Comparand,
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
        TChar c1 = CharToUpper(_Buffer[Index]);
        TChar c2 = CharToUpper(Comparand._Buffer[Index]);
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

//
//  KStringView::CompareNoCaseAnsi
//
template <class TChar>
std::int32_t
KBasicStringView<TChar>::CompareNoCaseAnsi(
    /* [in][optional][size_is(CharsToCompare)] */ char const * TestBuffer,
    /* [in] */ std::uint32_t CharsToCompare
    ) const requires std::is_same_v<TChar, wchar_t>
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


template <class TChar>
bool KBasicStringView<TChar>::MatchUntil(/* [in] */ const KBasicStringView<TChar>& delimiters, /* [out] */ KBasicStringView<TChar>& result) const
{
    if (delimiters.IsNull() || IsEmpty()) { result.Zero(); return false; }
    auto text = AsView();
    auto end = text.find_first_of(delimiters.AsView());
    result = *this;
    result.SetLength(static_cast<std::uint32_t>(text.substr(0, end).size()));
    return true;
}

template <class TChar>
bool KBasicStringView<TChar>::MatchWhile(/* [in] */ const KBasicStringView<TChar>& accepted, /* [out] */ KBasicStringView<TChar>& result) const
{
    if (accepted.IsNull() || IsEmpty()) { result.Zero(); return false; }
    auto text = AsView();
    auto end = text.find_first_not_of(accepted.AsView());
    result = *this;
    result.SetLength(static_cast<std::uint32_t>(text.substr(0, end).size()));
    return true;
}

template <class TChar>
bool KBasicStringView<TChar>::FromSystemTimeToIso8601(std::int64_t time, bool append)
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

template <class TChar>
bool KBasicStringView<TChar>::ToDurationFromTime(std::int64_t time)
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

template <class TChar>
bool KBasicStringView<TChar>::ToTimeFromDuration(/* [out] */ std::int64_t& time) const
{
    return parse_duration(AsView(), time);
}

template <class TChar>
bool
KBasicStringView<TChar>::Search(
    /* [in] */ KBasicStringView<TChar> const & Target,
    /* [out] */ std::uint32_t& Pos,
    /* [in] */ std::uint32_t  StartPos
    ) const
{
    if (Target.IsEmpty()) { return false; }
    auto index = AsView().find(Target.AsView(), StartPos);
    if (index == std::basic_string_view<TChar>::npos) { return false; }
    Pos = static_cast<std::uint32_t>(index);
    return true;
}

template <class TChar>
bool
KBasicStringView<TChar>::RSearch(
    /* [in] */ KBasicStringView<TChar> const& Target,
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


template <class TChar>
bool
KBasicStringView<TChar>::Replace(
     /* [in] */ KBasicStringView<TChar> const & Target,
     /* [in] */ KBasicStringView<TChar> const & Replacement,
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
template <class TChar>
KBasicString<TChar>::KBasicString() : KBasicDynString<TChar>(this->GetThisAllocator()) {}
template <class TChar>
KBasicString<TChar>::~KBasicString() = default;

template <class TChar>
ktl::StatusCode KBasicString<TChar>::Create(SPtr& result, KAllocator& allocator, std::uint32_t capacity)
{
    result = Create(allocator, capacity);
    return result ? ktl::status::success : ktl::status::insufficient_resources;
}

template <class TChar>
ktl::StatusCode KBasicString<TChar>::Create(/* [out] */ SPtr& result, /* [in] */ KAllocator& allocator,
                          /* [in] */ const KBasicStringView<TChar>& source, /* [in] */ bool terminate)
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

template <class TChar>
ktl::StatusCode KBasicString<TChar>::Create(/* [out] */ SPtr& result, /* [in] */ KAllocator& allocator, /* [in] */ const TChar* text, /* [in] */ bool terminate)
{
    return Create(result, allocator, KBasicStringView<TChar>(text), terminate);
}

template <class TChar>
typename KBasicString<TChar>::SPtr KBasicString<TChar>::Create(/* [in] */ KAllocator& allocator)
{
    return new (KTL_TAG_BUFFERED_STRINGVIEW, allocator) KBasicString<TChar>;
}

template <class TChar>
typename KBasicString<TChar>::SPtr KBasicString<TChar>::Create(/* [in] */ KAllocator& allocator, /* [in] */ std::uint32_t capacity)
{
    auto result = Create(allocator);
    if (!result || !result->Resize(capacity)) { return nullptr; }
    return result;
}

template <class TChar>
typename KBasicString<TChar>::SPtr KBasicString<TChar>::Clone(/* [in] */ bool terminate) const
{
    return Create(*this, this->GetThisAllocator(), terminate);
}

template <class TChar>
typename KBasicString<TChar>::SPtr KBasicString<TChar>::Create(const TChar* text, KAllocator& allocator, bool terminate)
{
    if (!text || !*text) { return nullptr; }
    return Create(KBasicStringView<TChar>(text), allocator, terminate);
}

template <class TChar>
typename KBasicString<TChar>::SPtr KBasicString<TChar>::Create(const KBasicStringView<TChar>& source, KAllocator& allocator, bool terminate)
{
    if (source.IsNull()) { return nullptr; }
    SPtr result;
    Create(result, allocator, source, terminate);
    return result;
}

template <class TChar>
ktl::StatusCode KBasicString<TChar>::Create(/* [out] */ SPtr& result, /* [in] */ KAllocator& allocator, /* [in] */ const opensf::utf16::counted_string& source, /* [in] */ bool terminate) requires std::is_same_v<TChar, wchar_t>
{
    return Create(result, allocator, KBasicStringView<TChar>(source), terminate);
}

template <class TChar>
typename KBasicString<TChar>::SPtr KBasicString<TChar>::Create(opensf::utf16::counted_string& source, KAllocator& allocator, bool terminate) requires std::is_same_v<TChar, wchar_t>
{
    if (!source.Length) { return nullptr; }
    return Create(KBasicStringView<TChar>(source), allocator, terminate);
}

template <class TChar>
ktl::StatusCode
KBasicBufferString<TChar>::MapBackingBuffer(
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

    std::uint32_t remainingBufferLengthInChars = (kBufferSize - ByteOffset) / sizeof(TChar);
    std::uint32_t bufferLengthInChars = std::min(remainingBufferLengthInChars, MaxStringLengthInChars);
    if (bufferLengthInChars < StringLengthInChars)  //  String size is larger than allowed buffer region
    {
        return ktl::status::invalid_parameter_2;
    }

    void* stringPtr = static_cast<char*>(Buffer.GetBuffer()) + ByteOffset;

    _KBuffer = &Buffer;
    this->_Buffer = static_cast<TChar*>(stringPtr);
    this->_BufLenInChars = bufferLengthInChars;
    this->_LenInChars = StringLengthInChars;

    return ktl::status::success;
}

template <class TChar>
void
KBasicBufferString<TChar>::UnMapBackingBuffer()
{
    this->Zero();
    _KBuffer = nullptr;
}

template <class TChar>
KBuffer::SPtr
KBasicBufferString<TChar>::GetBackingBuffer() const
{
    return _KBuffer;
}

template <class TChar>
KBasicBufferString<TChar>::KBasicBufferString()
{
    this->Zero();
    _KBuffer = nullptr;
}

template <class TChar>
KBasicBufferString<TChar>::~KBasicBufferString()
{
}

template <class TChar>
KBasicBufferString<TChar>::KBasicBufferString(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ KBasicStringView<TChar> const & ToCopy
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
        ktl::detail::trace_out_of_memory(status, __FUNCTION__, __LINE__, __FILE__);
        this->SetConstructorStatus(status);
        return;
    }

    KMemCpySafe(buffer->GetBuffer(), buffer->QuerySize(), (void*) ToCopy, ToCopy.LengthInBytes());
    status = MapBackingBuffer(*buffer, ToCopy.Length());

    this->SetConstructorStatus(status);
}

template <class TChar>
KBasicSharedBufferString<TChar>::KBasicSharedBufferString()
{
}

template <class TChar>
KBasicSharedBufferString<TChar>::~KBasicSharedBufferString()
{
}

template <class TChar>
ktl::StatusCode
KBasicSharedBufferString<TChar>::Create(
    /* [out] */ SPtr& SharedString,
    /* [in] */ KAllocator& Alloc,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    SPtr sharedString;

    SharedString = nullptr;

    sharedString = new (AllocationTag, Alloc) KBasicSharedBufferString<TChar>();
    if (! sharedString)
    {
        ktl::StatusCode status = ktl::status::insufficient_resources;
        ktl::detail::trace_out_of_memory(status, __FUNCTION__, __LINE__, __FILE__);
        return status;
    }

    SharedString = std::move(sharedString);
    return ktl::status::success;
}

template <class TChar>
KBasicSharedBufferString<TChar>::KBasicSharedBufferString(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ KBasicStringView<TChar> const & ToCopy
    )
    :
        KBasicBufferString<TChar>(Allocator, ToCopy)
{
}

template <class TChar>
ktl::StatusCode
KBasicSharedBufferString<TChar>::Create(
    /* [out] */ SPtr& SharedString,
    /* [in] */ KBasicStringView<TChar> const & ToCopy,
    /* [in] */ KAllocator& Alloc,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    SPtr sharedString;

    SharedString = nullptr;

    sharedString = new (AllocationTag, Alloc) KBasicSharedBufferString<TChar>(Alloc, ToCopy);
    if (! sharedString)
    {
        ktl::StatusCode status = ktl::status::insufficient_resources;
        ktl::detail::trace_out_of_memory(status, __FUNCTION__, __LINE__, __FILE__);
        return status;
    }
    if (! ktl::status::succeeded(sharedString->Status()))
    {
        return sharedString->Status();
    }

    SharedString = std::move(sharedString);
    return ktl::status::success;
}


template class KBasicStringView<char>;
template class KBasicStringView<wchar_t>;
template class KBasicString<char>;
template class KBasicString<wchar_t>;
template class KBasicBufferString<char>;
template class KBasicBufferString<wchar_t>;
template class KBasicSharedBufferString<char>;
template class KBasicSharedBufferString<wchar_t>;
