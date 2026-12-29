


/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    kuri.h

    Description:
      Kernel Tempate Library (KTL): KUri

      URI wrapper classes with built-in parser

    History:
      raymcc          7-Mar-2012         Initial version (no parser).
      raymcc          8-May-2012         Revised with full parser.


    The parser is a loose superset of RFC 3986.  The superset is to allow
    for custom macro expansion, Microsoft UNC values, XML URI Reference,
    and other slightly non-URI constructs.  The parser currently does not accept
    some types of legal URIs, such as those empty internal segments
    in the path portion.  The parser does not expand or convert escape characters,
    such as %20 vs. a space.  The string should be preprocessed/postprocessed
    if that is a concern.

--*/

#pragma once

#include <string>
#include <vector>

// class KUriView
//
// This is a non-allocating read-only view of a URI. Its primary purpose is to act as a wrapper for constant LPWSTR
// Uri values as parameters, i.e.,
//
//      SomeFunctionCall(KUriView(L"foo://bar/x/y/z"));
//
// Initial parsing occurs during construction.  The parser is a loose superset of RFC 3986.  The superset is to allow
// for custom macro expansion, Microsoft UNC values, and other slightly non-URI constructs.
//
// If access to individual query string parameters or segments of the URI are required, you must use one of the
// derived classes so that the URI does not have to be reparsed each time these values are required.  Since this
// class does not allocate, asking for components which are variable in cardinality (segment count, etc.) would
// require a full reparse of the URI each time a field was requested.
//

class KUriView
{
public:
    // Bit fields for identifying various fields of the URI.
    //
    enum UriFieldType : std::uint32_t
    {
            eScheme = 0x1,              // The scheme portion

            eHost = 0x2,                // The host name in the authority without the port
            ePort = 0x4,
            eAuthority = 0x8,           // The host port value together as they originally appear in the raw URI

            ePath = 0x10,               // The entire path
            eQueryString = 0x20,        // The entire query string
            eFragment = 0x40,           // The fragment

            eLiteralHost = 0x80,        // Host name without wildcard testing

            eRaw = 0x80000000           // The entire original raw URI string.
    };

    KUriView()
    {
        _PortVal = 0;
        _ErrorPos = 0;
        _IsValid = false;
        _StandardQueryString = false;
    }

    KUriView(
        const KUriView& Src
        )
    {
        *this = Src;
    }

    KUriView& operator=(
        const KUriView& Src
        )
    {
        _Scheme = Src._Scheme;
        _Authority = Src._Authority;
        _Host = Src._Host;
        _PortVal = Src._PortVal;
        _ErrorPos = Src._ErrorPos;
        _Path = Src._Path;
        _QueryString = Src._QueryString;
        _Fragment = Src._Fragment;
        _Raw = Src._Raw;
        _IsValid = Src._IsValid;
        _StandardQueryString = Src._StandardQueryString;
        return *this;
    }

    void
    Parse(
        KStringView Src
        )
    {
        Initialize(Src);
    }

    // IsValid
    //
    // Returns TRUE if the URI is valid.  This does not guarantee the presence of any specific field, since
    // the URI spec is quite liberal.  This will typically be combined with Has() in order to ensure
    // that the URI meets requirements.  For example,
    //
    //      if (MyUri.IsValid() && MyUri.Has(eScheme)) ...  // ensure a scheme is present
    //
    std::uint8_t
    IsValid() const
    {
        return _IsValid;
    }

    // IsEmpty
    //
    // Returns TRUE if the URI is empty.
    //
    std::uint8_t
    IsEmpty() const
    {
        return _Raw.IsEmpty();
    }


    // HostIsWildcard
    //
    // Returns TRUE if the authority is a 'wildcard', i.e., * or +
    // This type of authority logically matches any other authority when comparing URIs.
    //
    std::uint8_t
    HostIsWildcard() const;

    // Has
    //
    // Returns TRUE if one or more the specified fields is non-empt after parsing.  This is used
    // to test for the present of specific fields, such as a scheme, a port, or a fragment, etc.
    //
    // Parameters:
    //      Fields   A bit mask of the UriFieldType fields to be tested.
    //
    // Return value:
    //  TRUE if all of the fields in the mask are present
    //  FALSE if any one of the specified fields is missing.
    //
    std::uint8_t
    Has(
        std::uint32_t Fields
        ) const;

    // IsRelative
    //
    // Retursn TRUE if the URI is a path-only/'relative' URI
    // FALSE if not.
    //
    std::uint8_t
    IsRelative() const
    {
        if (_Scheme.IsEmpty() && _Authority.IsEmpty() && _Host.IsEmpty() && _PortVal == 0)
        {
            return true;
        }
        return false;
    }

    // Compare
    //
    // Convenience function which tests two URIs for precise identity. All fields are checked, including
    // query string, port, etc.
    //
    // Note that the authorities of the two URIs must match, since we compare the raw URI string.
    // For a test which takes into account wildcard host name values, use the version of Compare()
    // below which allows field-by-field tests.
    //
    // Returns TRUE if all fields are identical, FALSE if not.
    //
    std::uint8_t
    Compare(
        KUriView const & Comparand
        ) const
    {
        return Compare(eRaw, Comparand);
    }


    // Compare
    //
    // An overload which checks only the fields in the specified bitmask.
    //
    // If eHost is specified, a wildcard host name value * or + will match
    // any other host.
    // To check the host for precise identity without wildcards, use eLiteralHost.
    //
    // Returns TRUE if the specified fields are the same, FALSE if not.
    //
    std::uint8_t
    Compare(
        std::uint32_t FieldsToCompare,     // UriFieldType mask
        KUriView const & Comparand
        ) const;

    // operator==
    //
    // Tests two URIs for precise identity. All fields are checked, including
    // query string, port, etc.
    std::uint8_t operator==(
        KUriView const & Other
        ) const
    {
        return Compare(Other);
    }

    // operator!=
    //
    // Tests two URIs for precise identity. All fields are checked, including
    // query string, port, etc.
    std::uint8_t operator!=(
        KUriView const & Other
        ) const
    {
        return Compare(Other) == false;
    }

    // KUriView constructor overload
    //
    // Takes a raw string.  Parsing occurs during construction, so verify the URI, call IsValid() afterwards.
    //
    KUriView(
        const wchar_t* RawUri
        )
        {
            KStringView StrView(RawUri);
            Initialize(StrView);
        }

    // KUriView constructor overload.
    //
    // Takes KStringView.  Parsing occurs during construction, so verify the URI, call IsValid() afterwards.
    //
    KUriView(
        KStringView RawUri
        )
        {
            Initialize(RawUri);
        }

    // Get
    //
    // Returns the specified parsed field.  This only works with one field at a time, i.e.,
    // you cannot bitwise OR several fields.
    //
    // Parameters:
    //      Field           The requested field of the URI.  This may return an empty string view,
    //                      so test the returned value with KStringView::IsEmpty() before assuming
    //                      there is a non-empty string being returned.
    //
    //
    KStringView&
        Get(
            UriFieldType Field
        );

    // Get const
    //
    // Returns the specified parsed field.  This only works with one field at a time, i.e.,
    // you cannot bitwise OR several fields.
    //
    // Parameters:
    //      Field           The requested field of the URI.  This may return an empty string view,
    //                      so test the returned value with KStringView::IsEmpty() before assuming
    //                      there is a non-empty string being returned.
    //
    //
    const KStringView&
    Get(
        UriFieldType Field
        ) const;

    // GetPort
    //
    // Returns the port value converted to a number.  Since 0 is not a valid port number,
    // a return value of zero indicates that no port was specified.
    //
    std::uint32_t
    GetPort() const
    {
        return _PortVal;
    }

    //  GetErrorPosition
    //
    //  Returns the offset at which the parser encountered the error in the URI if it is not valid.
    //
    std::uint32_t
    GetErrorPosition() const
    {
        return _ErrorPos;
    }

    //
    //  operator KStringView&
    //
    operator KStringView&()
    {
        return _Raw;
    }

    operator const wchar_t*()
    {
        return static_cast<const wchar_t*>(_Raw);
    }


    operator wchar_t*()
    {
        return static_cast<wchar_t*>(_Raw);
    }

    // HasStandardQueryString
    //
    // Returns TRUE if the query string is one of the standardized name/value pairs, FALSE if it is an ad-hoc
    // query string.
    //
    std::uint8_t
    HasStandardQueryString() const
    {
        return _StandardQueryString;
    }

protected:

    using Parameters = std::vector<std::pair<std::wstring_view, std::wstring_view>>;
    void Initialize(const KStringView& source, std::vector<std::wstring_view>* segments = nullptr,
                    Parameters* parameters = nullptr);
    void Clear();

    // Data members
    //
    KStringView _Scheme;
    KStringView _Authority;
    KStringView _Host;
    std::uint32_t       _PortVal;
    std::uint32_t       _ErrorPos;
    KStringView _Path;
    KStringView _QueryString;
    KStringView _Fragment;
    KStringView _Raw;
    std::uint8_t     _IsValid;
    std::uint8_t     _StandardQueryString;
};

// class KDynUri
//
// This version of the class allows access to the individual query string parameters and segments.
// This can be easily updated to allow full read/write access if we need to rewrite or edit URIs on the fly.
//
//
class KDynUri : public KUriView, public KObject<KDynUri>
{
    K_DENY_COPY(KDynUri);

public:
    explicit KDynUri(KAllocator&) {}
    KDynUri(KStringView source, KAllocator&);

    void Clear();
    ktl::StatusCode Set(KStringView source);
    void Parse(KStringView source) { Set(source); }
    std::uint8_t IsPrefixFor(KDynUri& candidate);
    ktl::StatusCode GetSuffix(KDynUri& candidate, KDynUri& suffix);
    ktl::StatusCode Clone(KDynUri& copy) { return copy.Set(_Raw); }
    std::uint32_t GetSegmentCount() const { return static_cast<std::uint32_t>(_Segments.size()); }
    std::uint8_t GetSegment(std::uint32_t index, KStringView& segment) const;
    std::uint32_t GetQueryStringParamCount() const { return static_cast<std::uint32_t>(_QueryStrParams.size()); }
    std::uint8_t GetQueryStringParam(std::uint32_t index, KStringView& name, KStringView& value) const;

private:
    // All parsed fields borrow slices of this single, stable owner.
    std::wstring _src_Raw;
    std::vector<std::wstring_view> _Segments;
    Parameters _QueryStrParams;
};

class KUri : public KShared<KUri>, public KObject<KUri>, public KDynUri
{
    K_FORCE_SHARED_WITH_INHERITANCE(KUri);

public:
    typedef KSharedPtr<KUri> SPtr;

    static ktl::StatusCode
    Create(
         const KStringView& RawString,
         KAllocator& Alloc,
        KUri::SPtr& Uri
        );

    static ktl::StatusCode
    Create(
         const KStringView& RawString,
         KAllocator& Alloc,
        KUri::CSPtr& Uri
        );

    static ktl::StatusCode
    Create(
         KUriView& ExistingUri,
         KAllocator& Alloc,
        KUri::SPtr& Uri
        );

    static ktl::StatusCode
    Create(
         KUriView& ExistingUri,
         KAllocator& Alloc,
        KUri::CSPtr& Uri
        );

    //  Create (overload)
    //
    //  Creates a new URI based on a composite of a prefix URI and a relative
    //  URI that should be logically concatenated to it.
    //
    static ktl::StatusCode
    Create(
        KUriView& PrefixUri,
        KUriView& RelativeUri,
        KAllocator& Alloc,
        KUri::SPtr& NewCompositeUri
        );

    ktl::StatusCode
    Clone(
         KAllocator& Alloc,
        KUri::SPtr& Uri
        )
    {
         return Create(*this, Alloc, Uri);
    }


    static ktl::StatusCode
    Create(
         KAllocator& Alloc,
        KUri::SPtr& Uri
        );

    // Clone
    //
    // Convenience function for simple clone of entire URI.
    //
    ktl::StatusCode
    Clone(
        KUri::SPtr& NewCopy
        );

    friend std::uint8_t operator< (const KUri& lhs, const KUri& rhs);
    friend std::uint8_t operator> (const KUri& lhs, const KUri& rhs);
    friend std::uint8_t operator== (const KUri& lhs, const KUri& rhs);

private:
    KUri(KAllocator&);
    KUri(const KStringView& Src, KAllocator&);
    KUri(KUriView& Src, KAllocator&);
};

inline
std::uint8_t operator< (const KUri& lhs, const KUri& rhs)
{
    return lhs._Raw.Compare(rhs._Raw) < 0;
}

inline
std::uint8_t operator>= (const KUri& lhs, const KUri& rhs)
{
    return !(lhs < rhs);
}

inline
std::uint8_t operator> (const KUri& lhs, const KUri& rhs)
{
    return lhs._Raw.Compare(rhs._Raw) > 0;
}

inline
std::uint8_t operator<= (const KUri& lhs, const KUri& rhs)
{
    return !(lhs > rhs);
}

inline
std::uint8_t operator== (const KUri& lhs, const KUri& rhs)
{
    return lhs._Raw.Compare(rhs._Raw) == 0;
}

inline
std::uint8_t operator!= (const KUri& lhs, const KUri& rhs)
{
    return !(lhs == rhs);
}
