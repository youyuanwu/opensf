#pragma once

#include <objidl.h>

// Implemented by Common/XmlLiteWriter.Linux.cpp.
EXTERN_C IStream *SHCreateMemStream(const BYTE *initial, UINT length);
