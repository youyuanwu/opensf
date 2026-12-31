#include "data/utilities/OperationTypes.h"
#include "data/utilities/FileTypes.h"
#include <KComAdapter.h>

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using namespace Data::Utilities;

    void WithAllocator(auto test)
    {
        KtlSystem * system = nullptr;
        expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
        KFinally([&] { system->Shutdown(); });
        test(system->NonPagedAllocator());
    }

    const suite<"BufferOperations"> tests = []
    {
        "BufferOperations/ManagedCopyIntegersAreLittleEndian"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                constexpr std::int32_t version = -2;
                constexpr std::int64_t provider = INT64_MIN + 0x89abcdef;
                BinaryWriter writer(allocator);
                expect(writer.WriteInBytes(version) == STATUS_SUCCESS) << fatal;
                expect(writer.WriteInBytes(provider) == STATUS_SUCCESS) << fatal;
                constexpr std::uint8_t expected[] = {
                    0xfe, 0xff, 0xff, 0xff, 0xef, 0xcd, 0xab, 0x89, 0, 0, 0, 0x80};
                auto buffer = writer.GetBuffer(0);
                expect(buffer->QuerySize() == sizeof(expected)) << fatal;
                expect(std::memcmp(buffer->GetBuffer(), expected, sizeof(expected)) == 0);

                BinaryReader reader(*buffer, allocator);
                std::int32_t decodedVersion = 0;
                std::int64_t decodedProvider = 0;
                expect(reader.ReadByBytes(decodedVersion) == STATUS_SUCCESS && decodedVersion == version);
                expect(reader.ReadByBytes(decodedProvider) == STATUS_SUCCESS && decodedProvider == provider);
                reader.Position = sizeof(version) + 1;
                expect(!ktl::status::succeeded(reader.ReadByBytes(decodedProvider)));
                expect(decodedProvider == provider);
            });
        };

        "BufferOperations/UnalignedFileChecksum"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                constexpr std::uint8_t payload[]{1, 2, 3};
                BinaryWriter writer(allocator);
                for (auto value : payload) { writer.Write(value); }
                writer.Write(CRC64::ToCRC64(std::as_bytes(std::span(payload)).data(), 0, sizeof(payload)));
                auto bytes = writer.GetBuffer(0);
                MemoryStream::SPtr stream;
                BlockHandle::SPtr handle;
                expect(MemoryStream::Create(*bytes, allocator, stream) == STATUS_SUCCESS) << fatal;
                expect(BlockHandle::Create(0, sizeof(payload), allocator, handle) == STATUS_SUCCESS) << fatal;

                using Block = FileBlock<std::uint8_t>;
                Block::DeserializerFunc read(+[](BinaryReader& reader, BlockHandle const&, KAllocator&) {
                    std::uint8_t first;
                    reader.Read(first);
                    return first;
                });
                auto load = [&] {
                    return ktl::SyncAwait(Block::ReadBlockAsync(*stream, *handle, read, allocator, ktl::CancellationToken::None));
                };
                expect(load() == payload[0]);
                static_cast<std::byte*>(bytes->GetBuffer())[sizeof(payload)] ^= std::byte{1};
                try
                {
                    load();
                    expect(false) << "Expected a checksum mismatch";
                }
                catch (ktl::Exception const& error)
                {
                    expect(error.GetStatus() == STATUS_INTERNAL_DB_CORRUPTION);
                }
            });
        };

        "BufferOperations/StringLengthsAndTerminators"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                KStringView text(L"A\U0001F30D");
                BinaryWriter writer(allocator);
                writer.Write(text, Encoding::UTF8);
                writer.Write(text, Encoding::UTF16);
                writer.Write(KStringViewA("end"));
                writer.Write(KStringView(L""), Encoding::UTF16);
                auto buffer = writer.GetBuffer(0);
                constexpr std::uint8_t expected[] = {
                    5, 'A', 0xf0, 0x9f, 0x8c, 0x8d,
                    3, 'A', 0, 0x3c, 0xd8, 0x0d, 0xdf,
                    3, 'e', 'n', 'd', 0};
                expect(buffer->QuerySize() == sizeof(expected)) << fatal;
                expect(std::memcmp(buffer->GetBuffer(), expected, sizeof(expected)) == 0);

                BinaryReader reader(*buffer, allocator);
                KString::SPtr wide;
                for (auto encoding : {Encoding::UTF8, Encoding::UTF16})
                {
                    reader.Read(wide, encoding);
                    expect(wide->IsNullTerminated() && wide->Compare(text) == 0);
                }
                KStringA::SPtr narrow;
                reader.Read(narrow);
                expect(narrow->IsNullTerminated() && narrow->Compare(KStringViewA("end")) == 0);
                reader.Read(wide, Encoding::UTF16);
                expect(wide->IsNullTerminated() && wide->Length() == 0);
                expect(reader.Position == reader.Length);
            });
        };

        "BufferOperations/TruncatedWideStringDoesNotReplaceOutput"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                BinaryWriter writer(allocator);
                writer.Write(KStringView(L"ab"), Encoding::UTF16);
                auto buffer = writer.GetBuffer(0, writer.Position - 1);
                BinaryReader reader(*buffer, allocator);
                KString::SPtr output;
                try
                {
                    reader.Read(output, Encoding::UTF16);
                    expect(false) << "Expected a short read";
                }
                catch (ktl::Exception const & error)
                {
                    expect(error.GetStatus() == K_STATUS_COULD_NOT_READ_STREAM);
                }
                expect(!output);
            });
        };

        "BufferOperations/CopyBatchDoesNotRelocateEveryRecord"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                KBuffer::SPtr payload;
                expect(ktl::status::succeeded(KBuffer::Create(1, payload, allocator))) << fatal;
                auto record = OperationData::Create(allocator);
                for (int i = 0; i < 4; ++i) { record->Append(*payload); }

                auto batch = OperationData::Create(allocator);
                batch->Append(*record);
                unsigned relocations = 0;
                for (int i = 1; i < 1024; ++i)
                {
                    auto before = reinterpret_cast<std::uintptr_t>(std::addressof((*batch)[0]));
                    batch->Append(*record);
                    if (before != reinterpret_cast<std::uintptr_t>(std::addressof((*batch)[0]))) { ++relocations; }
                }
                expect(relocations < 64) << "Repeated appends must not reserve exact capacity per record";
                expect(batch->BufferCount == 4096 && (*batch)[4095].RawPtr() == payload.RawPtr());
            });
        };

        "BufferOperations/OperationDataPreservesEmptySegmentsAndWireLengths"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                KBuffer::SPtr empty, bytes;
                expect(ktl::status::succeeded(KBuffer::Create(0, empty, allocator))) << fatal;
                expect(ktl::status::succeeded(KBuffer::Create(3, bytes, allocator))) << fatal;
                std::memcpy(bytes->GetBuffer(), "abc", 3);
                auto input = OperationData::Create(allocator);
                input->Append(*bytes);
                input->InsertAt0(*empty);
                input->Append(*input);
                auto slice = OperationData::Create(*input, 1, 2, allocator);
                input.Reset();
                expect(slice->BufferCount == 2 && (*slice)[0].RawPtr() == bytes.RawPtr()) << fatal;
                expect((*slice)[1]->QuerySize() == 0);

                BinaryWriter writer(allocator);
                auto encoded = OperationData::Create(allocator);
                OperationData::Serialize(writer, nullptr, *encoded);
                OperationData::Serialize(writer, slice.RawPtr(), *encoded);
                expect(encoded->BufferCount == 5) << fatal;
                expect((*encoded)[3].RawPtr() == bytes.RawPtr());
                constexpr std::uint8_t expected[] = {255,255,255,255, 2,0,0,0, 3,0,0,0, 'a','b','c', 0,0,0,0};
                std::vector<std::byte> flat;
                for (std::uint32_t i = 0; i < encoded->BufferCount; ++i)
                {
                    auto const& buffer = (*encoded)[i];
                    auto first = static_cast<std::byte const*>(buffer->GetBuffer());
                    flat.insert(flat.end(), first, first + buffer->QuerySize());
                }
                expect(std::ranges::equal(flat, std::as_bytes(std::span(expected))));
                int index = -1;
                expect(!OperationData::DeSerialize(*encoded, index, allocator));
                auto decoded = OperationData::DeSerialize(*encoded, index, allocator);
                expect(index == 4 && decoded->BufferCount == 2) << fatal;
                expect((*decoded)[0].RawPtr() == bytes.RawPtr() && (*decoded)[1]->QuerySize() == 0);
                KBuffer::SPtr contiguous;
                expect(ktl::status::succeeded(KBuffer::Create(sizeof(expected), contiguous, allocator))) << fatal;
                std::memcpy(contiguous->GetBuffer(), expected, sizeof(expected));
                BinaryReader wire(*contiguous, allocator);
                expect(!OperationData::DeSerialize(wire, allocator));
                decoded = OperationData::DeSerialize(wire, allocator);
                expect(decoded->BufferCount == 2 && wire.Position == sizeof(expected)) << fatal;
                expect((*decoded)[1]->QuerySize() == 0 && std::memcmp((*decoded)[0]->GetBuffer(), "abc", 3) == 0);
            });
        };

        "BufferOperations/HashBucketsAfterGrowthAndClear"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                using Table = ConcurrentHashTable<std::uint32_t, std::uint32_t>;
                Table::SPtr table;
                expect(ktl::status::succeeded(Table::Create(K_DefaultHashFunction, 4, allocator, table))) << fatal;
                for (std::uint32_t i = 0; i < 100; ++i) table->Add(i, i + 1);
                std::uint32_t value = 0;
                expect(table->TryGetValue(42, value) && value == 43);
                table->Clear();
                expect(table->Count == 0 && !table->ContainsKey(42));
                expect(table->TryAdd(42, 99) && table->TryGetValue(42, value) && value == 99);
            });
        };

        "BufferOperations/HashEnumeratorReleasesStripes"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                using Table = ConcurrentHashTable<std::uint32_t, std::uint32_t>;
                for (std::uint32_t stripes : {1u, 4u})
                {
                    Table::SPtr table;
                    expect(ktl::status::succeeded(Table::Create(K_DefaultHashFunction, stripes, allocator, table))) << fatal;
                    for (std::uint32_t i = 0; i < 100; ++i) { table->Add(i, i + 1); }
                    {
                        auto cursor = table->GetEnumerator();
                        std::uint32_t count = 0;
                        while (cursor->MoveNext()) { ++count; }
                        expect(count == 100u);
                    }
                    table->Clear();
                    expect(table->TryAdd(1, 2));
                }
            });
        };

        "BufferOperations/ComStatusPreservesUnmappedFailures"_test = []
        {
            using Ktl::Com::KComUtility;
            expect(KComUtility::ToHRESULT(STATUS_CANCELLED) == E_ABORT);
            expect(KComUtility::ToHRESULT(STATUS_ACCESS_VIOLATION) == static_cast<HRESULT>(STATUS_ACCESS_VIOLATION));
            expect(KComUtility::ToHRESULT(STATUS_PENDING) == opensf::win32::FromNt(STATUS_PENDING));
        };

        "BufferOperations/ComProxyOwnsCopiesAndAcceptsEmptySegments"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                BYTE bytes[]{1, 2};
                FABRIC_OPERATION_DATA_BUFFER buffers[]{{2, bytes}, {0, nullptr}};
                OperationData::CSPtr copy;
                expect(ktl::status::succeeded(ComProxyOperationData::Create(2, buffers, allocator, copy))) << fatal;
                bytes[0] = 3;
                expect(copy->BufferCount == 2 && (*copy)[1]->QuerySize() == 0);
                expect(static_cast<BYTE const *>((*copy)[0]->GetBuffer())[0] == 1);
                buffers[1].BufferSize = 1;
                expect(ComProxyOperationData::Create(2, buffers, allocator, copy) == STATUS_ACCESS_VIOLATION);
            });
        };

        "BufferOperations/ComBufferRetainsAndMutatesBackingBytes"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                struct Backing
                {
                    ULONG references = 1;
                    BYTE bytes[4]{1, 2, 3, 4};
                    ULONG AddRef() { return ++references; }
                    ULONG Release() { return --references; }
                    HRESULT GetBytes(ULONG * count, BYTE const ** data)
                    {
                        *count = sizeof(bytes);
                        *data = bytes;
                        return S_OK;
                    }
                } backing;

                KBuffer::SPtr alias;
                expect(Ktl::Com::KComBuffer<Backing>::Create(allocator, backing, alias) == STATUS_SUCCESS) << fatal;
                expect(backing.references == 2 && alias->GetBuffer() == backing.bytes);
                alias->Move(1, 0, 3);
                alias->Zero(1, 1);
                expect(std::ranges::equal(backing.bytes, std::array<BYTE, 4>{1, 0, 2, 3}));
                KBuffer::SPtr copy;
                expect(KBuffer::Create(4, copy, allocator) == STATUS_SUCCESS) << fatal;
                copy->CopyFrom(0, *alias, 0, 4);
                expect(*alias == *copy);
                alias->Zero();
                expect(*alias != *copy);
                alias = nullptr;
                expect(backing.references == 1);
            });
        };

        "BufferOperations/ComAliasOverlappingMoveAndZero"_test = []
        {
            WithAllocator([](KAllocator & allocator) {
                KBuffer::SPtr storage;
                expect(ktl::status::succeeded(KBuffer::Create(6, storage, allocator))) << fatal;
                auto bytes = static_cast<std::byte *>(storage->GetBuffer());
                std::memcpy(bytes, "abcdef", 6);
                KArray<KBuffer::SPtr> buffers(allocator);
                expect(ktl::status::succeeded(buffers.Append(storage))) << fatal;
                expect(ktl::status::succeeded(buffers.Append(nullptr))) << fatal;
                Common::ComPointer<IFabricOperationData> data;
                expect(SUCCEEDED(Ktl::Com::FabricOperationDataKArray::Create(buffers, data.InitializationAddress()))) << fatal;
                Ktl::Com::KFabricOperationDataArray aliases(allocator, *data.GetRawPointer());
                expect(ktl::status::succeeded(aliases.Status())) << fatal;
                aliases[0]->Move(2, 0, 4);
                expect(std::memcmp(bytes, "ababcd", 6) == 0);
                aliases[0]->Move(0, 2, 4);
                aliases[0]->Zero(1, 3);
                expect(std::memcmp(bytes, "a\0\0\0cd", 6) == 0);
                aliases[0]->Zero();
                expect(std::memcmp(bytes, "\0\0\0\0\0\0", 6) == 0);
                aliases[1]->Move(0, 0, 0);
                aliases[1]->Zero();
                expect(aliases[1]->GetBuffer() == nullptr);
            });
        };
    };
}
