#include <cstring>
#include "Common/ComXmlFileStream.h"
#include "Common/ComProxyXmlLiteReader.h"
#include "Common/ComProxyXmlLiteWriter.h"

import std;
import boost.ut;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    boost::ut::suite<"XmlStream"> const tests = []
    {
        using namespace boost::ut;
        using namespace Common;

        "XmlStream/FileBackedStream"_test = []
        {
            auto path = File::GetTempFileNameW();
            temporary_file cleanup(path);
            ComPointer<IStream> stream;
            expect(ComXmlFileStream::Open(path, true, stream).IsSuccess()) << fatal;
            ComPointer<ISequentialStream> sequential;
            expect(stream->QueryInterface(IID_ISequentialStream, sequential.VoidInitializationAddress()) == S_OK) << fatal;
            ULONG count = 1;
            auto noAccess = opensf::win32::FromWin32(opensf::win32::NoAccess);
            expect(sequential->Write(nullptr, 1, &count) == noAccess && count == 0u);
            expect(sequential->Write("abc", 3, &count) == S_OK && count == 3u) << fatal;
            sequential.Release();
            STATSTG stat{};
            expect(stream->Stat(&stat, STATFLAG_NONAME) == S_OK && stat.cbSize.QuadPart == 3u);
            stream.Release();
            expect(ComXmlFileStream::Open(path, false, stream).IsSuccess()) << fatal;
            LARGE_INTEGER offset{};
            offset.QuadPart = -1;
            expect(stream->Seek(offset, STREAM_SEEK_SET, nullptr) == opensf::win32::FromWin32(opensf::win32::NegativeSeek));
            ULARGE_INTEGER position{};
            expect(stream->Seek(offset, STREAM_SEEK_END, &position) == S_OK && position.QuadPart == 2u);
            expect(stream->Read(nullptr, 1, &count) == noAccess && count == 0u);
            char bytes[2]{};
            expect(stream->Read(bytes, 2, &count) == S_OK && count == 1u && bytes[0] == 'c');
            expect(stream->Read(bytes, 1, nullptr) == S_OK);
        };

        "XmlStream/ReaderValueChunks"_test = []
        {
            ComProxyXmlLiteReaderUPtr proxy;
            expect(ComProxyXmlLiteReader::Create(
                "<root a='A\xe2\x82\xac\xf0\x9f\x8c\x8dZ' b='B'>text</root>",
                proxy).IsSuccess()) << fatal;
            auto const & reader = proxy->XmlLiteReader;
            expect(reader->Read(nullptr) == S_OK) << fatal;
            expect(reader->MoveToFirstAttribute() == S_OK) << fatal;
            LPCWSTR value = nullptr;
            UINT count = 0;
            expect(reader->GetValue(&value, &count) == S_OK) << fatal;
            expect(count == 5u);
            std::array<WCHAR, 4> chunk{L'!', L'!', L'!', L'!'};
            expect(reader->ReadValueChunk(chunk.data(), 2, &count) == S_OK) << fatal;
            expect(count == 2u && chunk[0] == L'A' && chunk[1] == L'\u20ac' && chunk[2] == L'!') << fatal;
            LPCWSTR name = nullptr;
            expect(reader->GetLocalName(&name, nullptr) == S_OK) << fatal;
            expect(std::wstring(value) == L"A\u20ac\U0001f30dZ");
            expect(reader->MoveToAttributeByName(L"missing", nullptr) == S_FALSE);
            expect(reader->ReadValueChunk(chunk.data(), 4, &count) == S_OK) << fatal;
            expect(count == 3u && std::wstring(chunk.data(), count) == L"\U0001f30dZ");
            expect(reader->ReadValueChunk(chunk.data(), 4, &count) >= 0);
            expect(count == 0u);

            expect(reader->MoveToNextAttribute() == S_OK) << fatal;
            expect(reader->ReadValueChunk(nullptr, 0, &count) == S_OK);
            expect(count == 0u);
            expect(reader->ReadValueChunk(chunk.data(), 4, &count) == S_OK) << fatal;
            expect(count == 1u && chunk[0] == L'B');
            expect(reader->MoveToElement() == S_OK) << fatal;
            expect(reader->ReadValueChunk(chunk.data(), 4, &count) >= 0);
            expect(count == 0u);
            expect(reader->Read(nullptr) == S_OK) << fatal;
            expect(reader->ReadValueChunk(chunk.data(), 4, &count) == S_OK) << fatal;
            expect(count == 4u && std::wstring(chunk.data(), count) == L"text");
            expect(reader->Read(nullptr) == S_OK) << fatal;
            expect(reader->GetLocalName(&name, &count) == S_OK && count == 4u);
            expect(reader->Read(nullptr) == S_FALSE);
            expect(reader->GetLocalName(&name, &count) == S_OK && count == 0u);
        };

        "XmlStream/ReaderRejectsNullInput"_test = []
        {
            ComProxyXmlLiteReaderUPtr proxy;
            expect(!ComProxyXmlLiteReader::Create(static_cast<char const *>(nullptr), proxy).IsSuccess());
            expect(proxy == nullptr);
        };

        "XmlStream/Utf16BytePositions"_test = []
        {
            ComPointer<IStream> stream;
            stream.SetNoAddRef(ComProxyXmlLiteWriter::CreateMemoryStream());
            expect(stream.GetRawPointer() != nullptr) << fatal;
            ComPointer<IXmlWriterOutput> output;
            expect(CreateXmlWriterOutputWithEncodingName(stream.GetRawPointer(), nullptr, L"utf-16",
                output.InitializationAddress()) == S_OK) << fatal;
            ComPointer<IUnknown> unknown(output, IID_IUnknown);
            ComProxyXmlLiteWriterUPtr writer;
            expect(ComProxyXmlLiteWriter::Create(unknown, writer, false, false).IsSuccess()) << fatal;
            expect(writer->WriteStartElement(L"root").IsSuccess()) << fatal;
            expect(writer->WriteString(L"A").IsSuccess()) << fatal;
            expect(writer->Flush().IsSuccess()) << fatal;
            STATSTG before{};
            expect(stream->Stat(&before, STATFLAG_NONAME) == S_OK) << fatal;

            std::wstring const text = L"\u20ac\U0001f30d";
            expect(writer->WriteString(text).IsSuccess()) << fatal;
            expect(writer->Flush().IsSuccess()) << fatal;
            STATSTG after{};
            expect(stream->Stat(&after, STATFLAG_NONAME) == S_OK) << fatal;
            expect(after.cbSize.QuadPart == before.cbSize.QuadPart + text.size() * sizeof(wchar_t)) << fatal;

            LARGE_INTEGER offset{};
            offset.QuadPart = before.cbSize.QuadPart;
            ULARGE_INTEGER position{};
            expect(stream->Seek(offset, STREAM_SEEK_SET, &position) == S_OK) << fatal;
            expect(position.QuadPart == before.cbSize.QuadPart);
            std::array<std::byte, 8> bytes{};
            expect(stream->Read(bytes.data(), 1, nullptr) == S_OK) << fatal;
            ULONG read = 0;
            expect(stream->Read(bytes.data() + 1, 7, &read) == S_FALSE);
            expect(read == 5u);
            expect(std::memcmp(bytes.data(), text.data(), text.size() * sizeof(wchar_t)) == 0);
            expect(stream->Read(bytes.data(), 1, &read) == S_FALSE);
            expect(read == 0u);

            offset.QuadPart = (1LL << 32) + 1;
            expect(stream->Seek(offset, STREAM_SEEK_SET, nullptr) != S_OK);
            offset.QuadPart = -1;
            expect(stream->Seek(offset, STREAM_SEEK_SET, nullptr) != S_OK);
            offset.QuadPart = after.cbSize.QuadPart;
            expect(stream->Seek(offset, STREAM_SEEK_SET, nullptr) == S_OK);
            expect(stream->Read(nullptr, 0, nullptr) == S_OK);

            writer.reset();
            unknown.Release();
            output.Release();
            expect(stream->AddRef() == 2u);
            expect(stream->Release() == 1u);
        };
    };
}
