module;

// Keep PAL runtime definitions out of the global fragment of this type-only module.
#include <internal/pal_mstypes.h>
#include <xmlnodetype.h>

export module opensf.win32types;

export using ::FILETIME;
export using ::GUID;
export using ::LARGE_INTEGER;
export using ::NET_LUID;
export using ::SYSTEMTIME;
export using ::ULONG64;
export using ::XmlNodeType;
export using enum ::XmlNodeType;
