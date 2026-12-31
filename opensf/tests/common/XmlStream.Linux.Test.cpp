#include <array>
#include <cstring>
#include <memory>
#include <string>
#include "Common/ComProxyXmlLiteWriter.h"

import boost.ut;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    boost::ut::suite<"XmlStream"> const tests = []
    {
        using namespace boost::ut;
        using namespace Common;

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
