#include <ktl.h>
#include <Unknwn.h>
#include <uuid/uuid.h>

EXTERN_GUID(IID_IUnknown, 0x00000000, 0x0000, 0x0000, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46);

void KGuid::CreateNew()
{
    static_assert(sizeof(KGuid) == sizeof(uuid_t));
    uuid_generate(reinterpret_cast<unsigned char*>(this));
}
