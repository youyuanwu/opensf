#include <cstdio>
#include <iterator>
#include <Serialization.h>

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
    WCHAR text[] = L"SF\U0001F30D";
    static_assert(sizeof(WCHAR) == 2);
    if (!NT_SUCCESS(stream->WriteInt32(-12345)) ||
        !NT_SUCCESS(stream->WriteString(text, std::size(text) - 1)) ||
        !NT_SUCCESS(stream->SeekToBegin()))
    {
        std::fprintf(stderr, "Failed to write or rewind serialization stream\n");
        return 1;
    }

    LONG value = 0;
    WCHAR result[std::size(text)] = {};
    ULONG count = std::size(result);
    if (!NT_SUCCESS(stream->ReadInt32(value)) || value != -12345 ||
        !NT_SUCCESS(stream->ReadString(result, count)) || count != std::size(text) - 1 ||
        memcmp(text, result, sizeof(text)) != 0)
    {
        std::fprintf(stderr, "Integer or UTF-16 string did not round trip\n");
        return 1;
    }
    return 0;
}
