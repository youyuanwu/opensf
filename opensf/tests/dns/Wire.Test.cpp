#include "Management/DnsService/src/DnsParserTypes.h"
#include "Management/DnsService/src/DnsParser/DnsQuestionRecord.h"
#include "Management/DnsService/src/DnsParser/DnsAnswerRecordTxt.h"

import std;
import boost.ut;

int main()
{
    using namespace boost::ut;
    using namespace DNS;

    KtlSystem * system = nullptr;
    expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
    KFinally([&] { system->Shutdown(); });
    auto & allocator = system->NonPagedAllocator();

    "DnsWire/UnalignedFieldsAndExactCapacity"_test = [&]
    {
        KBuffer::SPtr buffer, output;
        expect(ktl::status::succeeded(KBuffer::Create(9, buffer, allocator))) << fatal;
        expect(ktl::status::succeeded(KBuffer::Create(2, output, allocator))) << fatal;
        DNS::BinaryWriter writer(*buffer);
        expect(writer.WriteByte('a'));
        expect(writer.WriteUInt16(0x1234));
        expect(writer.WriteUInt32(0x56789abc));
        std::byte payload[]{std::byte{1}, std::byte{2}};
        expect(!writer.WriteBytes(payload, 1, 2));
        expect(!writer.WriteBytes(nullptr, 2, 2));
        expect(writer.WriteBytes(payload, 2, 2));
        expect(!writer.WriteByte('b'));
        constexpr std::uint8_t expected[]{'a', 0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 1, 2};
        expect(std::memcmp(buffer->GetBuffer(), expected, sizeof(expected)) == 0);

        DNS::BinaryReader reader(*buffer, buffer->QuerySize());
        std::uint16_t shortValue = 0;
        std::uint32_t longValue = 0;
        expect(reader.Skip(1));
        expect(!reader.Skip((std::numeric_limits<std::uint32_t>::max)()));
        expect(reader.ReadUInt16(shortValue) && shortValue == 0x1234);
        expect(reader.ReadUInt32(longValue) && longValue == 0x56789abc);
        expect(!reader.ReadBytes(*output, 3));
        expect(reader.ReadBytes(*output, 2) && std::memcmp(output->GetBuffer(), payload, 2) == 0);
        expect(!reader.ReadUInt16(shortValue));
    };

    "DnsWire/FullWidthRecordsAndPayloadSize"_test = [&]
    {
        IDnsParser::SPtr parser;
        CreateDnsParser(parser, allocator);
        auto name = KString::Create(L"x", allocator);
        auto message = parser->CreateQuestionMessage(0xfedc, *name, DnsRecordTypeAll);
        message->SetFlags(0x8180);
        auto & question = *message->Questions()[0];
        expect(ktl::status::succeeded(message->Answers().Append(parser->CreateRecordA(question, 0xc0000201)))) << fatal;
        expect(ktl::status::succeeded(message->Answers().Append(parser->CreateRecordSrv(question, *name, UINT16_MAX)))) << fatal;

        KBuffer::SPtr buffer;
        expect(ktl::status::succeeded(KBuffer::Create(65536, buffer, allocator))) << fatal;
        std::uint32_t written = 0;
        expect(parser->Serialize(*buffer, written, *message, 0x89abcdef)) << fatal;
        constexpr std::uint8_t expected[]{
            0xfe, 0xdc, 0x81, 0x80, 0, 1, 0, 2, 0, 0, 0, 1,
            1, 'x', 0, 0, 255, 0, 1,
            1, 'x', 0, 0, 1, 0, 1, 0x89, 0xab, 0xcd, 0xef, 0, 4, 192, 0, 2, 1,
            1, 'x', 0, 0, 33, 0, 1, 0x89, 0xab, 0xcd, 0xef, 0, 9, 0, 0, 0, 0, 255, 255, 1, 'x', 0,
            0, 0, 41, 255, 255, 0, 0, 0, 0, 0, 0};
        expect(written == sizeof(expected)) << fatal;
        expect(std::memcmp(buffer->GetBuffer(), expected, sizeof(expected)) == 0);

        IDnsMessage::SPtr decoded;
        expect(parser->Deserialize(decoded, *buffer, written)) << fatal;
        expect(decoded->Id() == 0xfedc && decoded->Flags() == 0x8180);
        expect(decoded->Answers().Count() == 1) << fatal;
        expect(*static_cast<std::uint32_t*>(decoded->Answers()[0]->ValuePtr()) == 0xc0000201);
    };

    "DnsWire/RejectsCountOverflowBeforeWritingHeader"_test = [&]
    {
        IDnsParser::SPtr parser;
        CreateDnsParser(parser, allocator);
        auto name = KString::Create(L"x", allocator);
        auto message = parser->CreateQuestionMessage(1, *name, DnsRecordTypeA);
        auto & questions = message->Questions();
        constexpr std::uint32_t count = UINT16_MAX + 1u;
        expect(ktl::status::succeeded(questions.Reserve(count)) && questions.SetCount(count)) << fatal;
        std::fill(questions.begin() + 1, questions.end(), questions[0]);
        KBuffer::SPtr buffer;
        expect(ktl::status::succeeded(KBuffer::Create(12, buffer, allocator))) << fatal;
        buffer->Zero();
        std::uint32_t written = 1;
        expect(!parser->Serialize(*buffer, written, *message, 30));
        expect(written == 0 && static_cast<std::byte*>(buffer->GetBuffer())[1] == std::byte{});
    };

    "DnsWire/ValidationCountsUtf8Bytes"_test = []
    {
        expect(IsDnsNameValid(L"") == DNSNAME_INVALID_NAME);
        expect(IsDnsNameValid(L".") == DNSNAME_VALID);
        expect(IsDnsNameValid(L"zero-1.example.") == DNSNAME_VALID);
        expect(IsDnsNameValid(L".example") == DNSNAME_INVALID_NAME);
        expect(IsDnsNameValid(L"one..two") == DNSNAME_INVALID_NAME);
        expect(IsDnsNameValid(L"_service._tcp") == DNSNAME_NON_RFC_NAME);
        expect(IsDnsNameValid(L"bad/name") == DNSNAME_INVALID_NAME_CHAR);
        std::wstring label(31, L'\u00e9');
        label += L'a';
        expect(IsDnsNameValid(label.c_str()) == DNSNAME_VALID);
        label += L'a';
        expect(IsDnsNameValid(label.c_str()) == DNSNAME_INVALID_NAME);
        std::wstring part(63, L'a');
        auto name = part + L"." + part + L"." + part + L"." + part;
        expect(IsDnsNameValid(name.c_str()) == DNSNAME_VALID);
        expect(IsDnsNameValid((name + L".").c_str()) == DNSNAME_INVALID_NAME);
        wchar_t invalid[]{static_cast<wchar_t>(0xd800), 0};
        expect(IsDnsNameValid(invalid) == DNSNAME_INVALID_NAME);
    };

    "DnsWire/Utf8AndIdnQuestions"_test = [&]
    {
        KBuffer::SPtr buffer;
        expect(ktl::status::succeeded(KBuffer::Create(512, buffer, allocator))) << fatal;
        auto name = KString::Create(L"B\u00dcCHER.Example", allocator);
        for (auto encoding : {DnsTextEncodingTypeUTF8, DnsTextEncodingTypeIDN})
        {
            DnsQuestionRecord::SPtr question, parsed;
            DnsQuestionRecord::Create(question, allocator, DnsRecordTypeA, *name, encoding);
            BinaryWriter writer(*buffer);
            expect(question->Serialize(writer)) << fatal;
            BinaryReader reader(*buffer, writer.GetWritePosition());
            expect(DnsQuestionRecord::Deserialize(parsed, allocator, reader)) << fatal;
            expect(parsed->Encoding() == encoding);
            expect(parsed->Name().IsNullTerminated() && parsed->Name().Compare(KStringView(L"b\u00fccher.example")) == 0);
        }
        std::byte truncated[]{std::byte{1}, std::byte{0xc3}, std::byte{}};
        std::memcpy(buffer->GetBuffer(), truncated, sizeof(truncated));
        BinaryReader reader(*buffer, sizeof(truncated));
        KString::SPtr decoded;
        DnsTextEncodingType encoding;
        expect(!DnsText::Deserialize(decoded, encoding, allocator, reader));
        expect(encoding == DnsTextEncodingTypeInvalid);
    };

    "DnsWire/TxtChunksPreserveAllOctets"_test = [&]
    {
        auto name = KString::Create(L"x", allocator);
        DnsQuestionRecord::SPtr question;
        DnsQuestionRecord::Create(question, allocator, DnsRecordTypeTxt, *name, DnsTextEncodingTypeUTF8);
        KBuffer::SPtr buffer;
        expect(ktl::status::succeeded(KBuffer::Create(1024, buffer, allocator))) << fatal;
        for (auto length : {255, 256, 510})
        {
            std::wstring text(length - 4, L'a');
            text += L"\U0001f30d";
            auto value = KString::Create(text.c_str(), allocator);
            DnsAnswerRecordTxt::SPtr record;
            DnsAnswerRecordTxt::Create(record, allocator, *question, *value);
            BinaryWriter writer(*buffer);
            expect(record->Serialize(writer, 30)) << fatal;
            BinaryReader reader(*buffer, writer.GetWritePosition());
            std::uint16_t type, size;
            expect(DnsAnswerRecordBase::DeserializeHeader(type, size, reader)) << fatal;
            expect(type == DnsRecordTypeTxt && size == length + (length + 254) / 255);
            std::string payload;
            while (size)
            {
                char count;
                expect(reader.ReadByte(count)) << fatal;
                auto bytes = static_cast<unsigned char>(count);
                expect(bytes > 0 && bytes < size) << fatal;
                payload.append(reinterpret_cast<char const *>(reader.GetReadBuffer()), bytes);
                expect(reader.Skip(bytes)) << fatal;
                size -= bytes + 1;
            }
            expect(payload == std::string(length - 4, 'a') + "\xf0\x9f\x8c\x8d");
        }
    };

    "DnsWire/RecordDiagnostics"_test = [&]
    {
        IDnsParser::SPtr parser;
        CreateDnsParser(parser, allocator);
        auto name = KString::Create(L"example", allocator);
        auto message = parser->CreateQuestionMessage(0xabcd, *name, DnsRecordTypeA);
        auto & question = *message->Questions()[0];
        expect(ktl::status::succeeded(message->Answers().Append(parser->CreateRecordA(question, 0xc0000201)))) << fatal;
        expect(ktl::status::succeeded(message->Answers().Append(parser->CreateRecordSrv(question, *name, 8080)))) << fatal;
        auto text = message->ToString();
        std::wstring_view result(static_cast<LPCWSTR>(*text), text->Length());
        expect(result.starts_with(L"ID( 0xabcd ) RC( 0 ) Flags ( 100 ) Duration ( "));
        expect(result.contains(L"example Type ( 1 ) A( 192.0.2.1 ) SRV( example:8080 )"));
    };
}
