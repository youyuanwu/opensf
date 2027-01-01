#include <KGuid.h>
#include <stduuid/uuid.h>

import std;

void KGuid::CreateNew()
{
    thread_local std::random_device random;
    thread_local uuids::basic_uuid_random_generator generator{random};
    auto id = generator();
    // Preserve the raw uuid_generate byte order, not GUID field order.
    std::memcpy(static_cast<opensf::guid*>(this), id.as_bytes().data(), sizeof(opensf::guid));
}
