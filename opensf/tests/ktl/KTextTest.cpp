#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string_view>
#include <unistd.h>
#include <ktl.h>
#include <ktrace.h>
#include <CommandLineParser.h>

using namespace std::literals;

static void CheckUnicode()
{
    constexpr auto bytes = "A\0\xc3\xa9\xe6\x97\xa5\xf0\x9f\x8c\x8d"sv;
    constexpr auto wide = L"A\0\u00e9\u65e5\U0001f30d"sv;
    KInvariant(Utf8To16(bytes) == wide && Utf16To8(wide) == bytes);
    KInvariant(Utf8To16("").empty() && Utf16To8(L"").empty());
    wchar_t small[2] = {L'?', L'!'};
    KInvariant(!ktl::utf::decode("ab", {small, 1}) && small[1] == L'!');
    KInvariant(!ktl::utf::decode("\xf0\x9f\x8c\x8d", {small, 1}) && small[1] == L'!');
    for (auto invalid : {"\xc0\x80", "\xed\xa0\x80", "\xf0\x9f\x8c"})
    {
        try { Utf8To16(invalid); KInvariant(FALSE); }
        catch (std::range_error const&) {}
    }
    try { Utf16To8(L"\xd800"); KInvariant(FALSE); }
    catch (std::range_error const&) {}
}

static void CheckFile(KAllocator& allocator, std::string_view bytes, NTSTATUS expected)
{
    char path[] = "ktl-text-XXXXXX";
    int fd = mkstemp(path);
    KInvariant(fd >= 0);
    KFinally([&] { unlink(path); });
    KInvariant(write(fd, bytes.data(), bytes.size()) == static_cast<ssize_t>(bytes.size()));
    KInvariant(close(fd) == 0);
    auto name = Utf8To16(std::filesystem::absolute(path).native());
    KTextFile::SPtr file;
    auto status = KTextFile::OpenSynchronous(name, 80, file, KTL_TAG_TEST, &allocator);
    KInvariant(status == expected);
    if (!NT_SUCCESS(status)) { KInvariant(!file); return; }
    std::wstring line;
    KInvariant(NT_SUCCESS(file->ReadLine(line)) && line == L"A\U0001f30d");
    KInvariant(NT_SUCCESS(file->ReadLine(line)) && line == L"end");
    KInvariant(file->EndOfFile());
}

static void CheckFileReads(KAllocator& allocator)
{
    char path[] = "ktl-read-XXXXXX";
    int fd = mkstemp(path);
    KInvariant(fd >= 0);
    KFinally([&] { close(fd); unlink(path); });
    auto name = Utf8To16(path);
    constexpr auto text = L"a\r\n\U0001f30d"sv;
    auto bytes = Utf16To8(text);
    KInvariant(write(fd, bytes.data(), bytes.size()) == static_cast<ssize_t>(bytes.size()));

    KSynchronizer sync;
    KTextFile::SPtr file;
    KInvariant(KTextFile::OpenAsynchronous(name, 3, file, KTL_TAG_TEST, &allocator, sync, nullptr) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS);
    std::wstring line;
    KInvariant(file->ReadLine(line) == STATUS_SUCCESS && line == L"a");
    std::vector<std::byte> buffer;
    KInvariant(file->ReadRawBinary(buffer) == STATUS_SUCCESS && !file->EndOfFile());
    KInvariant(buffer.size() == text.size() * sizeof(wchar_t));
    KInvariant(std::memcmp(buffer.data(), text.data(), buffer.size()) == 0);
    KInvariant(file->ReadBinary(buffer) == STATUS_SUCCESS && file->EndOfFile());
    KInvariant(buffer.size() == 2 * sizeof(wchar_t));
    KInvariant(std::memcmp(buffer.data(), text.data() + 3, buffer.size()) == 0);
    KInvariant(file->ReadBinary(buffer) == STATUS_END_OF_FILE);

    KInvariant(KTextFile::OpenSynchronous(name, 2, file, KTL_TAG_TEST, &allocator) == STATUS_SUCCESS);
    KInvariant(file->ReadLine(line) == STATUS_FILE_INVALID);
    KInvariant(ftruncate(fd, 10'000'001) == 0);
    KInvariant(KTextFile::OpenSynchronous(name, 80, file, KTL_TAG_TEST, &allocator) == STATUS_FILE_TOO_LARGE);
    KInvariant(!file);
    KInvariant(unlink(path) == 0);
    KInvariant(KTextFile::OpenSynchronous(name, 80, file, KTL_TAG_TEST, &allocator) == STATUS_OBJECT_NAME_NOT_FOUND);
    KInvariant(KTextFile::OpenSynchronous(L".", 80, file, KTL_TAG_TEST, &allocator) == STATUS_FILE_IS_A_DIRECTORY);
}

static void CheckEnvironment()
{
    KInvariant(setenv("OPENSF_KTL_TEXT", "A\xf0\x9f\x8c\x8d", 1) == 0);
    char bytes[6]{};
    KInvariant(GetEnvironmentVariableA("OPENSF_KTL_TEXT", nullptr, 0) == sizeof(bytes));
    KInvariant(GetEnvironmentVariableA("OPENSF_KTL_TEXT", bytes, sizeof(bytes)) == 5);
    KInvariant(bytes == "A\xf0\x9f\x8c\x8d"sv);
    WCHAR buffer[6] = L"!";
    KInvariant(GetEnvironmentVariableW(L"OPENSF_KTL_TEXT", buffer, 3) == 4 && buffer[0] == L'!');
    KInvariant(GetEnvironmentVariableW(L"OPENSF_KTL_TEXT", buffer, 4) == 3);
    KInvariant(buffer == L"A\U0001f30d"sv);
    KInvariant(ExpandEnvironmentStringsW(L"[%OPENSF_KTL_TEXT%]", buffer, 6) == 6);
    KInvariant(buffer == L"[A\U0001f30d]"sv);
    KInvariant(unsetenv("OPENSF_KTL_TEXT") == 0);
    KInvariant(ExpandEnvironmentStringsA("x%OPENSF_KTL_TEXT%y%z", bytes, sizeof(bytes)) == 4);
    KInvariant(bytes == "xyz"sv);

    auto expected = Utf8To16(std::filesystem::read_symlink("/proc/self/exe").native());
    std::wstring path(expected.size() + 1, L'?');
    KInvariant(GetModuleFileNameW(nullptr, path.data(), path.size()) == expected.size());
    KInvariant(path.back() == 0 && path.c_str() == std::wstring_view(expected));
    KInvariant(GetModuleFileNameW(nullptr, buffer, 6) == 6 && buffer[5] == 0);
    KInvariant(GetLastError() == ERROR_INSUFFICIENT_BUFFER);
}

static void CheckBoundedText()
{
    WCHAR text[4];
    size_t length = 0;
    KInvariant(StringCchCopyW(text, 4, L"abc") == S_OK && text == L"abc"sv);
    KInvariant(StringCchLengthW(text, 4, &length) == S_OK && length == 3);
    KInvariant(StringCchLengthW(text, 3, &length) == STRSAFE_E_INVALID_PARAMETER);
    KInvariant(StringCchCopyW(text, 4, L"abcd") == STRSAFE_E_INSUFFICIENT_BUFFER && text == L"abc"sv);

    // Disabled LTTng groups must skip argument evaluation without suppressing callbacks.
    int evaluations = 0;
    auto argument = [&] { ++evaluations; return "message"; };
    TRACE_EID_DBG_PRINTF(argument());
    KInvariant(evaluations == 0);
    TRACE_EID_DBG_PRINTF_INFORMATIONAL(argument());
    KInvariant(evaluations == 1);

    static std::string trace;
    static USHORT level;
    RegisterKtlTraceCallback([](LPCWSTR, USHORT severity, LPCSTR message) {
        trace = message;
        level = severity;
    });
    __KDbgCheckpoint(42UL, "text", "fn", 7, "file");
    KInvariant(trace == "Checkpoint Id: 42 Message: text\n  Function: fn Line: 7\n  File: file\n");
    KInvariant(level == levelNoise);
    KInvariant(__KDbgPrintfInformational("progress: %d%%", 75) == S_OK);
    KInvariant(trace == "progress: 75%" && level == levelInfo);
    std::string message(511, 'x');
    KInvariant(__KDbgPrintf("%s", message.c_str()) == S_OK && trace == message);
    KInvariant(__KDbgPrintf("%s!", message.c_str()) == STRSAFE_E_INSUFFICIENT_BUFFER && trace == message);
    RegisterKtlTraceCallback(nullptr);
}

static void CheckArguments(KAllocator& allocator)
{
    CmdLineParser parser(allocator);
    WCHAR option[] = L"-name";
    WCHAR value[] = L"\"two words\"";
    WCHAR* args[] = {option, value};
    KInvariant(parser.Parse(2, args) && parser.ParameterCount() == 1);
    auto parameter = parser.GetParam(0);
    KInvariant(parameter->_Name == L"name"sv && parameter->_ValueCount == 1);
    KInvariant(parameter->_Values[0] == L"two words"sv);
    parser.Reset();
    auto oversized = L"-name " + std::wstring(MaxTokenBuffer + 1, L'x');
    KInvariant(!parser.Parse(oversized.data()));
}

int main()
{
    if (!NT_SUCCESS(KtlSystem::Initialize())) { return 1; }
    CheckUnicode();
    CheckEnvironment();
    CheckBoundedText();
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    CheckArguments(allocator);
    CheckFileReads(allocator);
    CheckFile(allocator, "", STATUS_FILE_TOO_LARGE);
    CheckFile(allocator, "A\xf0\x9f\x8c\x8d\r\nend", STATUS_SUCCESS);
    CheckFile(allocator, "\xef\xbb\xbf" "A\xf0\x9f\x8c\x8d\r\nend", STATUS_SUCCESS);
    CheckFile(allocator, "\xff\xfe\x41\0\x3c\xd8\x0d\xdf\r\0\n\0e\0n\0d\0"sv, STATUS_SUCCESS);
    CheckFile(allocator, "\xff\xfeX", STATUS_FILE_INVALID);
    CheckFile(allocator, "ab\xf0\x9f", STATUS_FILE_INVALID);
    KtlSystem::Shutdown();
}
