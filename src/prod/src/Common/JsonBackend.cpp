#include "Common/JsonBackend.h"
#include "Common/JsonReader.h"
#include "Common/JsonWriter.h"

import std;

namespace Common
{
    std::unique_ptr<IJsonReader, JsonRelease> CreateJsonReader(ByteBuffer const & bytes)
    {
        JsonReader::InitParams params(
            reinterpret_cast<char const *>(bytes.data()), static_cast<ULONG>(bytes.size()));
        return std::unique_ptr<IJsonReader, JsonRelease>(new JsonReader(params));
    }

    JsonOutput::JsonOutput() : writer_(new JsonWriter())
    {
    }

    JsonOutput::~JsonOutput() = default;

    IJsonWriter * JsonOutput::Writer() const
    {
        return writer_.get();
    }

    HRESULT JsonOutput::GetBytes(ByteBuffer & bytes) const
    {
        return writer_->GetBytes(bytes);
    }

    HRESULT ReadJsonString(IJsonReader & reader, std::wstring & value)
    {
        return ReadJsonString<IJsonReader>(reader, value);
    }
}
