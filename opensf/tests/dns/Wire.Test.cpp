#include "Common/Types.h"
#include <ktl.h>
#include "Management/DnsService/src/DnsParser/BinaryReader.h"
#include "Management/DnsService/src/DnsParser/BinaryWriter.h"

import std;
import boost.ut;

int main()
{
    using namespace boost::ut;

    "DnsWire/UnalignedFieldsAndExactCapacity"_test = []
    {
        KtlSystem * system = nullptr;
        expect(NT_SUCCESS(KtlSystem::Initialize(FALSE, &system))) << fatal;
        KFinally([&] { system->Shutdown(); });
        KBuffer::SPtr buffer, output;
        auto & allocator = system->NonPagedAllocator();
        expect(NT_SUCCESS(KBuffer::Create(9, buffer, allocator))) << fatal;
        expect(NT_SUCCESS(KBuffer::Create(2, output, allocator))) << fatal;
        DNS::BinaryWriter writer(*buffer);
        expect(writer.WriteByte('a'));
        expect(writer.WriteUInt16(0x1234));
        expect(writer.WriteUInt32(0x56789abc));
        BYTE payload[]{1, 2};
        expect(!writer.WriteBytes(payload, 1, 2));
        expect(!writer.WriteBytes(nullptr, 2, 2));
        expect(writer.WriteBytes(payload, 2, 2));
        expect(!writer.WriteByte('b'));
        constexpr BYTE expected[]{'a', 0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 1, 2};
        expect(std::memcmp(buffer->GetBuffer(), expected, sizeof(expected)) == 0);

        DNS::BinaryReader reader(*buffer, buffer->QuerySize());
        USHORT shortValue = 0;
        ULONG longValue = 0;
        expect(reader.Skip(1));
        expect(!reader.Skip((std::numeric_limits<ULONG>::max)()));
        expect(reader.ReadUInt16(shortValue) && shortValue == 0x1234);
        expect(reader.ReadUInt32(longValue) && longValue == 0x56789abc);
        expect(!reader.ReadBytes(*output, 3));
        expect(reader.ReadBytes(*output, 2) && std::memcmp(output->GetBuffer(), payload, 2) == 0);
        expect(!reader.ReadUInt16(shortValue));
    };
}
