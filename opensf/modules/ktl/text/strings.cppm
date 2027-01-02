// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

module;
// Textual <string> or <mutex> here hides MSVC STL stream or chrono operators
// in importers. Get the UTF types from the module instead.
#include <cstdint>

export module opensf.ktl.text:strings;
import std;
import opensf.ktl.utf;
import opensf.ktl.buffers;

// Views count code units, not bytes. Their buffers need not be null-terminated.
export {
template <class TChar>
class KBasicStringView
{
    static_assert(std::is_same_v<TChar, char> || std::is_same_v<TChar, wchar_t>);

public:
    static constexpr std::uint32_t MaxIso8601DateTime = 24;
    static constexpr std::uint32_t MaxIso8601Duration = 64;
    static constexpr std::uint32_t Max64BitNumString  = 24;
    static constexpr std::uint32_t Max32BitNumString  = 12;
    static constexpr std::uint32_t MaxBooleanString   =  8;
    static constexpr std::uint32_t MaxGuidString      = 40;
    static constexpr std::uint32_t GuidLengthInChars  = 38;
    static constexpr std::uint32_t MaxStandardType    = 64; // Largest of the above for properly sized temp work buffers used for conversion
    static constexpr std::uint32_t MaxLength          = INT32_MAX;


    // KStringView
    //
    // Default constructor.  Sets the internal fields to zero/null.
    //
    KBasicStringView()
    {
        Zero();
    }

    // KStringView
    //
    // Constructor which takes a supplied buffer. The null terminator
    // is not required and it is legal to exclude or include it in the length.
    //
    // Parameters:
    //      Buffer               Points to the WCHAR array. This may be null.
    //      BufLenInChars        The size of the character array in characters (not bytes).
    //      StringLengthInChars  Number of characters in the string.
    //
    // If the string length is not known, the default value of the 3rd parameter
    // can be left at zero, or explicitly set to zero.
    //
    // A subsequent call to MeasureThis() will scan for the NULL and establish the
    // string length.
    //
    KBasicStringView(
        /* [in][size_is(BufLenChars)] */ TChar* Buffer,
        /* [in] */ std::uint32_t   BufLenChars,
        /* [in] */ std::uint32_t   StringLengthInChars = 0
        )
    {
        ktl::Invariant(StringLengthInChars <= MaxLength, "StringLengthInChars <= MaxLength");
        ktl::Invariant(BufLenChars <= MaxLength, "BufLenChars <= MaxLength");

        _Buffer = Buffer;
        _BufLenInChars = BufLenChars;
        _LenInChars = StringLengthInChars;
    }

    //  KStringView
    //
    //  This overload is intended primarily for compile-time string constants (quoted strings).
    //  If not null, this will measure the string at construct-time, assuming there is a
    //  null terminator.
    //
    //  Typical use
    //              KStringView Sample(L"Quoted String");
    //
    //  Note that this will set the buffer length to one larger than the string length.
    //
    //  Parameters:
    //      ConstStr        May be null.  If not null, there MUST be a NULL terminator for the string.
    //                      The null terminator will be included in the computed buffer length.
    //
    KBasicStringView(
        /* [in][string] */ const TChar* ConstStr
        )
    {
        Zero();
        _Buffer = const_cast<TChar*>(ConstStr);
        if (_Buffer)
        {
            _BufLenInChars = MaxLength;
            ktl::Invariant(MeasureThis(), "MeasureThis()");
            _BufLenInChars = _LenInChars + 1;
        }
    }

    // KStringView
    //
    // The descriptor counts bytes; KStringView counts UTF-16 code units.
    //
    KBasicStringView(
        /* [in] */ const opensf::utf16::counted_string& Src
        ) requires std::is_same_v<TChar, wchar_t>
    {
        Zero();
        if (Src.Buffer)
        {
            _LenInChars = Src.Length / sizeof(TChar);
            _BufLenInChars = Src.MaximumLength / sizeof(TChar);
            _Buffer = Src.Buffer;
            ktl::DebugAssert([&] { return _BufLenInChars <= MaxLength; });
        }
    }

    // Copy constructor
    //
    // Copies the fields of the referenced KStringView, but does not make a copy of the string.
    //
    KBasicStringView(
        /* [in] */ KBasicStringView const & Src
        )
    {
        Zero();
        *this = Src;
    }


    // Copy constructor with offset
    //
    // Constructs a new string based on an offset into the source. Used
    // for building a view of the right-hand side of the string, such as when tokenizing.
    //
    // Parameters:
    //      Src         The source string
    //      Offset      How far into the string to construct the new view
    //
    KBasicStringView(
        /* [in] */ KBasicStringView const & Src,
        /* [in] */ std::uint32_t Offset
        )
    {
        Zero();
        *this = Src;
        ResetOrigin(Offset);
    }


    //  operator =
    //
    //  This copies a referece to the string and does not allocate memory or make a literal
    //  copy of the string.
    //
    KBasicStringView& operator=(
        /* [in] */ KBasicStringView const & Src
        )
    {
        _Buffer = Src._Buffer;
        _LenInChars = Src._LenInChars;
        _BufLenInChars = Src._BufLenInChars;
        return *this;
    }


    // Destructor
    //
    // Does not deallocate the memory.
    //
   ~KBasicStringView()
    {
        Zero();
    }


    // Set
    //
    // Used to set all the values.  This is used primarily for _out parameters acting as return values.
    //
    void
    Set(
        /* [in] */ TChar* Address,
        /* [in] */ std::uint32_t   LengthChars,
        /* [in] */ std::uint32_t   BufLengthChars
        )
    {
        ktl::Invariant(LengthChars <= MaxLength, "LengthChars <= MaxLength");
        ktl::Invariant(BufLengthChars <= MaxLength, "BufLengthChars <= MaxLength");

        _Buffer = Address;
        _LenInChars = LengthChars;
        _BufLenInChars = BufLengthChars;
    }

    // Length
    //
    // Returns the length of the string in code units.
    //
    std::uint32_t
    Length() const
    {
        return _LenInChars;
    }


    // LengthInBytes
    //
    // Returns the length of the string in bytes (char * sizeof(TChar))
    //
    std::uint32_t
    LengthInBytes() const
    {
        return _LenInChars * sizeof(TChar);
    }

    // Clear
    //
    // Sets string length to zero.
    //
    void
    Clear()
    {
        _LenInChars = 0;
    }

    // CopyFrom
    //
    // Copies from the specified source to the buffer pointed to by 'this'.
    // This is distinct from the constructor, which merely takes a reference
    // to the source string.
    //
    // Parameters:
    //      Src                 Source string view; must not be an empty string.
    //      SetNull             If TRUE, the null terminator will be set as part of the copy,
    //                          (whether or not the source has one) provided
    //                          the buffer size is large enough.
    //
    // BOOLEAN
    //      TRUE on success
    //      FALSE if there was insufficient buffers space in the current string to receive the buffer,
    //      set the null, or the source string was empty.
    //
    bool
    CopyFrom(
        /* [in] */ KBasicStringView const & Src,
        /* [in] */ bool SetNull = false
        )
    {
        if (IsNull() || Src.IsNull() || (Src._LenInChars > _BufLenInChars))
        {
            return false;
        }
        else
        {
            _LenInChars = Src._LenInChars;
        }

        KMemCpySafe(_Buffer, _BufLenInChars*sizeof(TChar), Src._Buffer, Src._LenInChars*sizeof(TChar));

        if (SetNull)
        {
            return SetNullTerminator();
        }
        return true;
    }

    // CopyFromAnsi
    //
    // Copies to the current buffer from an ANSI source buffer, converting to UNICODE (en-us) in the process.
    //
    // This does not convert foreign code pages.
    //
    // Parameters:
    //      Source          An ANSI character buffer/string.
    //      CharsToCopy     Number of characters to copy.
    //
    // Return value:
    //
    //  TRUE on success, FALSE if the current KStringView does not have sufficient buffer space
    //  to receive the string.
    //
    bool
    CopyFromAnsi(
        /* [in][optional][size_is(CharsToCopy)] */ char const * Source,
        /* [in] */ std::uint32_t CharsToCopy
        ) requires std::is_same_v<TChar, wchar_t>
    {
        if (_BufLenInChars < CharsToCopy)
        {
            return false;
        }
        if (Source == nullptr || CharsToCopy == 0)
        {
            _LenInChars = 0;
            return true;
        }
        std::uint32_t Ix = 0;
        _LenInChars = CharsToCopy;
        while (CharsToCopy--)
        {
            _Buffer[Ix] = wchar_t(Source[Ix]);
            Ix++;
        }

        return true;
    }

    // CopyToAnsi
    //
    // Copies to the current buffer to an ANSI buffer, converting from UNICODE to ANSI (en-us) in the process.
    //
    // This does not convert foreign code pages.
    //
    // Parameters:
    //      Dest            An ANSI character buffer.
    //      CharsToCopy     Number of characters to copy.
    //
    // Return value:
    //
    //  TRUE on success, FALSE if the current KStringView does not have sufficient buffer space
    //  to receive the string.
    //
    bool
    CopyToAnsi(
        /* [out][optional][size_is(CharsToCopy)] */ char* Dest,
        /* [in] */ std::uint32_t CharsToCopy
        ) const requires std::is_same_v<TChar, wchar_t>
    {
        if (IsEmpty() || Dest == nullptr || CharsToCopy == 0)
        {
            return false;
        }
        std::uint32_t Ix = 0;
        while (CharsToCopy--)
        {
            Dest[Ix] = (char) _Buffer[Ix];
            Ix++;
        }

        return true;
    }


    //
    //  AddressOf
    //
    //  This is a parsing helper. It returns a KStringView
    //  whose buffer address is set to the specified offset into the
    //  current string's buffer.
    //
    //  This is distinct from the copy constructor overload in that
    //  it does not modify the length or buffer size.
    //
    //  This is intended for making one KStringView over the current string and
    //  for use with IncLen().
    //
    //  Parameters:
    //      Offset          The offset into the current string.
    //
    //  Return value:
    //      A new KStringView which is either Empty/Null or whose
    //      buffer is set to the specified offset in the current string,
    //      but whose length and buffer length are still zero.
    //
    KBasicStringView
    AddressOf(
        /* [in] */ std::uint32_t Offset
        ) const
    {
        KBasicStringView Ret;
        if (Offset < _BufLenInChars)
        {
            Ret._Buffer = &_Buffer[Offset];
        }
        return Ret;
    }

    // IncLen
    //
    // Parser helper.
    //
    // Increments the length & buffer length of the current string.
    //
    // A parsing helper intended for supervised use of one KStringView
    // over the top of another.  This simply increments the length
    // and buffer length, and assumes the _Buffer address is correct.
    //
    // This is used in combination with AddressOf.
    // This must be carefully used as there is no error checking.
    //
    void
    IncLen()
    {
        _BufLenInChars++;
        _LenInChars++;
    }

    void
    IncLen(
        /* [in] */ std::uint32_t Total
        )
    {
        while (Total--)
        {
            IncLen();
        }
    }

    // SkipBOM
    //
    // Adjusts the current string to begin past the BOM, if it is present.  The starting
    // address of the string, the length, and buffer size are all adjusted accordingly.
    //
    // Return value:
    //      Return TRUE if a BOM was detected and skipped, FALSE if not.
    //
    bool
    SkipBOM() requires std::is_same_v<TChar, wchar_t>
    {
        if (IsNull() || _LenInChars == 0)
        {
            return false;
        }
        if (_Buffer[0] == 0xFEFF)
        {
            ConsumeChar();
        }
        return true;
    }

    // HasBOM
    //
    // Returns TRUE if the current KStringView begins with a BOM.
    //
    bool
    HasBOM() const requires std::is_same_v<TChar, wchar_t>
    {
        if (IsNull() || _LenInChars == 0)
        {
            return false;
        }
        if (_Buffer[0] == 0xFEFF)
        {
            return true;
        }
        return false;
    }

    // EnsureBOM
    //
    // Ensures that the first character is a BOM.  This will
    // test for the existence of a BOM and if it is not present
    // will set or insert it without ovewriting any existing
    // string data.
    //
    // Returns:
    //   TRUE if a BOM is verified as being present before returning.
    //   FALSE if there was insufficient room to add a BOM.
    //
    bool
    EnsureBOM() requires std::is_same_v<TChar, wchar_t>
    {
        if (HasBOM())
        {
            return true;
        }

        // Return FALSE is there is no place to put a BOM.
        //
        if (IsNull() || _BufLenInChars == 0 || _LenInChars == _BufLenInChars)
        {
            return false;
        }

        return PrependChar(wchar_t(0xFEFF));
    }


    // SetNullTerminator
    //
    // Sets a null terminator on the current string, if there is sufficient space.
    //
    // Return values:
    //      TRUE    If there is room and the null terminator was set.
    //      FALSE   If the buffer was too small or null.
    //
    bool
    SetNullTerminator()
    {
        if (IsNull() || FreeSpace() == 0)
        {
            return false;
        }
        _Buffer[_LenInChars] = 0;
        return true;
    }


    // IsNullTerminated
    //
    // Returns TRUE if the string is null terminated (there is a null char within the buffer
    // after the end of the string), FALSE if not.
    //
    bool
    IsNullTerminated() const
    {
        if (IsNull() || _BufLenInChars == 0 || _BufLenInChars == _LenInChars || _Buffer[_LenInChars] != 0)
        {
            return false;
        }
        return true;
    }

    //
    //  AppendChar
    //
    //  Appends a character to the end of the string.
    //
    //  Parameters:
    //      Char            The character to append.
    //
    //  Returns TRUE on success, FALSE if there was insufficient space to append the character.
    //
    //
    bool
    AppendChar(
        /* [in] */ TChar Char
        )
    {
        if (IsNull() || _LenInChars == _BufLenInChars)
        {
            return false;
        }
        ktl::DebugAssert([&] { return _BufLenInChars > 0; });
        _Buffer[_LenInChars++] = Char;
        return true;
    }


    // PrependChar
    //
    // Prepends a character onto the string, if there is sufficient space.
    //
    // Parameter:
    //      Char        The character to prepend.
    //
    // Returns TRUE on success, FALSE if there was insufficient buffer space.
    //
    bool
    PrependChar(
        /* [in] */ TChar Char
        )
    {
        if (IsNull() || _LenInChars == _BufLenInChars)
        {
            return false;
        }
        ktl::DebugAssert([&] { return _BufLenInChars > 0; });
        std::memmove(&_Buffer[1], &_Buffer[0], _LenInChars*sizeof(TChar));
        _Buffer[0] = Char;
        _LenInChars++;
        return true;
    }

    // Prepend
    //
    // Prepends the specified string to the current string
    //
    bool
    Prepend(
        /* [in] */ KBasicStringView const & Src
        )
    {
        if (Src.IsEmpty())
        {
            return true;
        }
        if (IsNull() || _LenInChars == _BufLenInChars)
        {
            return false;
        }

        std::uint32_t RequiredSize = Src._LenInChars + _LenInChars;
        if (_BufLenInChars < RequiredSize)
        {
            return false;
        }

        std::memmove(&_Buffer[Src._LenInChars], &_Buffer[0], _LenInChars*sizeof(TChar));
        std::memmove(&_Buffer[0], &Src._Buffer[0], Src._LenInChars*sizeof(TChar));

        _LenInChars += Src._LenInChars;

        return true;
    }

    std::basic_string_view<TChar> AsView() const
    {
        if (IsEmpty()) { return {}; }
        return {_Buffer, _LenInChars};
    }

    // operator const TChar*
    //
    //
    operator const TChar*() const
    {
        return _Buffer;
    }

    // operator TChar*
    //
    //
    operator TChar*() const
    {
        return _Buffer;
    }


    // operator PVOID
    //
    operator void*() const
    {
        return _Buffer;
    }


    bool
    IsUNICODE_STRINGCompatible() const requires std::is_same_v<TChar, wchar_t>
    {
        return _LenInChars <= opensf::utf16::max_counted_units &&
               _BufLenInChars <= opensf::utf16::max_counted_units;
    }

    // Borrow the buffer only when both byte counts fit the descriptor.
    opensf::utf16::counted_string
    ToUNICODE_STRING() const requires std::is_same_v<TChar, wchar_t>
    {
        if (!IsUNICODE_STRINGCompatible()) { return {}; }
        return {static_cast<std::uint16_t>(_LenInChars * sizeof(TChar)),
                static_cast<std::uint16_t>(_BufLenInChars * sizeof(TChar)), _Buffer};
    }

    // IsNull
    //
    // Returns TRUE if there is no internal buffer mapped.
    //
    //
    bool
    IsNull() const
    {
        return _Buffer == nullptr;
    }

    // IsEmpty
    //
    // Returns null if there is no internal buffer or
    // if there is a buffer but the string length is zero.
    //
    bool
    IsEmpty() const
    {
        if (_Buffer == nullptr || _LenInChars == 0)
        {
            return true;
        }
        return false;
    }

    // FreeSpace
    //
    // Returns the amount of unused characters left in the buffer.
    //
    std::uint32_t
    FreeSpace() const
    {
        ktl::DebugAssert([&] { return _BufLenInChars >= _LenInChars; });
        return _BufLenInChars - _LenInChars;
    }


    // operator[]
    //
    // Parser helper accessor.
    //
    // Parameters:
    //      Offset          Offset into the string for which to return the WCHAR.
    //
    // Returns 0 if out of range.  This is used to normalize loop-based testing
    // for at-end-of-string conditions.
    //
    //
    TChar
    operator[](/* [in] */ std::uint32_t Offset) const
    {
        if (IsEmpty() || Offset >= _LenInChars)
        {
            return 0;
        }
        return _Buffer[Offset];
    }


    //  Find
    //
    //  Scans the current string for the target character.
    //
    //  Parameters:
    //      Target          The character we are trying to find.
    //      Pos             The offset at which the target was found, if it was found.
    //
    //  Return value:
    //      TRUE            If the character was found
    //      FALSE           If the character was not found.
    //
    //
    bool
    Find(
        /* [in] */ TChar  Target,
        /* [out] */ std::uint32_t& Pos
        ) const
    {
        auto index = AsView().find(Target);
        if (index == std::basic_string_view<TChar>::npos) { return false; }
        Pos = static_cast<std::uint32_t>(index);
        return true;
    }


    //  Find Reverse
    //
    //  Scans the current string for the target character.
    //
    //  Parameters:
    //      Target          The character we are trying to find.
    //      Pos             The offset at which the target was found, if it was found.
    //
    //  Return value:
    //      TRUE            If the character was found
    //      FALSE           If the character was not found.
    //
    //
    bool
    RFind(
        /* [in] */ TChar  Target,
        /* [in] */ std::uint32_t& Pos
        ) const
    {
        auto index = AsView().rfind(Target);
        if (index == std::basic_string_view<TChar>::npos) { return false; }
        Pos = static_cast<std::uint32_t>(index);
        return true;
    }


    // Search
    //
    // Search for the first occurrence of a substring within a string.
    //
    // Parameters:
    //  Target      The string to search for
    //  Pos         Receive the offset at which the string was found, if TRUE is returned.
    //  StartPos    The offset at which to start the search.  Default to zero.
    //
    // Return value:
    //      TRUE if the string was found.
    //
    bool
    Search(
        /* [in] */ KBasicStringView const & Target,
        /* [out] */ std::uint32_t& Pos,
        /* [in] */ std::uint32_t  StartPos = 0
        ) const;

    // Search Reverse
    //
    // Search for the last occurrence of a substring within a string.
    //
    // Parameters:
    //  Target      The string to search for
    //  Pos         Receive the offset at which the string was found, if TRUE is returned.
    //  LimitPos    The offset at which to include the search.  Default to entire string.
    //
    // Return value:
    //      TRUE if the string was found.
    //
    bool
    RSearch(
        /* [in] */ KBasicStringView const& Target,
        /* [out] */ std::uint32_t& Pos,
        /* [in] */ std::uint32_t  LimitPos = UINT32_MAX
        ) const;

    // Replace
    //
    // Replaces the target string with the replacement string.
    //
    // Parameters:
    //      Target          The string to search for.
    //      Replacement     The string which replaces the target.
    //                      This may be empty/null, which means
    //                      that the target is simply removed.
    //
    //      ReplacmentCount Number of occurrences that were replaced.
    //
    //
    //      ReplaceAll      If TRUE, all occurrences of Target are
    //                      replaced.  If FALSE, only the first
    //                      occurrence is replaced.
    //
    //  Return value:
    //      TRUE on successful processing, even if no replacements
    //      have occurred.
    //
    //      FALSE occurs if the target string is NULL, the current
    //      string is null, or insufficient memory was present
    //      to accommodate replacement. All of these are basic failures.
    //
    //  Note: In FALSE is returned, the buffer will remain coherent.
    //        Not all replacements may have been made, but no fragmented subset
    //        replacements will occur which might garble the buffer.
    //
    bool
    Replace(
         /* [in] */ KBasicStringView const & Target,
         /* [in] */ KBasicStringView const & Replacement,
        /* [out] */ std::uint32_t& ReplacementCount,
         /* [in] */ bool ReplaceAll = true
        );


    // ReplaceChar
    //
    // Replaces the character at the specified index.  Only fails
    // if the index is not valid, so TRUE/FALSE is an adequate
    // return value.
    //
    // Parameters:
    //      Offset          Which character to replace.
    //      Char            The new value
    //
    // Return value:
    //      TRUE on success, FALSE on offset error.
    //
    bool
    ReplaceChar(
        /* [in] */ std::uint32_t Index,
        /* [in] */ TChar Char
        )
    {
        if (IsEmpty() || Index >= _LenInChars)
        {
            return false;
        }
        _Buffer[Index] = Char;
        return true;
    }

    //  Concat
    //
    //  Concatenates the supplied string onto the current string.
    //
    //  Parameters:
    //      Src     The string to be concatenated. May be null/empty, which still results
    //              in success with no change to the current string.
    //
    //  Return value:
    //      FALSE   Fails, only if there is insufficient buffer.
    //      TRUE    In all other cases, including if the Src is empty.
    //
    //
    //  Sample:
    //          KStringView x = ...;
    //          x.Concat(KStringView(L"Suffix"));
    //
    bool
    Concat(
        /* [in] */ KBasicStringView const & Src
        )
    {
        if (Src._LenInChars + _LenInChars > _BufLenInChars)
        {
            return false;
        }
        KMemCpySafe(&_Buffer[_LenInChars], (_BufLenInChars - _LenInChars) * sizeof(TChar), Src._Buffer, Src._LenInChars*sizeof(TChar));
        _LenInChars += Src._LenInChars;

        return true;
    }

    // Concat (overload)
    //
    // Concatenates a null-terminated string.
    // If there is insufficient buffer space, a partial copy can occur.
    //
    // Returns TRUE if the source string is zero length or null, as this is
    // considered 'successful' concatenation of nothing. Returns FALSE
    // only on insufficient buffer space to receive the string.
    //
    bool
    Concat(
        /* [in] */ const TChar* Str
        )
    {
        if (!Str)
        {
            return true;
        }
        if (IsNull())
        {
            return false;
        }
        auto Tracer = Str;
        while (*Tracer)
        {
            if (FreeSpace() == 0)
            {
                return false;
            }
            if (!AppendChar(*Tracer))
            {
                return false;
            }
            Tracer++;
        }
        return true;
    }

    //  ConcatAnsi
    //
    //  Concatenates the supplied ANSI string onto the current string. This only
    //  works with the en-us code page within the ASCII subset.
    //
    //  In this case, NULL is considered a character to concatenate.
    //
    //  Parameters:
    //      Source         The character string sequence to be concatenated.
    //      CharsToConcat  Number of characters to concatenate.
    //
    //  Return value:
    //      FALSE   Fails, only if there is insufficient buffer.
    //      TRUE    In all other cases, including if the Src is empty.
    //
    //
    bool
    ConcatAnsi(
        /* [in][optional][size_is(CharsToConcat)] */ char const * Source,
        /* [in] */ std::uint32_t CharsToConcat
        ) requires std::is_same_v<TChar, wchar_t>
    {
        if (!Source)
        {
            return true;
        }

        char const * Tracer = Source;
        while (CharsToConcat--)
        {
            if (FreeSpace() == 0)
            {
                return false;
            }
            if (! AppendChar((wchar_t) *Tracer))
            {
                return false;
            }
            Tracer++;
        }
        return true;
    }


    // Concat (overload)
    //
    //
    bool
    Concat(
        /* [in] */ TChar c
        )
    {
        return AppendChar(c);
    }


    // PeekFirst
    //
    // Returns the first character of the current string, or 0/NULL if there
    // are no characters left or the string is null.
    //
    TChar
    PeekFirst() const
    {
        if (_LenInChars == 0)
        {
            return 0;
        }
        ktl::DebugAssert([&] { return static_cast<bool>(_Buffer); });
        return _Buffer[0];
    }

    // PeekN
    //
    // Peeks the Nth character.  Returns NULL if attempt to peek past end.
    // This is used as a parser helper and its non-assert behavior on past-end conditions is required.
    //
    TChar
    PeekN(
        /* [in] */ std::uint32_t Pos
        ) const
    {
        if (Pos >= _LenInChars)
        {
            return 0;
        }
        ktl::DebugAssert([&] { return static_cast<bool>(_Buffer); });
        return _Buffer[Pos];
    }


    // PeekLast
    //
    // Returns the last character of the current string, or 0/NULL if the string
    // is empty or null.
    //
    TChar
    PeekLast() const
    {
        if (_LenInChars == 0)
        {
            return 0;
        }
        ktl::DebugAssert([&] { return static_cast<bool>(_Buffer); });
        return _Buffer[_LenInChars-1];
    }


    // TruncateLast
    //
    // Truncates the string by one character, if possible.  Returns TRUE
    // if a character was truncated, FALSE if the string was already zero length or null.
    //
    bool
    TruncateLast()
    {
        if (_LenInChars == 0)
        {
            return false;
        }
        _LenInChars--;
        return true;
    }


    // ConsumeChar
    //
    // Move the origin of the string forward by one character, thus consuming it.
    // The character is not modified; the origin of the current StringView is simply
    // incremented.
    //
    // Returns TRUE if successful, including consuming the last character, or
    // FALSE if the string is already empty/null.
    //
    bool
    ConsumeChar()
    {
        if (IsEmpty())
        {
            return false;
        }
        _Buffer++;
        _LenInChars--;
        _BufLenInChars--;
        return true;
    }


    // ConsumeChars
    //
    // Consumes the specified number of characters.
    //
    bool
    ConsumeChars(
        /* [in] */ std::uint32_t Total
        )
    {
        while (Total--)
        {
            if (ConsumeChar() == false)
                return false;
        }
        return true;
    }

    // MatchUntil
    //
    // Begins matching all characters starting at the beginning of the string
    // until one of the characters in the terminator set is encountered or until
    // the end of the string was reached.
    //
    // Parameters:
    //      TerminatorSet       A set of characters which can be terminators.
    //      ResultString        Receives the newly detected string, if a match occurred.
    //                          This is a view over the string represented by *this
    //                          and is thus not null-terminatead.
    //
    // Returns:
    //      TRUE if a non-zero match occurred
    //      FALSE if no match occurred.
    //
    bool
    MatchUntil(
         /* [in] */ KBasicStringView const & TerminatorSet,
        /* [out] */ KBasicStringView& ResultString
        ) const;

    // MatchWhile
    //
    // Begins matching all characters in the acceptor set until one is encountered
    // which is not in that set.
    //
    // Parameters:
    //      AcceptorSet         A set of characters to be matched
    //      ResultString        Receives the newly detected string, if a match occurred.
    //                          This is a view over the string represented by *this
    //                          and is thus not null-terminatead.
    //
    // Returns:
    //      TRUE if a non-zero match occurred
    //      FALSE if no match occurred.
    //
    //
    bool
    MatchWhile(
         /* [in] */ KBasicStringView const & AcceptorSet,
        /* [out] */ KBasicStringView& ResultString
        ) const;

    // SubString
    //
    // Returns a KStringView of a substring of the current string.
    // If the specified parameters are incorrect, invalid, or the current string
    // is null or zero length, the resulting KStringView will also be null.
    //
    // Parameters:
    //      StartPos    Where to start in extracting the substring
    //      Count       How many characters are in the substring
    //
    // Return value:
    //      KStringView that is set to match the specified substring. This can be
    //      null if the substring was out of bounds or zero length.
    //
    KBasicStringView
    SubString(
        /* [in] */ std::uint32_t StartPos,
        /* [in] */ std::uint32_t Count
        ) const
    {
        KBasicStringView RetVal;
        if ((StartPos >= _LenInChars) || (Count > _LenInChars - StartPos) || Count == 0)
        {
            return RetVal;  // This is the zero-length default
        }
        RetVal._Buffer = &_Buffer[StartPos];
        RetVal._LenInChars = Count;
        RetVal._BufLenInChars = _BufLenInChars - StartPos;
        return RetVal;
    }

    // LeftString
    //
    // Returns the leftmost substring of Count characters.
    //
    // Parameters:
    //      Count   The N leftmost character count.
    //
    // The returned substring may be null/zero length.
    //
    KBasicStringView
    LeftString(
        /* [in] */ std::uint32_t Count
        ) const
    {
        return SubString(0, Count);
    }

    // RightString
    //
    // Returns the rightmost substring of Count characters.
    //
    // Parameters:
    //      Count   The N rightmost character count.
    //
    // The returned substring may be null/zero length.
    //
    KBasicStringView
    RightString(
        /* [in] */ std::uint32_t Count
        ) const
    {
        std::uint32_t Start = _LenInChars - Count;
        return SubString(Start, Count);
    }


    // Remainder
    //
    // Returns the rest of the string (rightmost) starting at the offset.
    // Includes the value at the offset.
    //
    // Parameters:
    //      Offset  The starting point for the returned value.
    //
    KBasicStringView
    Remainder(
        /* [in] */ std::uint32_t Offset
        ) const
    {
        std::uint32_t Count = _LenInChars - Offset;
        return SubString(Offset, Count);
    }

    //  Insert
    //
    //  Modifies the current string by inserting a new substring at the specified position.
    //
    //  Parameters:
    //      Offset          The position at which to insert the new substring.
    //      ToBeInserted    The string to insert.
    //
    //  Return value:
    //      TRUE if the insertion succeeded and the string was modified.
    //      FALSE in all other cases, i.e., where the string is left unmodified.
    //
    bool
    Insert(
        /* [in] */ std::uint32_t Offset,
        /* [in] */ KBasicStringView const & ToBeInserted
        )
    {
        if (IsNull() || ToBeInserted.IsNull() || ToBeInserted.Length() == 0 ||
            ToBeInserted._LenInChars + _LenInChars > _BufLenInChars ||
            Offset > _LenInChars)
        {
            return false;
        }

        // Create the hole
        //
        if (Offset < _LenInChars)
        {
            std::uint32_t BytesToCreateHole = (_LenInChars - Offset) * sizeof(TChar);

            // Safe: Doing an intentional overlapped copy.
            std::memmove(&_Buffer[Offset + ToBeInserted._LenInChars], &_Buffer[Offset], BytesToCreateHole);
        }

        // Now copy into the hole
        // NOTE: The two KMemCpySafe()s below are safe because of the above test!!!
        KMemCpySafe(&_Buffer[Offset], ToBeInserted._LenInChars * sizeof(TChar), ToBeInserted._Buffer, ToBeInserted._LenInChars * sizeof(TChar));

        // Update the length
        //
        _LenInChars += ToBeInserted._LenInChars;

        return true;
    }

    //  Insert
    //
    //  Modifies the current string by inserting a new set of chars at the specified position.
    //
    //  Parameters:
    //      Offset          The position at which to insert the new substring.
    //      ToBeInserted    The char to insert.
    //      Count           Number of ToBeInserted chars to be inserted
    //
    //  Return value:
    //      TRUE if the insertion succeeded and the string was modified.
    //      FALSE in all other cases, i.e., where the string is left unmodified.
    //
    bool
    InsertChar(
        /* [in] */ std::uint32_t Offset,
        /* [in] */ TChar ToBeInserted,
        /* [in] */ std::uint32_t Count = 1
        )
    {
        if (IsNull() || (_LenInChars + Count) > _BufLenInChars || Offset > _LenInChars)
        {
            return false;
        }

        // Create the hole
        //
        if (Offset < _LenInChars)
        {
            std::uint32_t BytesToCreateHole = (_LenInChars - Offset) * sizeof(TChar);
            std::memmove(&_Buffer[Offset + Count], &_Buffer[Offset], BytesToCreateHole);
        }

        // Now copy into the hole
        while (Count > 0)
        {
            _Buffer[Offset++] = ToBeInserted;
            _LenInChars++;
            Count--;
        }

        return true;
    }

    // Reverse
    //
    // Reverses the string.  This is primarily a helper utility for numeric conversion.
    //
    // Always logically succeeds.
    //
    void
    Reverse()
    {
        if (IsNull() || _LenInChars == 0)
        {
            return;
        }
        std::uint32_t First = 0;
        std::uint32_t Last = _LenInChars - 1;
        while (First < Last)
        {
            TChar Tmp = _Buffer[First];
            _Buffer[First] = _Buffer[Last];
            _Buffer[Last] = Tmp;
            First++;
            Last--;
        }
    }

    // Remove
    //
    // Modifies the current string by removing a subtring.  This involves a memory copy.
    //
    // Parameters:
    //      Offset      The point at which to begin removal
    //      Count       The number of characters to remove
    //
    // Return value:
    //      TRUE on success.
    //      FALSE if the string was not removed due to *this being null, a zero or invalid count or invalid offset
    //
    bool
    Remove(
        /* [in] */ std::uint32_t Offset,
        /* [in] */ std::uint32_t Count
        )
    {
        if (IsNull() || Offset + Count > _LenInChars || Count == 0)
        {
            return false;
        }
        std::memmove(&_Buffer[Offset], &_Buffer[Offset+Count], (_LenInChars - (Count + Offset)) * sizeof(TChar));
        _LenInChars -= Count;
        return true;
    }

    // Compare
    //
    // A case-sensitive comparison,
    //
    // Returns -1 if the current string is lexically smaller than the comparand.
    // Retursn +1 if the current string is lexically larger than the comparand.
    // Returns  0 if the current string is lexically identical to the comparand.
    //
    std::int32_t
        Compare(
            /* [in] */ KBasicStringView const & Comparand
        ) const
    {
        if (Comparand.IsNull()) { return IsNull() ? 0 : 1; }
        auto result = AsView().compare(Comparand.AsView());
        return (result > 0) - (result < 0);
    }

    bool
    operator== (KBasicStringView const & Other) const
    {
        return Compare(Other) == 0 ? true : false;
    }

    bool
    operator!= (KBasicStringView const & Other) const
    {
        return Compare(Other) == 0 ? false : true;
    }

    // ToUpper()  en-us only
    //
    // Converts characters in the current string to upper case.
    // Observes only the subranges U+0061..U+007A to U+0041..U+005A (English lower case to upper case)
    // This does not currently work with other languages.
    //
    void
    ToUpper()
    {
        if (IsNull())
        {
            return;
        }
        for (std::uint32_t ix = 0; ix < _LenInChars; ix++)
        {
            if (_Buffer[ix] >= 0x61 && _Buffer[ix] <= 0x7A)
            {
                _Buffer[ix] -= 0x20;
            }
        }
    }

    // ToLower() en-us only
    //
    // Converts U+0041..U+005A to  U+0061..U+007A (English upper case to lower case)
    // This does not currently work with other languages.
    //
    void
    ToLower()
    {
        if (IsNull())
        {
            return;
        }
        for (std::uint32_t ix = 0; ix < _LenInChars; ix++)
        {
            if (_Buffer[ix] >= 0x41 && _Buffer[ix] <= 0x5A)
            {
                _Buffer[ix] += 0x20;
            }
        }
    }

    // Upper() en-us only
    //
    // Converts the specified character to upper case, if it can be converted.
    // Otherwise, returns the original character.
    //
    // Note that this is a convenience function and doesn't reference any members.
    //
    inline static TChar
    CharToUpper(
        /* [in] */ TChar Src
        )
    {
        if (Src >= 'a' && Src <= 'z')
        {
            return Src - 0x20;
        }
        return Src;
    }

    // Lower() en-us only
    //
    // Converts the specified character to lower case, if it can be converted.
    // Otherwise, returns the original character.
    //
    // Note that this is a convenience function and doesn't reference any members.
    //
    inline static TChar
    CharToLower(
        /* [in] */ TChar Src
        )
    {
        if (Src >= 'A' && Src <= 'Z')
        {
            return Src + 0x20;
        }
        return Src;
    }


    // HexDigitToULONG
    //
    // Converts the hex character digit to its numeric equivalent.
    //
    // Parameters:
    //      c       The hex digit character to convert.
    //      Dest    The hex value.
    //
    // Returns TRUE on conversion, FALSE if the character is not a hex digit.
    //
    // Note that this is a convenience function and doesn't reference any members.
    //
    /* [success(return)] */ inline static bool
    HexDigitToULONG(
         /* [in] */ TChar c,
        /* [out] */ std::uint32_t& Dest
        )
    {
        if (c >= '0' && c <= '9')
        {
            Dest = c - 0x30;
        }
        else if (c >= 'a' && c <= 'f')
        {
            Dest = c - 0x57;
        }
        else if (c >= 'A' && c <= 'F')
        {
            Dest = c - 0x37;
        }
        else  // Not a number after all
        {
            return false;
        }
        return true;
    }


    // CompareNoCase() en-us only
    //
    // A case-insensitive comparison for UNICODE code points from U+0000 through U+007F (English only).
    //
    // Parameters:
    //      Comparand           The string to compare to the current string.
    //
    // This works with null/empty strings.  Non-empty strings are considered lexically larger than empty/null ones.
    // Two null/empty strings are considered equal.
    //
    // Returns -1 if the current string is lexically smaller than the comparand.
    // Retursn +1 if the current string is lexically larger than the comparand.
    // Returns  0 if the current string is lexically identical to the comparand.
    //
    std::int32_t
    CompareNoCase(
        /* [in] */ KBasicStringView const & Comparand
        ) const;

    // CompareNoCase() en-us only
    //
    // A case-insensitive comparison for UNICODE code points from U+0000 through U+007F (English only).
    //
    // Parameters:
    //      Comparand           The string to compare to the current
    //                          string.
    //
    //      Index               The index of the first character that
    //                          is not the same.
    //
    // This works with null/empty strings.  Non-empty strings are considered lexically larger than empty/null ones.
    // Two null/empty strings are considered equal.
    //
    // Returns -1 if the current string is lexically smaller than the comparand.
    // Retursn +1 if the current string is lexically larger than the comparand.
    // Returns  0 if the current string is lexically identical to the comparand.
    //
    std::int32_t
    CompareNoCase(
        /* [in] */ KBasicStringView const & Comparand,
        /* [out] */ std::uint32_t& Index
        ) const;


    // CompareNoCaseAnsi
    //
    // Logically compares the current string in a case-insesntive manner to an ANSI buffer (en-us code page) for the specified
    // number of characters.
    //
    //
    // Returns -1 if the current string is lexically smaller than the comparand.
    // Retursn +1 if the current string is lexically larger than the comparand.
    // Returns  0 if the current string is lexically identical to the comparand.
    //
    std::int32_t
    CompareNoCaseAnsi(
        /* [in][optional][size_is(CharsToCompare)] */ char const * TestBuffer,
        /* [in] */ std::uint32_t CharsToCompare
        ) const requires std::is_same_v<TChar, wchar_t>;

    // CompareNoCaseAnsi
    //
    // Logically compares the current string to an ANSI buffer (en-us code page) for the specified
    // number of characters.
    //
    //
    // Returns -1 if the current string is lexically smaller than the comparand.
    // Retursn +1 if the current string is lexically larger than the comparand.
    // Returns  0 if the current string is lexically identical to the comparand.
    //
    std::int32_t
    CompareAnsi(
        /* [in][optional][size_is(CharsToCompare)] */ char const * TestBuffer,
        /* [in] */ std::uint32_t CharsToCompare
        ) const requires std::is_same_v<TChar, wchar_t>;


    // StripWs
    //
    // Strips leading and/or trailing whitespace from the string.
    // Whitespace in this case is any UNICODE code point betwee U+0001 and U+0020.
    // Some of the more esoteric UNICODE whitespace characters like ideaographic spaces
    // are not supported (http://en.wikipedia.org/wiki/Whitespace_character).
    //
    // Parameters:
    //      StripLeadingWs      If TRUE, leading (leftmost) whitespace is stripped.
    //      StripTrailingWs     If TRUE, trailing whitespace (rightmost) is stripped.
    //
    //
    // Note that this can't fail and returns *this as the output.
    //
    KBasicStringView&
    StripWs(
        /* [in] */ bool StripLeadingWs,
        /* [in] */ bool StripTrailingWs
        )
    {
         if (IsNull())
         {
            return *this;
         }
         for (TChar c = 0; StripLeadingWs && ((c = PeekFirst()) != 0); ConsumeChar())
         {
            if (!(c >= 0x1 && c <= 0x20))
            {
                break;
            }
         }
         for (TChar c = 0; StripTrailingWs && ((c = PeekLast()) != 0); TruncateLast())
         {
            if (!(c >= 0x1 && c <= 0x20))
            {
                break;
            }
         }
         return *this;
    }


    // ToTimeFromuration
    //
    // Converts the current ISO 8601 duration string to its equivalent 64 bit perf duration value.
    //
    // Parameter:
    //      Duration     Receives the duration value.
    //
    // Return value:
    //      TRUE on successful conversion
    //      FALSE if the buffer is too small or the time value is invalid.
    //
    bool
    ToTimeFromDuration(
        /* [out] */ std::int64_t& Time
        ) const;


    // ToDurationFromTime
    //
    // Converts a perf time to an ISO 8601 duration string.
    //
    // Parameter:
    //      Time       The 64 bit time value.
    //
    // Return value:
    //      TRUE on successful conversion
    //      FALSE if the buffer is too small or the time value is invalid.
    //
    bool
    ToDurationFromTime(
        /* [in] */ std::int64_t Time
        );


    // ToBOOLEAN
    //
    // Converts the current string to a boolean value.
    //
    // The string value is parsed using XML rules, i.e., a string of "TRUE" "FALSE" "0" "1"
    // The string values are treated in a case-insenstive manner.
    //
    // Parameters:
    //      Dest            Receives the boolean value on successful conversion.
    //
    // Returns TRUE on a successful conversion, FALSE if the string is
    // not a boolean representation
    //
    bool
    ToBOOLEAN(
        /* [out] */ bool& Dest
        ) const
    {
        static constexpr TChar yes[]{'T', 'R', 'U', 'E', 0};
        static constexpr TChar no[]{'F', 'A', 'L', 'S', 'E', 0};
        auto text = AsView();
        if ((text.size() == 1 && text.front() == '1') || CompareNoCase(KBasicStringView(yes)) == 0)
        {
            Dest = true;
            return true;
        }
        if ((text.size() == 1 && text.front() == '0') || CompareNoCase(KBasicStringView(no)) == 0)
        {
            Dest = false;
            return true;
        }
        return false;
    }

    // ToULONG
    //
    // Converts the current string to a ULONG.
    //
    // The current string must be either an unsigned decimal
    // or hex constant.
    //
    // Parameters:
    //      Destination     Receives the value.
    //
    // Returns:
    //
    //  TRUE on successful conversion, FALSE if the current string is not a valid numeric/hex representation or is too long.
    //
    bool
    ToULONG(
        /* [out] */ std::uint32_t& Destination
        ) const
    {
        std::uint64_t Tmp = 0;
        if (ToULONGLONG(Tmp))
        {
            Destination = std::uint32_t(Tmp);           // Move to 32 bit
            if (std::uint64_t(Destination) == Tmp) // Check for 32 bit overflow
            {
                return true;
            }
        }
        Destination = 0;
        return false;
    }

    // FromULONGLONG
    //
    // Converts the specified ULONGLONG value to a string.
    //
    // Parameters:
    //      Src         The value to be convered to a string.
    //      EncodeAsHex Whether the string should be encoded as a hex string.
    //                  If FALSE, then the conversion is decimal.
    //      DoAppend  : FALSE = Will clean this before appending conversion
    //                : TRUE  = Will just Append to this //
    // Return value:
    //      TRUE on successful conversion.
    //      FALSE if there is insufficient buffer space.
    //
    //
    bool
    FromULONGLONG(
        /* [in] */ std::uint64_t Src,
        /* [in] */ bool EncodeAsHex = false,
        /* [in] */ bool DoAppend = false
        );


    // ToLONGLONG
    //
    // Converts the current string to a LONGLONG.
    //
    // Parameters:
    //      Destination     Receives the numeric value.
    //
    // Return value:
    //      Returns TRUE on success, FALSE if no conversion took place,
    //      typically because of an empty string or non-numeric content.
    //
    bool
    ToLONGLONG(
        /* [out] */ std::int64_t& Destination
        ) const;


    // FromLong
    //
    // Converts the input source value to a string.
    //
    // Parameters:
    //    Src       The value to convert.
    //    DoAppend  : FALSE = Will clean this before appending conversion
    //              : TRUE  = Will just Append to this
    //
    // Return value:
    //   FALSE if there was insufficient room for the conversion.
    //   TRUE on success
    //
    bool
    FromLONGLONG(
        /* [in] */ std::int64_t Src,
        /* [in] */ bool DoAppend = false
        );

    //
    //  ToULONGLONG
    //
    //  Converts the current string to a ULONGLONG.  Assumes the current string
    //  is either a hex constant or an unsigned decimal constant.
    //
    //  Parameters:
    //      Destination     Receives the numeric value.
    //
    //  Return value:
    //      TRUE if a successful conversion took place.
    //      FALSE if the current string is empty or non-numeric or too long.
    //
    bool
    ToULONGLONG(
        /* [out] */ std::uint64_t& Destination
        ) const;


    // FromULONG
    //
    // Converts the specified ULONG value to a string.
    //
    // Parameters:
    //      Src         The value to be convered to a string.
    //      EncodeAsHex Whether the string should be encoded as a hex string.
    //                  If FALSE, then the conversion is decimal.
    //      DoAppend  : FALSE = Will clean this before appending conversion
    //                : TRUE  = Will just Append to this
    //
    // Return value:
    //      TRUE on successful conversion.
    //      FALSE if there is insufficient buffer space.
    //
    //
    bool
    FromULONG(
        /* [in] */ std::uint32_t Src,
        /* [in] */ bool EncodeAsHex = false,
        /* [in] */ bool DoAppend = false
        )
    {
        return FromULONGLONG(Src, EncodeAsHex, DoAppend);
    }


    // ToLONG
    //
    // Converts the current string to a LONG, if it is within 32 bit range
    // and a legal signed value.
    //
    // Parameters:
    //      Destination     Receives the numeric value.
    //
    // Return value:
    //      TRUE on successful conversion
    //      FALSE if the current string is empty, too long, or not numeric.
    //
    //
    bool
    ToLONG(
        /* [out] */ std::int32_t& Destination
        ) const
    {
        std::int64_t Tmp = 0;
        if (ToLONGLONG(Tmp))
        {
            Destination = std::int32_t(Tmp);           // Move to 32 bit
            if (std::int64_t(Destination) == Tmp) // Check for 32 bit overflow
            {
                return true;
            }
        }
        Destination = 0;
        return false;
    }


    // Dequote
    //
    // Returns a subset string view of the current string without beginning/ending quotes, whether single or double.
    // Returns the current string if it is not quoted.
    //
    // This does NOT process quotes occurring within the middle of the string.
    //
    //
    KBasicStringView
    Dequote() const
    {
        KBasicStringView Tmp(*this);
        if (Tmp.PeekFirst() == '"' || Tmp.PeekFirst() == '\'')
        {
            Tmp.ConsumeChar();
        }
        if (Tmp.PeekLast() == '"' || Tmp.PeekLast() == '\'')
        {
            Tmp.TruncateLast();
        }
        return Tmp;
    }

    // UnencodeEscapeChars
    //
    // Resolves URL escaped characters back to their normal equivalents.  For example, %20 is
    // replaced by a space.
    //
    // Since this always results in a reduction in the string length it cannot fail. For
    // empty strings, this simply returns after performing no action.
    //
    //
    void
    UnencodeEscapeChars();

    // EncodeEscapeChars
    //
    // Converts non-printable characters to their escaped equivalents (URL encoding rules).
    // For example, a literal space is expanded to %20.  Since this will result in a string
    // becoming longer, it is possible that the underlying buffer does not have enough freespace
    // to continue the operation.
    //
    // This returns FALSE only if there is insufficient space. In that case, the string
    // is left untouched by converting it back to its unescaped equivalent.
    //
    // This returns TRUE on empty strings or strings in which no encoding changes occurred, since
    // those strings may be considered properly encoded in the logical sense.
    //
    // NOT YET IMPLEMENTED
    //
    bool
    EncodeEscapeChars();


    // EncodeBase64
    //
    // Encodes the specified buffer to *this using base64 character encoding.
    //
    // NOT YET IMPLEMENTED
    //
    ktl::StatusCode
    ToBase64(
        /* [in] */ void* Buffer,
        /* [in] */ std::uint32_t ByteCount
        );

    // FromBase64
    //
    // Converts the current string from Base64 back to a binary buffer.
    //
    // NOT YET IMPLEMENTED

    ktl::StatusCode
    FromBase64(
        /* [out][byte_count(BufferSize)] */  void*  Buffer,
         /* [in] */ std::uint32_t  BufferSize,
        /* [out] */ std::uint32_t& Used
        );


    // FromSystemTimeToIso8601
    //
    // Converts a given system time value to an ISO 8601 string representation.
    // This can only fail if there insufficient space to receive the corresponding
    // date/time.
    //
    // Parameters:
    //      Time      : System time
    //      DoAppend  : FALSE = Will clean this before appending conversion
    //                : TRUE  = Will just Append to this
    //
    // Returns TRUE on successful conversion.  Returns FALSE if the current string
    // is not large enough to receive the date, or the date value is not valid.
    //
    // The format is currently fixed at 20 characters and must be UTC:
    //
    //      yyyy-mm-ddThh:mm:ssZ
    //
    bool
    FromSystemTimeToIso8601(
        /* [in] */ std::int64_t Time,
        /* [in] */ bool DoAppend = false
        );

    // FromULONG
    //
    // Produces the string representation of the specified
    // signed value.
    //
    // Parameters:
    //      Src         The value to convert.
    //      DoAppend  : FALSE = Will clean this before appending conversion
    //                : TRUE  = Will just Append to this
    //
    // Returns TRUE on success, FALSE if insufficient buffer to receive the string.
    //
    //
    bool
    FromLONG(
        /* [in] */ std::int32_t Src,
        /* [in] */ bool DoAppend = false
        )
    {
        return FromLONGLONG(Src, DoAppend);
    }


    //  ToGuid()
    //
    //  Converts the current string to a GUID, assumes that
    //  the GUID is in normal form with the curly braces.
    //
    //  This is a robust parser, so feeding it non-GUIDs is safe.
    //
    //  Parameters:
    //      Dest            Receives the GUID.
    //
    //  Return value:
    //     TRUE if conversion was successful.
    //     FALSE if the current string is NULL or otherwise not a GUID.
    //
    bool
    ToGUID(
        /* [out] */ opensf::guid& Dest
        ) const;


    //  FromGUID
    //
    //  Converts the input Src GUID to a string representation.  Returns TRUE
    //  on success, FALSE if there was insufficient buffer space to receive
    //  the GUID.   Curly braces are added, but not quotes.
    //
    //  Parameters:
    //      Src         The GUID to convert to a string.
    //      DoAppend  : FALSE = Will clean this before appending conversion
    //                : TRUE  = Will just Append to this
    //
    //  Return value:
    //      TRUE on succesful conversion
    //      FALSE only if there is insufficient string space to receive the GUID representation.
    //
    bool
    FromGUID(
        /* [in] */ const opensf::guid& Src,
        /* [in] */ bool DoAppend = false
        );

    // BufferSize
    //
    // Returns the size of the buffer.  This can be used along with FreeSpace()
    // to determine if the buffer is large enough for an operation which will
    // increase the string length
    //
    std::uint32_t
    BufferSizeInChars() const
    {
        return _BufLenInChars;
    }

    // MeasureThis()
    //
    // Scans the string for a NULL and assigns the length.
    // This does not reference or alter the memory.
    // Allows a null buffer.
    //
    // NOTE: THIS IS INTENDED FOR USE WHEN IT IS CERTAIN
    // THERE IS A NULL TERMINATOR OR THE BUFFER LENGTH
    // (_BufLenInChars) IS KNOWN TO BE SAFE BOUNDED OR
    // IT WILL EVENTUALLY FAULT.
    //
    // Return value:
    //      TRUE if a null was detected
    //      FALSE if this string is empty
    //
    bool
    MeasureThis()
    {
        if (IsNull())
        {
            return false;
        }

        _LenInChars = 0;
        TChar*  Scanner = _Buffer;
        while (*Scanner++)
        {
            if (_BufLenInChars == _LenInChars)
            {
                return false;
            }

            _LenInChars++;
        }

        return true;
    }

    // SetLength()
    //
    // Explicitly sets the string length to the specified value.
    //
    // This is UNCHECKED and intended for supervised use by friend classes &
    // parsers which explicitly manipulate StringView.
    //
    // Parameters:
    //      NewLength
    //
    //
    void
    SetLength(
        /* [in] */ std::uint32_t NewLength
        )
    {
        ktl::Invariant(NewLength <= MaxLength, "NewLength <= MaxLength");
        _LenInChars = NewLength;
    }

    //** NOTE: The following methods are only safe when used on an actual KStringView instance as
    //         they alter _Buffer. Those wishing to use these behaviors on a derived type should do
    //         so by ctoring an actual KStringView instance over such a derived type instance.
    //
    // ResetOrigin
    //
    // Adjusts the origin of the string to a new offset.
    //
    //
    bool
    ResetOrigin(
        /* [in] */ std::uint32_t Offset
        )
    {
        if (IsNull() || Offset >= _BufLenInChars)
        {
            return false;
        }

        _Buffer += Offset;
        _LenInChars -= Offset;
        _BufLenInChars -= Offset;

        return true;
    }

    // Zero
    //
    // Does what it says.
    //
    void
    Zero()
    {
        _Buffer = nullptr;
        _BufLenInChars = _LenInChars = 0;
    }

    // SetAddress
    //
    // Sets the buffer address with no other values. Used as a parser helper.
    //
    void
    SetAddress(
        /* [in] */ TChar* NewAddr
        )
    {
        Zero();
        _Buffer = NewAddr;
    }

protected:
    TChar* _Buffer;
    std::uint32_t   _BufLenInChars;
    std::uint32_t   _LenInChars;
};


//
//  KLocalString
//  Templated version which takes a fixed size and can live
//  as a member in another object, template, or on the stack.
//
//  Typical use:
//      KLocalString<128> Str;      // Similar to WCHAR Str[128];
//      KLocalStringA<128> Str;     // Similar to CHAR Str[128];
//
template <class TChar, std::uint32_t BufSizeChars>
class KBasicLocalString : public KBasicStringView<TChar>
{
    void* operator new(std::size_t) = delete;
    void operator delete(void*) = delete;

public:
    KBasicLocalString()
        :   KBasicStringView<TChar>()
    {
        ktl::DebugAssert([&] { return BufSizeChars > 0; });

        this->_Buffer = _LocalBuffer.data();
        this->_LenInChars = 0;
        this->_BufLenInChars = BufSizeChars;
        _LocalBuffer[0] = 0;
    }

    void
    Clear()
    {
        this->_Buffer = _LocalBuffer.data();
        this->_LenInChars = 0;
        this->_BufLenInChars = BufSizeChars;
    }

    void
    Zero()
    {
        Clear();
    }

private:
    // The functions below alter the address of _Buffer.
    // They are inappropriate for this class.  If the functionality
    // is needed, just make a new KStringView of this object
    // and use the below functions on that.

    bool
    ConsumeChars(
        /* [in] */ std::uint32_t Total
        );

    bool
    ConsumeChar();

    bool
    SkipBOM() requires std::is_same_v<TChar, wchar_t>;

    void
    SetAddresss(
        /* [in] */ TChar* NewAddr
        );

    bool
    ResetOrigin(
        /* [in] */ std::uint32_t Offset
        );


private:
    std::array<TChar, BufSizeChars> _LocalBuffer;
};


//
//  KDynString
//
// The backing string covers the writable extent, not just the logical text.
// Callers can fill the buffer directly and set its length afterwards.
//
template <class TChar>
class KBasicDynString : public KBasicStringView<TChar>
{
    KBasicDynString(KBasicDynString const&) = delete;
    KBasicDynString& operator=(KBasicDynString const&) = delete;
public:
    KBasicDynString() = default;
    explicit KBasicDynString(/* [in] */ KAllocator&) {}
    KBasicDynString(/* [in] */ KAllocator&, /* [in] */ std::uint32_t count) { Resize(count); }

    operator bool() const { return this->_Buffer != nullptr; }

    bool Resize(/* [in] */ std::uint32_t size)
    {
        if (size <= this->_BufLenInChars) { return true; }
        if (size > this->MaxLength) { return false; }
        try { _Storage.resize(size); }
        catch (const std::bad_alloc&) { return false; }
        this->_Buffer = _Storage.data();
        this->_BufLenInChars = size;
        return true;
    }

    bool CopyFrom(/* [in] */ const KBasicStringView<TChar>& source, /* [in] */ bool terminate = true)
    {
        if (source.IsNull()) { return false; }
        return Write(0, source.AsView(), terminate);
    }

    bool Concat(/* [in] */ const KBasicStringView<TChar>& source, /* [in] */ bool terminate = true)
    {
        return source.IsEmpty() || Write(this->_LenInChars, source.AsView(), terminate);
    }

    bool Prepend(/* [in] */ const KBasicStringView<TChar>& source, /* [in] */ bool terminate = true)
    {
        if (source.IsEmpty()) { return true; }
        auto length = this->_LenInChars;
        if (!Write(length, source.AsView(), terminate)) { return false; }
        std::rotate(this->_Buffer, this->_Buffer + length, this->_Buffer + this->_LenInChars);
        return true;
    }

    bool SetNullTerminator()
    {
        return Resize(this->_LenInChars + 1) && KBasicStringView<TChar>::SetNullTerminator();
    }

    bool AppendChar(/* [in] */ TChar c)
    {
        return Resize(this->_LenInChars + 1) && KBasicStringView<TChar>::AppendChar(c);
    }

    bool PrependChar(/* [in] */ TChar c)
    {
        return Resize(this->_LenInChars + 1) && KBasicStringView<TChar>::PrependChar(c);
    }

    void Zero()
    {
        this->_LenInChars = 0;
        if (this->_Buffer) { this->_Buffer[0] = 0; }
    }

    bool
    Replace(
         /* [in] */ const KBasicStringView<TChar>& Target,
         /* [in] */ const KBasicStringView<TChar>& Replacement,
        /* [out] */ std::uint32_t& ReplacementCount,
         /* [in] */ bool ReplaceAll = true
        )
    {
        ReplacementCount = 0;
        bool Result = false;
        std::uint32_t TmpReplacementCount;
        while (!Result)
        {
            TmpReplacementCount = 0;
            Result = KBasicStringView<TChar>::Replace(Target, Replacement, TmpReplacementCount, ReplaceAll);
            if (! Result)
            {
                if (this->_BufLenInChars > this->MaxLength / 2 || !Resize(this->_BufLenInChars * 2))
                {
                    return false;
                }
            }
            ReplacementCount += TmpReplacementCount;
        }
        return true;
    }

    // Overload for situations where you don't care about the replacement count.
    //
    bool
    Replace(
         /* [in] */ KBasicStringView<TChar>& Target,
         /* [in] */ KBasicStringView<TChar>& Replacement
        )
    {
        std::uint32_t DummyCount = 0;
        return Replace(Target, Replacement, DummyCount, true);
    }


private:
    std::basic_string<TChar> _Storage;

    bool Write(std::uint32_t offset, std::basic_string_view<TChar> text, bool terminate)
    {
        auto length = offset + text.size();
        auto required = length + terminate;
        if (required > this->MaxLength) { return false; }
        if (required > _Storage.capacity())
        {
            // Finish copying any aliased views before releasing the old storage.
            try
            {
                std::basic_string<TChar> next;
                next.reserve(std::max(required, _Storage.size() * 2));
                next.append(_Storage, 0, offset).append(text);
                if (terminate) { next.push_back(0); }
                _Storage.swap(next);
            }
            catch (const std::bad_alloc&) { return false; }
            this->_Buffer = _Storage.data();
            this->_BufLenInChars = static_cast<std::uint32_t>(required);
        }
        else
        {
            if (!Resize(static_cast<std::uint32_t>(required))) { return false; }
            if (!text.empty()) { std::char_traits<TChar>::move(this->_Buffer + offset, text.data(), text.size()); }
            if (terminate) { this->_Buffer[length] = 0; }
        }
        this->_LenInChars = static_cast<std::uint32_t>(length);
        return true;
    }


    // The functions below alter the address of _Buffer.
    // They are inappropriate for this class.  If the functionality
    // is needed, just make a new KStringView of this object
    // and use the below functions on that.

    bool
    ConsumeChars(
        /* [in] */ std::uint32_t Total
        );

    bool
    ConsumeChar();

    bool
    SkipBOM() requires std::is_same_v<TChar, wchar_t>;

    void
    SetAddresss(
        /* [in] */ TChar* NewAddr
        );

    bool
    ResetOrigin(
        /* [in] */ std::uint32_t Offset
        );

};


//
//  class KString
//
//  Shared string pointer version of KStringView
//
template <class TChar>
class KBasicString : public KBasicDynString<TChar>, public KObject<KBasicString<TChar>>, public KShared<KBasicString<TChar>>
{
    friend class KShared<KBasicString>;
    friend void ::_delete<KBasicString>(KBasicString*);
    KBasicString();
    KBasicString(KBasicString const&) = delete;
    KBasicString& operator=(KBasicString const&) = delete;
    ~KBasicString();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KBasicString>;
    using CSPtr = KSharedPtr<KBasicString const>;

    // Create
    //
    // A series of overloads to create shared strings.
    //
    // The KString may be created empty and resized later on first use.
    //

    //
    //  Create a KString with a given buffer size
    //
    static ktl::StatusCode
    Create(
        /* [out] */ SPtr& String,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ std::uint32_t BufferSizeInChars = 0
        );

    //
    //  Create a KString with contents equal to the supplied KStringView
    //
    static ktl::StatusCode
    Create(
        /* [out] */ SPtr& String,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ KBasicStringView<TChar> const & ToCopy,
        /* [in] */ bool IncludeNullTerminator = true
        );

    //
    //  Create a KString with contents equal to the supplied constant string
    //
    static ktl::StatusCode
    Create(
        /* [out] */ SPtr& String,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ const TChar* ToCopy,
        /* [in] */ bool IncludeNullTerminator = true
        );

    //
    //  DEPRECATED - use KBasicString::Create(String, Alloc)
    //
    static SPtr
    Create(
        /* [in] */ KAllocator& Alloc
        );

    //
    //  DEPRECATED - use KBasicString::Create(String, Alloc, BufferSizeInChars)
    //
    static SPtr
    Create(
        /* [in] */ KAllocator& Alloc,
        /* [in] */ std::uint32_t BufferSizeInChars
        );

    //
    //  DEPRECATED - use KBasicString::Create(String, Alloc, ToCopy, IncludeNullTerminator)
    //
    static SPtr
    Create(
        /* [in] */ const TChar* Str,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ bool IncludeNullTerminator = true
        );

    //
    //  DEPRECATED - use KBasicString::Create(String, Alloc, ToCopy, IncludeNullTerminator)
    //
    static SPtr
    Create(
        /* [in] */ const KBasicStringView<TChar>& Src,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ bool IncludeNullTerminator = true
        );


    //
    //  Create A KString with contents equal to the supplied UNICODE_STRING
    //
    static ktl::StatusCode
    Create(
        /* [out] */ SPtr& String,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ opensf::utf16::counted_string const & ToCopy,
        /* [in] */ bool IncludeNullTerminator = true
        ) requires std::is_same_v<TChar, wchar_t>;

    //
    //  DEPRECATED - use KString::Create(String, Alloc, ToCopy, IncludeNullTerminator)
    //
    static SPtr
    Create(
        /* [in] */ opensf::utf16::counted_string& Src,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ bool IncludeNullTerminator = true
        ) requires std::is_same_v<TChar, wchar_t>;

    //  Clone
    //
    //  Returns a copy of the current string. Returns a null SPtr
    //  if there is insufficient memory.  That is the only failure case.
    //
    //  DEPRECATED - use KBasicString::Create(String, Alloc, ToCopy, IncludeNullTerminator)
    //
    SPtr
    Clone(
        /* [in] */ bool IncludeNullTerminator = true
        ) const;
};


//
//  KBufferString
//
//  Version of KStringView backed by a region of a KBuffer, which is held via a SPtr.
//  Created without a backing region and later mapped to one, or via a copy constructor.
//  Shares ownership of the backing KBuffer, and will keep it alive while mapped.
//
//  Care should be taken when modifying the backing KBuffer KBufferString, and when
//  sharing a KBuffer amongst multiple strings. KBufferString instances are not
//  informed about changes to the KBuffer they are backed by, and offer no protection
//  from other modifications to it.  The buffer size, for example, is checked only
//  at mapping time; if it is reduced without remapping the KBufferString, access
//  to invalid memory locations may occur.
//
template <class TChar>
class KBasicBufferString : public KBasicStringView<TChar>, public KObject<KBasicBufferString<TChar>>
{

public:

    //
    //  Map this KBufferString to a buffer region.  May fail if an invalid offset and
    //  string length combination is specified for the given buffer.  Upon failure
    //  the KBufferString will be unmodified.
    //
    //  Parameters:
    //      Buffer - The KBuffer which contains the string to be mapped.
    //
    //      StringLengthInChars - Length (in characters, not bytes) of the string
    //          to map.  If too large for the given buffer and byte offset, this function
    //          will fail.
    //
    //      ByteOffset - The offset into Buffer where the string begins (inclusive).  If
    //          too large for the given buffer (>= the buffer size) this function will fail.
    //
    //      MaxStringLengthInChars - Allow the string to grow to this size at most.  The actual
    //          maximum will be the minimum between this value and the size of the region bounded
    //          by [ByteOffset, Buffer->QuerySize()).  If too small for the given string length,
    //          this function will fail.
    //
    ktl::StatusCode
    MapBackingBuffer(
        /* [in] */ KBuffer& Buffer,
        /* [in] */ std::uint32_t StringLengthInChars,
        /* [in] */ std::uint32_t ByteOffset = 0,
        /* [in] */ std::uint32_t MaxStringLengthInChars = UINT32_MAX
        );

    //
    //  Remove the mapping between this string and the backing KBuffer
    //
    void
    UnMapBackingBuffer();

    //
    //  Get the KBuffer this string is backed by
    //
    KBuffer::SPtr
    GetBackingBuffer() const;

    KBasicBufferString();
    ~KBasicBufferString();

    //
    //  Copy constructor (allocates a KBuffer internally)
    //

    KBasicBufferString(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ KBasicStringView<TChar> const & ToCopy
        );

private:

    KBuffer::SPtr _KBuffer;
};


//
//  Shared version of KBufferString
//
template <class TChar>
class KBasicSharedBufferString : public KBasicBufferString<TChar>, public KShared<KBasicSharedBufferString<TChar>>
{
    friend class KShared<KBasicSharedBufferString>;
    friend void ::_delete<KBasicSharedBufferString>(KBasicSharedBufferString*);
    KBasicSharedBufferString();
    KBasicSharedBufferString(KBasicSharedBufferString const&) = delete;
    KBasicSharedBufferString& operator=(KBasicSharedBufferString const&) = delete;
    ~KBasicSharedBufferString();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KBasicSharedBufferString>;
    using CSPtr = KSharedPtr<KBasicSharedBufferString const>;

    static ktl::StatusCode
    Create(
        /* [out] */ SPtr& SharedString,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_KSHARED
        );

    //
    //  Uses the KBufferString copy constructor to allocate a KBuffer internally and
    //  copy the given KStringView
    //
    static ktl::StatusCode
    Create(
        /* [out] */ SPtr& SharedString,
        /* [in] */ KBasicStringView<TChar> const & ToCopy,
        /* [in] */ KAllocator& Alloc,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_KSHARED
        );

private:

    //
    //  Copy constructor (allocates a KBuffer internally)
    //

    KBasicSharedBufferString(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ KBasicStringView<TChar> const & ToCopy
        );
};

using KStringViewA = KBasicStringView<char>;
using KStringView = KBasicStringView<wchar_t>;

template <std::uint32_t N> using KLocalStringA = KBasicLocalString<char, N>;
template <std::uint32_t N> using KLocalString = KBasicLocalString<wchar_t, N>;

using KDynStringA = KBasicDynString<char>;
using KDynString = KBasicDynString<wchar_t>;

using KStringA = KBasicString<char>;
using KString = KBasicString<wchar_t>;

using KBufferStringA = KBasicBufferString<char>;
using KBufferString = KBasicBufferString<wchar_t>;

using KSharedBufferStringA = KBasicSharedBufferString<char>;
using KSharedBufferString = KBasicSharedBufferString<wchar_t>;
}

extern template class KBasicStringView<char>;
extern template class KBasicStringView<wchar_t>;
extern template class KBasicString<char>;
extern template class KBasicString<wchar_t>;
extern template class KBasicBufferString<char>;
extern template class KBasicBufferString<wchar_t>;
extern template class KBasicSharedBufferString<char>;
extern template class KBasicSharedBufferString<wchar_t>;
