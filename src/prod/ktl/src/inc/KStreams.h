
/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    KStreams.h

    Description:
      KTL interface definitions stream abstractions.

    History:
      richhas          12-Jan-2012         Initial version.

--*/

#pragma once

#include <ktl.h>


//* Interface abstraction for outputing wellknown types into an information stream
class KIOutputStream
{
public:
    virtual
    ktl::StatusCode Put(wchar_t Value) = 0;

    virtual
    ktl::StatusCode Put(std::int32_t Value) = 0;

    virtual
    ktl::StatusCode Put(std::uint32_t Value) = 0;

    virtual
    ktl::StatusCode Put(std::int64_t Value) = 0;

    virtual
    ktl::StatusCode Put(std::uint64_t Value) = 0;

    virtual
    ktl::StatusCode Put(opensf::guid& Value) = 0;

    virtual
    ktl::StatusCode Put(/* null-terminated */ wchar_t const * Value) = 0;

    virtual
    ktl::StatusCode Put(KUri::SPtr Value) = 0;

    virtual
    ktl::StatusCode Put(KString::SPtr Value) = 0;

    virtual
    ktl::StatusCode Put(KDateTime Value) = 0;

    virtual
    ktl::StatusCode Put(KDuration Value) = 0;

    virtual
    ktl::StatusCode Put(std::uint8_t Value) = 0;
};


