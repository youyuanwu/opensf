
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
    NTSTATUS Put(wchar_t Value) = 0;

    virtual
    NTSTATUS Put(std::int32_t Value) = 0;

    virtual
    NTSTATUS Put(std::uint32_t Value) = 0;

    virtual
    NTSTATUS Put(std::int64_t Value) = 0;

    virtual
    NTSTATUS Put(std::uint64_t Value) = 0;

    virtual
    NTSTATUS Put(GUID& Value) = 0;

    virtual
    NTSTATUS Put(/* null-terminated */ wchar_t const * Value) = 0;

    virtual
    NTSTATUS Put(KUri::SPtr Value) = 0;

    virtual
    NTSTATUS Put(KString::SPtr Value) = 0;

    virtual
    NTSTATUS Put(KDateTime Value) = 0;

    virtual
    NTSTATUS Put(KDuration Value) = 0;

    virtual
    NTSTATUS Put(std::uint8_t Value) = 0;
};


