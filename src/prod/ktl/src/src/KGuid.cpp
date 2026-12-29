#include <ktl.h>
#include <uuid/uuid.h>

void KGuid::CreateNew()
{
    static_assert(sizeof(KGuid) == sizeof(uuid_t));
    uuid_generate(reinterpret_cast<unsigned char*>(this));
}
