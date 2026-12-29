#include <cstdio>
#include <iterator>
#include <Serialization.h>
#include <KSerializationHelper.h>

namespace
{
    struct VersionedRecord : Serialization::FabricSerializable
    {
        bool extended = false;
        LONG known = 0;
        LONG extra = 0;

        NTSTATUS Write(Serialization::IFabricSerializableStream* stream) override
        {
            auto status = stream->WriteStartType();
            if (NT_SUCCESS(status)) { status = stream->WriteInt32(known); }
            if (extended && NT_SUCCESS(status)) { status = stream->WriteInt32(extra); }
            return NT_SUCCESS(status) ? stream->WriteEndType() : status;
        }

        NTSTATUS Read(Serialization::IFabricSerializableStream* stream) override
        {
            auto status = stream->ReadStartType();
            if (NT_SUCCESS(status)) { status = stream->ReadInt32(known); }
            if (extended && NT_SUCCESS(status)) { status = stream->ReadInt32(extra); }
            return NT_SUCCESS(status) ? stream->ReadEndType() : status;
        }
    };

    bool Transfer(VersionedRecord& from, VersionedRecord& to)
    {
        Serialization::IFabricSerializableStream* raw = nullptr;
        if (!NT_SUCCESS(Serialization::FabricSerializableStream::Create(&raw))) { return false; }
        Serialization::IFabricSerializableStreamUPtr stream(raw);
        return NT_SUCCESS(stream->WriteSerializable(&from)) && NT_SUCCESS(stream->SeekToBegin()) &&
               NT_SUCCESS(stream->ReadSerializable(&to));
    }

    bool CheckStreamBuffers()
    {
        Serialization::IFabricStream* raw = nullptr;
        if (!NT_SUCCESS(Serialization::FabricStream::Create(&raw))) { return false; }
        Serialization::IFabricStreamUPtr stream(raw);
        UCHAR data[129]{};
        if (!NT_SUCCESS(stream->WriteBytes(sizeof(data), data))) { return false; }
        unsigned callbacks = 0;
        for (unsigned i = 0; i < 20; ++i)
        {
            if (!NT_SUCCESS(stream->WriteBytesNoCopy(1, data + i)) ||
                !NT_SUCCESS(stream->AddCompletionCallback([](void* state) {
                    ++*static_cast<unsigned*>(state);
                }, &callbacks))) { return false; }
        }
        size_t count = 0;
        if (stream->GetAllBuffers(nullptr, count) != K_STATUS_BUFFER_TOO_SMALL || count != 22) { return false; }
        std::vector<Serialization::FabricIOBuffer> buffers(count);
        if (!NT_SUCCESS(stream->GetAllBuffers(buffers.data(), count)) ||
            buffers[0].length != 128 || buffers[1].length != 1) { return false; }
        for (unsigned i = 0; i < 20; ++i)
        {
            Serialization::FabricIOBuffer buffer;
            if (!NT_SUCCESS(stream->ReadBytesNoCopy(i, buffer)) || buffer.buffer != data + i ||
                buffers[2 + i].buffer != buffer.buffer || buffer.length != 1) { return false; }
        }
        return NT_SUCCESS(stream->InvokeCompletionCallbacks()) && callbacks == 20;
    }

    bool CheckPointerArray()
    {
        Serialization::IFabricSerializableStream* raw = nullptr;
        if (!NT_SUCCESS(Serialization::FabricSerializableStream::Create(&raw))) { return false; }
        Serialization::IFabricSerializableStreamUPtr stream(raw);
        Serialization::KSerializationHelper helper(stream.get());
        auto& allocator = Serialization::FabricSerializationCommon::GetNonPagedKtlAllocator();
        KArray<KUniquePtr<VersionedRecord>> records(allocator, 2, 2, 100);
        if (!NT_SUCCESS(records.Status())) { return false; }
        records[0].reset(_new(WF_SERIALIZATION_TAG, allocator) VersionedRecord());
        if (!records[0]) { return false; }
        records[0]->known = 456;
        if (!NT_SUCCESS(helper.Write(records)) || !NT_SUCCESS(stream->SeekToBegin())) { return false; }
        KArray<KUniquePtr<VersionedRecord>> decoded(allocator, 0);
        return NT_SUCCESS(helper.Read(decoded)) && decoded.Count() == 2 &&
               decoded[0] && decoded[0]->known == 456 && !decoded[1];
    }
}

int main()
{
    Serialization::IFabricSerializableStream* rawStream = nullptr;
    NTSTATUS status = Serialization::FabricSerializableStream::Create(&rawStream);
    if (!NT_SUCCESS(status))
    {
        std::fprintf(stderr, "Unable to create serialization stream: %#x\n", static_cast<ULONG>(status));
        return 1;
    }

    Serialization::IFabricSerializableStreamUPtr stream(rawStream);
    GUID empty{};
    WCHAR text[] = L"SF\U0001F30D";
    static_assert(sizeof(WCHAR) == 2);
    if (!NT_SUCCESS(stream->WriteInt32(-12345)) ||
        !NT_SUCCESS(stream->WriteGuid(empty)) ||
        !NT_SUCCESS(stream->WriteString(text, std::size(text) - 1)) ||
        !NT_SUCCESS(stream->SeekToBegin()))
    {
        std::fprintf(stderr, "Failed to write or rewind serialization stream\n");
        return 1;
    }

    LONG value = 0;
    GUID guid{1, 2, 3, {4}};
    WCHAR result[std::size(text)] = {};
    ULONG count = std::size(result);
    if (!NT_SUCCESS(stream->ReadInt32(value)) || value != -12345 ||
        !NT_SUCCESS(stream->ReadGuid(guid)) || memcmp(&guid, &empty, sizeof(guid)) != 0 ||
        !NT_SUCCESS(stream->ReadString(result, count)) || count != std::size(text) - 1 ||
        memcmp(text, result, sizeof(text)) != 0)
    {
        std::fprintf(stderr, "Integer, empty GUID or UTF-16 string did not round trip\n");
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
