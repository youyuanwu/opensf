
/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kwstring

    Description:
      Kernel Tempate Library (KTL): KWString

      Describes a general purpose wide-string class

    History:
      raymcc          16-Aug-2010         Initial version.

--*/
#pragma once

#include <memory>
#include <string_view>

class KWString : public KObject<KWString> {
    public:
        KWString() { Zero(); }

        NOFAIL
        KWString(
            /* [in] */ KAllocator& Allocator
            );

        FAILABLE
        KWString(
            /* [in] */ const KWString& Source
            );

        FAILABLE
        KWString(/* [in] */ KWString&& source) noexcept;

        FAILABLE
        KWString(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ const opensf::utf16::counted_string& Source
            );

        FAILABLE
        KWString(
            /* [in] */ KAllocator& Allocator,
            /* [in][string] */ const wchar_t* Source
            );

        FAILABLE
        KWString(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ const opensf::guid& Guid
            );

        FAILABLE
        KWString(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint64_t Value,
            /* [in] */ std::uint32_t Base
            );

        FAILABLE
        KWString&
        operator=(
            /* [in] */ const KWString& Source
            );

        NOFAIL
        KWString&
        operator=(/* [in] */ KWString&& source) noexcept;

        FAILABLE
        KWString&
        operator=(
            /* [in] */ const opensf::utf16::counted_string& Source
            );


        FAILABLE
        KWString&
        operator=(
            /* [in] */ opensf::utf16::counted_string* Source
            )
        {
            *this = *Source;
            return *this;
        }

        FAILABLE
        KWString&
        operator=(
            /* [in][string] */ const wchar_t* Source
            );


        KWString&
        operator=(
            /* [in] */ const KStringView& View
            );

        KWString& operator=(/* [in] */ std::wstring_view source)
        {
            SetConstructorStatus(Assign(source));
            return *this;
        }

        FAILABLE
        KWString&
        operator=(
            /* [in] */ const opensf::guid& Guid
            );

        FAILABLE
        KWString&
        operator+=(
            /* [in] */ const KWString& Addend
            );

        FAILABLE
        KWString&
        operator+=(
            /* [in] */ const opensf::utf16::counted_string& Addend
            );

        FAILABLE
        KWString&
        operator +=(
            /* [in] */ wchar_t c
            );

        FAILABLE
        KWString&
        operator+=(
            /* [in][string] */ const wchar_t* Addend
            );

        FAILABLE
        KWString&
        operator+=(
            /* [in] */ const opensf::guid& Guid
            );

        operator opensf::utf16::counted_string*(
            );

        operator opensf::utf16::counted_string&(
            );

        operator wchar_t*(
            ) const;

        std::int32_t
        CompareTo(
            /* [in] */ const KWString& Comparand,
            /* [in] */ bool CaseInsensitive = false
            ) const;

        std::int32_t
        CompareTo(
            /* [in] */ const opensf::utf16::counted_string& Comparand,
            /* [in] */ bool CaseInsensitive = false
            ) const;

        std::int32_t
        CompareTo(
            /* [in][string] */ const wchar_t* Comparand,
            /* [in] */ bool CaseInsensitive = false
            ) const;


        // Compare
        //
        // This is a case-sensitive comparison that can rut at IRQL <= DPC.
        //
        std::int32_t
        Compare(
            /* [in] */ const opensf::utf16::counted_string& Comparand
            ) const
        {
            if (!Comparand.Buffer) { return _String.Buffer ? 1 : 0; }
            if (!_String.Buffer) { return -1; }
            return opensf::utf16::as_view(_String).compare(opensf::utf16::as_view(Comparand));
        }

        // Compare
        //
        // This is a case-sensitive comparison that can rut at IRQL <= DPC.
        // Implemented as a pass-through to the other overload.
        //
        std::int32_t
        Compare(
            /* [in] */ const KWString& Comparand
            ) const
        {
            return Compare(Comparand._String);
        }

        bool
        operator == (const KWString& Other) const
        {
            return Compare(Other) == 0 ? true : false;
        }

        bool
        operator != (KWString& Other) const
        {
            return Compare(Other) == 0 ? false : true;
        }

        ktl::StatusCode
        ExtractGuidSuffix(
            /* [out] */ opensf::guid& Guid
            );

        // Serialization/Deserialization Helpers

        std::uint16_t
        Length() const
        {
            return _String.Length;
        }

        std::wstring_view AsView() const
        {
            return opensf::utf16::as_view(_String);
        }

        operator std::wstring_view() const { return AsView(); }

        void*
        Buffer() const
        {
            return _String.Buffer;
        }

        void
        Acquire(
            /* [in] */ opensf::utf16::counted_string& Src
            )
        {
            Cleanup();
            _String = Src;
            _storage = Storage(Src.Buffer, _deleteArray<wchar_t>);
        }

        // Reserves a buffer of arbitrary size.
        // Only operator+= with WCHAR works properly with this
        // at this point.
        //
        // Used for building strings without reallocation.
        //
        ktl::StatusCode
        Reserve(
            /* [in] */ std::uint16_t BufferSizeInBytes
            );

        // Null out an instance of a KWString
        void
        Reset()
        {
            Cleanup();
        }

    private:

        ktl::StatusCode Assign(std::wstring_view first, std::wstring_view second = {});

        void
        Zero(
            );

        void
        Cleanup(
            );

        ktl::StatusCode
        InitializeFromGuid(
            /* [in] */ const opensf::guid& Guid
            );

        ktl::StatusCode
        InitializeFromULONGLONG(
            /* [in] */ std::uint64_t Value,
            /* [in] */ std::uint32_t Base
            );

        using Storage = std::unique_ptr<wchar_t[], void (*)(wchar_t*)>;
        static void Free(wchar_t* data) { delete[] data; }
        opensf::utf16::counted_string _String;
        Storage _storage{nullptr, Free};
};

