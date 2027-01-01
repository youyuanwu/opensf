/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.dom:output

    Description:
      KTL interface definitions stream abstractions.

    History:
      richhas          12-Jan-2012         Initial version.

--*/

export module opensf.ktl.dom:output;
import std;
import opensf.ktl.uri;


//* Interface abstraction for outputing wellknown types into an information stream
export class KIOutputStream
{
public:
    virtual
    ktl::StatusCode Put(/* [in] */ wchar_t Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ std::int32_t Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ std::uint32_t Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ std::int64_t Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ std::uint64_t Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ opensf::guid& Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in][string] */ wchar_t const * Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ KUri::SPtr Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ KString::SPtr Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ KDateTime Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ KDuration Value) = 0;

    virtual
    ktl::StatusCode Put(/* [in] */ bool Value) = 0;
};
