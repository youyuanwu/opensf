// Compile-only ABI checks for the x64 Linux and Windows data models.
#include <midl-FabricTypes.h>

// COM overrides must agree on the underlying types, not just their sizes.
#ifdef _WIN32
_Static_assert(_Generic((HRESULT)0, long: 1, default: 0), "Windows HRESULT");
_Static_assert(_Generic((ULONG)0, unsigned long: 1, default: 0), "Windows ULONG");
_Static_assert(_Generic((DWORD)0, unsigned long: 1, default: 0), "Windows DWORD");
#else
_Static_assert(_Generic((HRESULT)0, int: 1, default: 0), "Linux HRESULT");
_Static_assert(_Generic((ULONG)0, unsigned int: 1, default: 0), "Linux ULONG");
_Static_assert(_Generic((DWORD)0, unsigned int: 1, default: 0), "Linux DWORD");
#endif

_Static_assert(sizeof(WCHAR) == 2 && sizeof(GUID) == 16 && _Alignof(GUID) == 4, "UTF-16 and GUID layout");
_Static_assert(sizeof(LONG_PTR) == sizeof(void *) && sizeof(ULONG_PTR) == sizeof(void *), "pointer widths");
_Static_assert(sizeof(SIZE_T) == sizeof(size_t), "SDK size type");
_Static_assert(sizeof(LONG64) == 8 && sizeof(ULONG64) == 8 && sizeof(UINT64) == 8, "64-bit SDK scalars");
_Static_assert(sizeof(NET_LUID) == 8 && sizeof(LARGE_INTEGER) == 8 && sizeof(ULARGE_INTEGER) == 8,
               "64-bit SDK unions");
_Static_assert(_Generic((FABRIC_SEQUENCE_NUMBER)0, int64_t: 1, default: 0), "signed sequence number");
_Static_assert(_Generic((FABRIC_NODE_INSTANCE_ID)0, uint64_t: 1, default: 0), "unsigned node instance ID");
_Static_assert(sizeof(FABRIC_NODE_ID) == 24 && offsetof(FABRIC_NODE_ID, High) == 8, "node ID layout");
_Static_assert(sizeof(FABRIC_EPOCH) == 24 && offsetof(FABRIC_EPOCH, Reserved) == 16, "epoch layout");
_Static_assert(sizeof(FABRIC_OPERATION_METADATA) == 32 &&
               offsetof(FABRIC_OPERATION_METADATA, SequenceNumber) == 8 &&
               offsetof(FABRIC_OPERATION_METADATA, AtomicGroupId) == 16, "operation metadata layout");
