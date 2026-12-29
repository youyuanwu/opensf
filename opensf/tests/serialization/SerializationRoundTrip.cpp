#include <cstdio>
#include <iterator>
#include <Serialization.h>
#include <KSerializationHelper.h>

namespace
{
    struct VersionedRecord : Serialization::FabricSerializable
    {
        bool extended = false;
        std::int32_t known = 0;
        std::int32_t extra = 0;

        ktl::StatusCode Write(Serialization::IFabricSerializableStream* stream) override
        {
            auto status = stream->WriteStartType();
            if (ktl::status::succeeded(status)) { status = stream->WriteInt32(known); }
            if (extended && ktl::status::succeeded(status)) { status = stream->WriteInt32(extra); }
            return ktl::status::succeeded(status) ? stream->WriteEndType() : status;
        }

        ktl::StatusCode Read(Serialization::IFabricSerializableStream* stream) override
        {
            auto status = stream->ReadStartType();
            if (ktl::status::succeeded(status)) { status = stream->ReadInt32(known); }
            if (extended && ktl::status::succeeded(status)) { status = stream->ReadInt32(extra); }
            return ktl::status::succeeded(status) ? stream->ReadEndType() : status;
        }
    };

    bool Transfer(VersionedRecord& from, VersionedRecord& to)
    {
        Serialization::IFabricSerializableStream* raw = nullptr;
        if (!ktl::status::succeeded(Serialization::FabricSerializableStream::Create(&raw))) { return false; }
        Serialization::IFabricSerializableStreamUPtr stream(raw);
        return ktl::status::succeeded(stream->WriteSerializable(&from)) && ktl::status::succeeded(stream->SeekToBegin()) &&
               ktl::status::succeeded(stream->ReadSerializable(&to));
    }

    bool CheckStreamBuffers()
    {
        Serialization::IFabricStream* raw = nullptr;
        if (!ktl::status::succeeded(Serialization::FabricStream::Create(&raw))) { return false; }
        Serialization::IFabricStreamUPtr stream(raw);
        std::uint8_t data[129]{};
        if (!ktl::status::succeeded(stream->WriteBytes(sizeof(data), data))) { return false; }
        unsigned callbacks = 0;
        for (unsigned i = 0; i < 20; ++i)
        {
            if (!ktl::status::succeeded(stream->WriteBytesNoCopy(1, data + i)) ||
                !ktl::status::succeeded(stream->AddCompletionCallback([](void* state) {
                    ++*static_cast<unsigned*>(state);
                }, &callbacks))) { return false; }
        }
        size_t count = 0;
        if (stream->GetAllBuffers(nullptr, count) != K_STATUS_BUFFER_TOO_SMALL || count != 22) { return false; }
        std::vector<Serialization::FabricIOBuffer> buffers(count);
        if (!ktl::status::succeeded(stream->GetAllBuffers(buffers.data(), count)) ||
            buffers[0].length != 128 || buffers[1].length != 1) { return false; }
        for (unsigned i = 0; i < 20; ++i)
        {
            Serialization::FabricIOBuffer buffer;
            if (!ktl::status::succeeded(stream->ReadBytesNoCopy(i, buffer)) || buffer.buffer != data + i ||
                buffers[2 + i].buffer != buffer.buffer || buffer.length != 1) { return false; }
        }
        return ktl::status::succeeded(stream->InvokeCompletionCallbacks()) && callbacks == 20;
    }

    bool CheckPointerArray()
    {
        Serialization::IFabricSerializableStream* raw = nullptr;
        if (!ktl::status::succeeded(Serialization::FabricSerializableStream::Create(&raw))) { return false; }
        Serialization::IFabricSerializableStreamUPtr stream(raw);
        Serialization::KSerializationHelper helper(stream.get());
        auto& allocator = Serialization::FabricSerializationCommon::GetNonPagedKtlAllocator();
        KArray<KUniquePtr<VersionedRecord>> records(allocator, 2, 2, 100);
        if (!ktl::status::succeeded(records.Status())) { return false; }
        records[0].reset(_new(WF_SERIALIZATION_TAG, allocator) VersionedRecord());
        if (!records[0]) { return false; }
        records[0]->known = 456;
        if (!ktl::status::succeeded(helper.Write(records)) || !ktl::status::succeeded(stream->SeekToBegin())) { return false; }
        KArray<KUniquePtr<VersionedRecord>> decoded(allocator, 0);
        return ktl::status::succeeded(helper.Read(decoded)) && decoded.Count() == 2 &&
               decoded[0] && decoded[0]->known == 456 && !decoded[1];
    }
}

int main()
{
    Serialization::IFabricSerializableStream* rawStream = nullptr;
    ktl::StatusCode status = Serialization::FabricSerializableStream::Create(&rawStream);
    if (!ktl::status::succeeded(status))
    {
        std::fprintf(stderr, "Unable to create serialization stream: %#x\n", static_cast<unsigned>(status));
        return 1;
    }

    Serialization::IFabricSerializableStreamUPtr stream(rawStream);
    opensf::guid empty{};
    constexpr opensf::guid nonempty{0x0123abcd, 0x45ef, 0x6789, {0x80, 9, 0xab, 0xcd, 0xef, 1, 0x23, 0x45}};
    opensf::utf16::code_unit text[] = L"SF\U0001F30D";
    static_assert(sizeof(opensf::utf16::code_unit) == 2);
    if (!ktl::status::succeeded(stream->WriteInt32(-12345)) ||
        !ktl::status::succeeded(stream->WriteGuid(empty)) ||
        !ktl::status::succeeded(stream->WriteGuid(nonempty)) ||
        !ktl::status::succeeded(stream->WriteString(text, std::size(text) - 1)) ||
        !ktl::status::succeeded(stream->SeekToBegin()))
    {
        std::fprintf(stderr, "Failed to write or rewind serialization stream\n");
        return 1;
    }

    std::int32_t value = 0;
    opensf::guid guid{1, 2, 3, {4}};
    opensf::utf16::code_unit result[std::size(text)] = {};
    std::uint32_t count = std::size(result);
    if (!ktl::status::succeeded(stream->ReadInt32(value)) || value != -12345 ||
        !ktl::status::succeeded(stream->ReadGuid(guid)) || guid != empty ||
        !ktl::status::succeeded(stream->ReadGuid(guid)) || guid != nonempty ||
        !ktl::status::succeeded(stream->ReadString(result, count)) || count != std::size(text) - 1 ||
        memcmp(text, result, sizeof(text)) != 0)
    {
        std::fprintf(stderr, "Integer, GUID or UTF-16 string did not round trip\n");
        return 1;
    }
    VersionedRecord newer, older, restored;
    newer.extended = restored.extended = true;
    newer.known = 17;
    newer.extra = -73;
    if (!Transfer(newer, older) || older.known != 17) { return 1; }
    auto copy = older;
    older.ClearUnknownData();
    copy.known = 42;
    if (!Transfer(copy, restored) || restored.known != 42 || restored.extra != -73)
    {
        std::fprintf(stderr, "An older reader lost a trailing field while copying and forwarding a record\n");
        return 1;
    }
    if (!CheckStreamBuffers())
    {
        std::fprintf(stderr, "Stream lost block lengths, borrowed extensions or callbacks\n");
        return 1;
    }
    if (!CheckPointerArray())
    {
        std::fprintf(stderr, "Owning pointer array did not preserve its record and null entry\n");
        return 1;
    }
    return 0;
}
