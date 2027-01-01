module;

#include <opensf/guid.h>
#include <opensf/detail/guid_text.h>
#include <stduuid/uuid.h>

export module opensf.guid;
import std;

export using ::operator==;
export using ::operator!=;

export namespace opensf
{
    using ::opensf::guid;

    namespace guid_text
    {
        using ::opensf::guid_text::layout;
        using ::opensf::guid_text::format;
        using ::opensf::guid_text::parse;
    }

    guid new_guid()
    {
        thread_local std::random_device random;
        thread_local uuids::basic_uuid_random_generator generator{random};
        auto id = generator();
        // Preserve the raw uuid_generate byte order, not GUID field order.
        guid result;
        std::memcpy(&result, id.as_bytes().data(), sizeof(result));
        return result;
    }
}
