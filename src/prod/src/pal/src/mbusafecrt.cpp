// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "mbusafecrt.h"
#include "util/pal_string_util.h"
#include "DecimalPrefix.h"

PALIMPORT int __cdecl _wtoi(const WCHAR *s)
{
    return opensf::compat::decimal_prefix(Pal::utf16to8(s));
}

