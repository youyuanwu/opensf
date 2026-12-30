// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

// bufferMax counts UTF-16 code units, including space for the terminator.
extern "C" int LoadStringResource(unsigned id, /* [out][size_is(bufferMax)] */ wchar_t* buffer, int bufferMax);

#include <inc/resourceids.h>

