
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
            KAllocator& Allocator
            );

        FAILABLE
        KWString(
            const KWString& Source
            );

        FAILABLE
        KWString(KWString&& source) noexcept;

        FAILABLE
        KWString(
            KAllocator& Allocator,
            const UNICODE_STRING& Source
            );

        FAILABLE
        KWString(
            KAllocator& Allocator,
            /* null-terminated */ const wchar_t* Source
            );

        FAILABLE
        KWString(
            KAllocator& Allocator,
            const GUID& Guid
            );

        FAILABLE
        KWString(
            KAllocator& Allocator,
            std::uint64_t Value,
            std::uint32_t Base
            );

        FAILABLE
        KWString&
        operator=(
            const KWString& Source
            );

        NOFAIL
        KWString&
        operator=(KWString&& source) noexcept;

        FAILABLE
        KWString&
        operator=(
            const UNICODE_STRING& Source
            );


        FAILABLE
        KWString&
        operator=(
            const PUNICODE_STRING Source
            )
        {
            *this = *Source;
            return *this;
        }

        FAILABLE
        KWString&
        operator=(
            /* null-terminated */ const wchar_t* Source
            );


        KWString&
        operator=(
            const KStringView& View
            );

        KWString& operator=(std::wstring_view source)
        {
            SetConstructorStatus(Assign(source));
            return *this;
        }

        FAILABLE
        KWString&
        operator=(
            const GUID& Guid
            );

        FAILABLE
        KWString&
        operator+=(
            const KWString& Addend
            );

        FAILABLE
        KWString&
        operator+=(
            const UNICODE_STRING& Addend
            );

        FAILABLE
        KWString&
        operator +=(
            wchar_t c
            );

        FAILABLE
        KWString&
        operator+=(
            /* null-terminated */ const wchar_t* Addend
            );

        FAILABLE
        KWString&
        operator+=(
            const GUID& Guid
            );

        operator UNICODE_STRING*(
            );

        operator UNICODE_STRING&(
            );

        operator wchar_t*(
            ) const;

        std::int32_t
        CompareTo(
            const KWString& Comparand,
            std::uint8_t CaseInsensitive = false
            ) const;

        std::int32_t
        CompareTo(
            const UNICODE_STRING& Comparand,
            std::uint8_t CaseInsensitive = false
            ) const;

        std::int32_t
        CompareTo(
            /* null-terminated */ const wchar_t* Comparand,
            std::uint8_t CaseInsensitive = false
            ) const;


        // Compare
        //
        // This is a case-sensitive comparison that can rut at IRQL <= DPC.
        //
        std::int32_t
        Compare(
            const UNICODE_STRING& Comparand
            ) const
        {
            if (!Comparand.Buffer) { return _String.Buffer ? 1 : 0; }
            if (!_String.Buffer) { return -1; }
            return View(_String).compare(View(Comparand));
        }

        // Compare
        //
        // This is a case-sensitive comparison that can rut at IRQL <= DPC.
        // Implemented as a pass-through to the other overload.
        //
        std::int32_t
        Compare(
            const KWString& Comparand
            ) const
        {
            return Compare(Comparand._String);
        }

        std::uint8_t
        operator == (const KWString& Other) const
        {
            return Compare(Other) == 0 ? true : false;
        }

        std::uint8_t
        operator != (KWString& Other) const
        {
            return Compare(Other) == 0 ? false : true;
        }

        ktl::StatusCode
        ExtractGuidSuffix(
            GUID& Guid
            );

        // Serialization/Deserialization Helpers

        std::uint16_t
        Length() const
        {
            return _String.Length;
        }

        std::wstring_view AsView() const
        {
            return View(_String);
        }

        operator std::wstring_view() const { return AsView(); }

        void*
        Buffer() const
        {
            return _String.Buffer;
        }

        void
        Acquire(
            UNICODE_STRING& Src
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
            std::uint16_t BufferSizeInBytes
            );

        // Null out an instance of a KWString
        void
        Reset()
        {
            Cleanup();
        }

    private:

        static std::wstring_view View(UNICODE_STRING const& value)
        {
            if (!value.Length) { return {}; }
            return {value.Buffer, value.Length / sizeof(wchar_t)};
        }

        ktl::StatusCode Assign(std::wstring_view first, std::wstring_view second = {});

        void
        Zero(
            );

        void
        Cleanup(
            );

        ktl::StatusCode
        InitializeFromGuid(
            const GUID& Guid
            );

        ktl::StatusCode
        InitializeFromULONGLONG(
            std::uint64_t Value,
            std::uint32_t Base
            );

        using Storage = std::unique_ptr<wchar_t[], void (*)(wchar_t*)>;
        static void Free(wchar_t* data) { delete[] data; }
        UNICODE_STRING _String;
        Storage _storage{nullptr, Free};
};

