// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

// Trace pointer in text tracing
#define TextTracePtrAs(ptr, type) static_cast<void*>(const_cast<type *>(static_cast<type const*>(ptr)))
#define TextTracePtr(ptr) TextTracePtrAs(ptr, void)
#define TextTraceThisAs(type) TextTracePtrAs(this, type)
#define TextTraceThis TextTracePtr(this)

// Trace pointer in structured tracing
#define TracePtrAs(ptr, type) reinterpret_cast<uint64>(static_cast<type const*>(ptr))
#define TracePtr(ptr) TracePtrAs(ptr, void)
#define TraceThisAs(type) TracePtrAs(this, type)
#define TraceThis TracePtr(this)
