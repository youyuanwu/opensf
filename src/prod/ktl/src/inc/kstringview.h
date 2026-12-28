/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    kstringview.h

    Description:
      Kernel Tempate Library (KTL): KStringView - WCHAR and CHAR strings supported

      String manipulation & conversion utilities
--*/

#pragma once

#include <algorithm>
#include <array>
#include <string>
#include <string_view>

#define K$AnsiStringTarget
#include <kstringview.proto.h>
#undef K$AnsiStringTarget
#include <kstringview.proto.h>

