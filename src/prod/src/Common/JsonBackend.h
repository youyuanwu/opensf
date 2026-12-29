#pragma once

#include "Common/ByteBufferTypes.h"
#include "Common/Win32Types.h"
#if defined(OPENSF_IMPORT_FABRIC_TYPES)
import opensf.common.json.interfaces;
#else
#include "Common/JsonInterface.h"
#endif

namespace Common
{
    struct JsonRelease
    {
        template<class T>
        void operator()(T * object) const { object->Release(); }
    };

    class JsonWriter;

    class JsonOutput
    {
    public:
        JsonOutput();
        ~JsonOutput();
        IJsonWriter * Writer() const;
        SfResult GetBytes(ByteBuffer & bytes) const;

    private:
        std::unique_ptr<JsonWriter, JsonRelease> writer_;
    };

    std::unique_ptr<IJsonReader, JsonRelease> CreateJsonReader(ByteBuffer const & bytes);
    SfResult ReadJsonString(IJsonReader & reader, std::wstring & value);
}
