#include <Serialization.h>
#include <KSerializationHelper.h>

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using ktl::status::succeeded;

    struct VersionedRecord : Serialization::FabricSerializable
    {
        bool extended = false;
        std::int32_t known = 0;
        std::int32_t extra = 0;

        ktl::StatusCode Write(Serialization::IFabricSerializableStream* stream) override
        {
            auto status = stream->WriteStartType();
            if (succeeded(status)) { status = stream->WriteInt32(known); }
            if (extended && succeeded(status)) { status = stream->WriteInt32(extra); }
            return succeeded(status) ? stream->WriteEndType() : status;
        }

        ktl::StatusCode Read(Serialization::IFabricSerializableStream* stream) override
        {
            auto status = stream->ReadStartType();
            if (succeeded(status)) { status = stream->ReadInt32(known); }
            if (extended && succeeded(status)) { status = stream->ReadInt32(extra); }
            return succeeded(status) ? stream->ReadEndType() : status;
        }
    };

    Serialization::IFabricSerializableStreamUPtr CreateStream()
    {
        Serialization::IFabricSerializableStream* raw = nullptr;
        expect(succeeded(Serialization::FabricSerializableStream::Create(&raw))) << fatal;
        return Serialization::IFabricSerializableStreamUPtr(raw);
    }

    void Transfer(Serialization::IFabricSerializable& from, Serialization::IFabricSerializable& to)
    {
        auto stream = CreateStream();
        expect(succeeded(stream->WriteSerializable(&from))) << fatal;
        expect(succeeded(stream->SeekToBegin())) << fatal;
        expect(succeeded(stream->ReadSerializable(&to))) << fatal;
    }

    void CheckWireFormat()
    {
        auto stream = CreateStream();
        constexpr opensf::guid nonempty{0x0123abcd, 0x45ef, 0x6789, {0x80, 9, 0xab, 0xcd, 0xef, 1, 0x23, 0x45}};
        opensf::utf16::code_unit text[] = L"SF\0\U0001F30D";
        static_assert(sizeof(opensf::utf16::code_unit) == 2);
        expect(succeeded(stream->WriteInt32(-12345))) << fatal;
        expect(succeeded(stream->WriteGuid({}))) << fatal;
        expect(succeeded(stream->WriteGuid(nonempty))) << fatal;
        expect(succeeded(stream->WriteString(text, std::size(text) - 1))) << fatal;

        constexpr std::uint8_t expected[] = {
            0x07, 0xff, 0x9f, 0x47, // Signed, compressed Int32.
            0x4c,                   // Empty GUID.
            0x0c, 0xcd, 0xab, 0x23, 0x01, 0xef, 0x45, 0x89, 0x67,
            0x80, 0x09, 0xab, 0xcd, 0xef, 0x01, 0x23, 0x45,
            0x8d, 0x05, 0x53, 0, 0x46, 0, 0, 0, 0x3c, 0xd8, 0x0d, 0xdf};
        Serialization::FabricIOBuffer buffer;
        std::size_t buffers = 1;
        expect(succeeded(stream->GetAllBuffers(&buffer, buffers))) << fatal;
        expect(buffers == 1 && buffer.length == sizeof(expected)) << fatal;
        expect(std::memcmp(buffer.buffer, expected, sizeof(expected)) == 0);

        expect(succeeded(stream->SeekToBegin())) << fatal;
        std::int32_t value = 0;
        opensf::guid guid = nonempty;
        opensf::utf16::code_unit result[std::size(text)]{};
        std::uint32_t count = std::size(result);
        expect(succeeded(stream->ReadInt32(value)) && value == -12345);
        expect(succeeded(stream->ReadGuid(guid)) && guid == opensf::guid{});
        expect(succeeded(stream->ReadGuid(guid)) && guid == nonempty);
        expect(succeeded(stream->ReadString(result, count))) << fatal;
        expect(count == std::size(text) - 1 && std::memcmp(text, result, sizeof(text)) == 0);
    }

    void CheckStreamBuffers()
    {
        std::byte data[129]{};
        unsigned callbacks = 0;
        Serialization::IFabricStream* raw = nullptr;
        expect(succeeded(Serialization::FabricStream::Create(&raw))) << fatal;
        Serialization::IFabricStreamUPtr stream(raw);
        expect(succeeded(stream->WriteBytes(sizeof(data), data))) << fatal;
        for (unsigned i = 0; i < 20; ++i)
        {
            expect(succeeded(stream->WriteBytesNoCopy(1, data + i))) << fatal;
            expect(succeeded(stream->AddCompletionCallback([](void* state) {
                ++*static_cast<unsigned*>(state);
            }, &callbacks))) << fatal;
        }
        std::size_t count = 0;
        expect(stream->GetAllBuffers(nullptr, count) == K_STATUS_BUFFER_TOO_SMALL && count == 22) << fatal;
        std::vector<Serialization::FabricIOBuffer> buffers(count);
        expect(succeeded(stream->GetAllBuffers(buffers.data(), count)) && count == 22) << fatal;
        expect(buffers[0].length == 128 && buffers[1].length == 1);
        for (unsigned i = 0; i < 20; ++i)
        {
            Serialization::FabricIOBuffer buffer;
            expect(succeeded(stream->ReadBytesNoCopy(i, buffer))) << fatal;
            expect(buffer.buffer == data + i && buffers[2 + i].buffer == buffer.buffer && buffer.length == 1);
        }
        expect(succeeded(stream->InvokeCompletionCallbacks()) && callbacks == 20);
    }

    void CheckPointerArray()
    {
        auto stream = CreateStream();
        Serialization::KSerializationHelper helper(stream.get());
        auto& allocator = Serialization::FabricSerializationCommon::GetNonPagedKtlAllocator();
        KArray<KUniquePtr<VersionedRecord>> records(allocator, 2, 2, 100);
        expect(succeeded(records.Status())) << fatal;
        records[0].reset(new (WF_SERIALIZATION_TAG, allocator) VersionedRecord());
        expect(records[0].get() != nullptr) << fatal;
        records[0]->known = 456;
        expect(succeeded(helper.Write(records))) << fatal;
        expect(succeeded(stream->SeekToBegin())) << fatal;
        KArray<KUniquePtr<VersionedRecord>> decoded(allocator, 0);
        expect(succeeded(helper.Read(decoded)) && decoded.Count() == 2) << fatal;
        expect(decoded[0] && decoded[0]->known == 456 && !decoded[1]);
    }
}

int main(int argc, char const** argv)
{
    using namespace boost::ut;
    // Register after the module's runner has initialized on Windows.
    const suite<"Serialization"> tests = []
    {
        "Serialization/WireFormat"_test = [] { CheckWireFormat(); };
        "Serialization/StreamBuffers"_test = [] { CheckStreamBuffers(); };
        "Serialization/PointerArray"_test = [] { CheckPointerArray(); };

        "Serialization/CoreChannel"_test = []
        {
            auto& allocator = Serialization::FabricSerializationCommon::GetPagedKtlAllocator();
            KMemChannel::UPtr channel(new (WF_SERIALIZATION_TAG, allocator) KMemChannel(allocator));
            expect(channel != nullptr) << fatal;
            Serialization::IFabricStream* raw = nullptr;
            expect(Serialization::FabricStream::Create(&raw, std::move(channel)) == ktl::status::internal_error);
            expect(channel && !raw) << fatal;

            std::byte bytes[]{std::byte{1}, std::byte{2}};
            expect(succeeded(channel->CaptureBorrowed(bytes))) << fatal;
            expect(succeeded(Serialization::FabricStream::Create(&raw, std::move(channel)))) << fatal;
            Serialization::IFabricStreamUPtr stream(raw);
            expect(!channel && stream) << fatal;
            Serialization::FabricIOBuffer buffer;
            std::size_t count = 1;
            expect(succeeded(stream->GetAllBuffers(&buffer, count))) << fatal;
            expect(count == 1 && buffer.buffer == bytes && buffer.length == sizeof(bytes));
        };

        "Serialization/ForwardUnknownFields"_test = []
        {
            VersionedRecord newer, older, restored;
            newer.extended = restored.extended = true;
            newer.known = 17;
            newer.extra = -73;
            Transfer(newer, older);
            expect(older.known == 17);
            auto copy = older;
            older.ClearUnknownData();
            copy.known = 42;
            Transfer(copy, restored);
            expect(restored.known == 42 && restored.extra == -73);
        };

        "Serialization/NoCopyIndices"_test = []
        {
            struct Record : Serialization::FabricSerializable
            {
                Serialization::FabricIOBuffer buffers[2];

                ktl::StatusCode Write(Serialization::IFabricSerializableStream* stream) override
                {
                    auto status = stream->WriteStartType();
                    if (succeeded(status)) { status = stream->WriteByteArrayNoCopy(buffers, 2, 0); }
                    return succeeded(status) ? stream->WriteEndType() : status;
                }

                ktl::StatusCode Read(Serialization::IFabricSerializableStream* stream) override
                {
                    std::uint32_t count = 2;
                    auto status = stream->ReadStartType();
                    if (succeeded(status)) { status = stream->ReadByteArrayNoCopy(buffers, count); }
                    return succeeded(status) ? stream->ReadEndType() : status;
                }
            };

            std::byte data[3]{};
            Record source, decoded;
            source.buffers[0] = {data, 1};
            source.buffers[1] = {data + 1, 2};
            Transfer(source, decoded);
            expect(decoded.buffers[0].buffer == data && decoded.buffers[0].length == 1);
            expect(decoded.buffers[1].buffer == data + 1 && decoded.buffers[1].length == 2);
        };
    };

    return boost::ut::cfg<boost::ut::override>.run({.argc = argc, .argv = argv});
}
