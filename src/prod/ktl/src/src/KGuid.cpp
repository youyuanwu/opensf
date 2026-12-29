#include <ktl.h>
#include <uuid/uuid.h>

// Preserve the SDK's weak C symbol without importing the COM interface.
extern "C" __attribute__((weak)) const opensf::guid IID_IUnknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

void KGuid::CreateNew()
{
    static_assert(sizeof(KGuid) == sizeof(uuid_t));
    uuid_generate(reinterpret_cast<unsigned char*>(this));
}
