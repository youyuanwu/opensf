#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <ktl.h>
#include <KtlFileStatus.h>
#include <ktrace.h>
#include <CommandLineParser.h>

import std;
import opensf.win32.errors;
import opensf.os.environment;
import opensf.os.error;
import opensf.os.system;

using namespace std::literals;

static void CheckFileErrors()
{
    namespace win = opensf::win32;
    using ktl::file::to_status;
    using opensf::os::windows_error_code;

    // Win32 access denied and Linux EIO both have value 5.
    KInvariant(to_status(windows_error_code(win::AccessDenied)) == STATUS_ACCESS_DENIED);
    KInvariant(to_status(std::make_error_code(std::errc::io_error)) == STATUS_UNEXPECTED_IO_ERROR);
    KInvariant(to_status({EDQUOT, std::system_category()}) == STATUS_QUOTA_EXCEEDED);
    KInvariant(to_status({ENOSPC, std::generic_category()}) == STATUS_DISK_FULL);
    KInvariant(to_status(windows_error_code(win::DiskFull)) == STATUS_DISK_FULL);
    KInvariant(to_status(windows_error_code(win::SharingViolation)) == STATUS_SHARING_VIOLATION);
    KInvariant(to_status(windows_error_code(win::PathNotFound)) == STATUS_OBJECT_PATH_NOT_FOUND);
    KInvariant(to_status(windows_error_code(win::FileNotFound)) == STATUS_OBJECT_NAME_NOT_FOUND);
    KInvariant(to_status(windows_error_code(win::OperationAborted)) == STATUS_CANCELLED);
    KInvariant(to_status(std::make_error_code(std::io_errc::stream)) == STATUS_INTERNAL_ERROR);
}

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
        try { Utf8To16(invalid); KInvariant(false); }
        catch (std::range_error const&) {}
    }
    try { Utf16To8(L"\xd800"); KInvariant(false); }
    catch (std::range_error const&) {}
}

static void CheckFile(KAllocator& allocator, std::string_view bytes, ktl::StatusCode expected)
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
    if (!ktl::status::succeeded(status)) { KInvariant(!file); return; }
    std::wstring line;
    KInvariant(ktl::status::succeeded(file->ReadLine(line)) && line == L"A\U0001f30d");
    KInvariant(ktl::status::succeeded(file->ReadLine(line)) && line == L"end");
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
    namespace os = opensf::os;
    KInvariant(!os::setenv("OPENSF_KTL_TEXT", Utf16To8(L"A\U0001f30d")));
    auto value = os::getenv("OPENSF_KTL_TEXT");
    KInvariant(value && Utf8To16(*value) == L"A\U0001f30d");
    auto expanded = os::expand_environment("[%OPENSF_KTL_TEXT%]");
    KInvariant(expanded && Utf8To16(*expanded) == L"[A\U0001f30d]");
    KInvariant(!os::unsetenv("OPENSF_KTL_TEXT"));
    auto missing = os::expand_environment("x%OPENSF_KTL_TEXT%y%z");
    KInvariant(missing && *missing == "xyz");

    auto path = os::executable_path();
    KInvariant(path && *path == std::filesystem::read_symlink("/proc/self/exe"));
}

static thread_local std::u16string informationalEvent;

extern "C" void __wrap_LttngTraceWrapper(
    const char* task, const char* event, int level, const char* id, const char* data)
{
    if (task == "KTL"sv && event == "Debug.PrintfInformational"sv && level == levelInfo)
    {
        KInvariant(*reinterpret_cast<const char16_t*>(id) == 0);
        informationalEvent = reinterpret_cast<const char16_t*>(data);
    }
}

static void CheckBoundedText()
{
    // Disabled groups must skip argument evaluation without suppressing callbacks.
    int evaluations = 0;
    std::string longMessage(1024, 'x');
    auto argument = [&] { ++evaluations; return longMessage.c_str(); };
    informationalEvent.clear();
    TRACE_EID_DBG_PRINTF(argument());
    KInvariant(evaluations == 0);
    TRACE_EID_DBG_PRINTF_INFORMATIONAL(argument());
    KInvariant(evaluations == OPENSF_KTL_LTTNG);
    KInvariant(informationalEvent == std::u16string(OPENSF_KTL_LTTNG ? 1023 : 0, u'x'));

    static std::string trace;
    static std::uint16_t level;
    RegisterKtlTraceCallback([](wchar_t const*, std::uint16_t severity, char const* message) {
        trace = message;
        level = severity;
    });
    __KDbgCheckpoint(42UL, "text", "fn", 7, "file");
    KInvariant(trace == "Checkpoint Id: 42 Message: text\n  Function: fn Line: 7\n  File: file\n");
    KInvariant(level == levelNoise);
    KInvariant(__KDbgPrintfInformational("progress: %d%% \xff", 75) == opensf::win32::Ok);
    KInvariant(trace == "progress: 75% \xff" && level == levelInfo);
    KInvariant(informationalEvent == (OPENSF_KTL_LTTNG ? u"progress: 75% ?" : u""));
    std::string message(511, 'x');
    KInvariant(__KDbgPrintf("%s", message.c_str()) == opensf::win32::Ok && trace == message);
    KInvariant(__KDbgPrintf("%s!", message.c_str()) == opensf::win32::FromWin32(opensf::win32::InsufficientBuffer) && trace == message);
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
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    CheckUnicode();
    CheckFileErrors();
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
