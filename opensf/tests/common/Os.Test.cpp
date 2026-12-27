#include <cerrno>

import std;
import boost.ut;
import opensf.os;

namespace os = opensf::os;
namespace fs = std::filesystem;

int main(int argc, char ** argv)
{
    if (argc == 3 && std::string_view(argv[1]) == "--child")
    {
        if (os::getenv("OPENSF_PARENT_ONLY")) return 1;
        auto value = os::getenv("OPENSF_CHILD");
        if (std::string_view(argv[2]) == "stdin")
        {
            std::string line;
            std::getline(std::cin, line);
            return line == "hello $HOME ; *" && std::cin.get() == std::char_traits<char>::eof() ? 0 : 5;
        }
        if (std::string_view(argv[2]) == "empty") return value ? 2 : 0;
        if (std::string_view(argv[2]) != "literal $HOME ; *") return 3;
        return value && fs::equivalent(*value, fs::current_path()) ? 37 : 4;
    }

    using namespace boost::ut;

    "LastErrorPreservesWin32BitsAndCategory"_test = []
    {
        os::set_last_error(0x80070005u);
        auto error = os::last_error_code();
        os::set_last_error(0);
        auto cleared = os::last_error_code();
        expect(static_cast<std::uint32_t>(error.value()) == 0x80070005u);
        expect(error == os::windows_error_code(error.value()));
        expect(std::string_view(error.category().name()) == "windows_error");
        expect(!cleared && !error.message().empty());

        errno = EACCES;
        auto native = os::errno_code();
        expect(native == std::errc::permission_denied);
        expect(native != os::windows_error_code(EACCES));
    };

    "ErrnoGuardRestoresTheInterruptedContext"_test = []
    {
        errno = EACCES;
        int inner;
        {
            os::errno_guard outer;
            errno = EINTR;
            {
                os::errno_guard nested;
                errno = EINVAL;
            }
            inner = errno;
        }
        bool restored = os::errno_is(std::errc::permission_denied);
        expect(inner == EINTR && restored);
    };

    "SecureEraseClearsOnlyTheRequestedBytes"_test = []
    {
        std::array<char16_t, 5> text{u'a', u'b', u'\0', u'\uffff', u'z'};
        os::secure_erase({});
        os::secure_erase(std::as_writable_bytes(std::span(text).subspan(1, 3)));
        expect(text == std::array<char16_t, 5>{u'a', 0, 0, 0, u'z'});
    };

    "EnvironmentSnapshotOwnsItsStrings"_test = []
    {
        std::string key = "OPENSF_UTF8_TEST";
        std::string value = "a=b \xf0\x9f\x8c\x8d";
        expect(!os::setenv(key, value)) << fatal;
        auto snapshot = os::environment();
        expect(snapshot.has_value()) << fatal;
        auto expanded = os::expand_environment("before/%" + key + "%/after");
        expect(expanded && *expanded == "before/" + value + "/after");
        expect(!os::setenv(key, "")) << fatal;
        auto empty = os::getenv(key);
        expect(empty && empty->empty());
        expect(!os::unsetenv(key));
        auto missing = os::getenv(key);
        expect(!missing && missing.error() == std::errc::no_such_file_or_directory);
        expect(snapshot->at(key) == value);
        expect(os::setenv("a=b", value) == std::errc::invalid_argument);
    };

    "SystemQueriesReturnUsableValues"_test = []
    {
        auto host = os::hostname();
        auto qualified = os::fully_qualified_hostname();
        expect(host && !host->empty() && !host->contains('\0'));
        expect(qualified && !qualified->empty() && !qualified->contains('\0'));
        auto elapsed = os::uptime();
        expect(elapsed && elapsed->count() > 0);
        auto user = os::current_user();
        expect(user && !user->name.empty() && !user->home_directory.empty());
    };

    "AccountQueriesDistinguishMissingAndInvalidNames"_test = []
    {
        auto check = [](std::string const & name, std::errc error) {
            auto groups = os::user_groups(name);
            auto members = os::group_members(name);
            auto comment = os::user_comment(name);
            expect(!groups && groups.error() == error);
            expect(!members && members.error() == error);
            expect(!comment && comment.error() == error);
        };
        check("os-miss-" + std::to_string(os::process_id()), std::errc::no_such_file_or_directory);
        check("", std::errc::invalid_argument);
        auto user = os::current_user();
        expect(user.has_value()) << fatal;
        check(user->name + '\0' + "suffix", std::errc::invalid_argument);
    };

    "ChildReceivesOnlyExplicitArgumentsEnvironmentAndDirectory"_test = []
    {
        auto exe = os::executable_path();
        expect(exe && exe->is_absolute()) << fatal;
        auto module = os::module_path();
        expect(module && fs::equivalent(*module, *exe));
        expect(!os::setenv("OPENSF_PARENT_ONLY", "not inherited")) << fatal;
        auto cwd = fs::current_path();
        auto directory = exe->parent_path().string();
        std::vector<std::string> args{exe->string(), "--child", "literal $HOME ; *"};
        auto status = os::run_process(args, {{"OPENSF_CHILD", directory}}, directory);
        expect(status && *status == 37);
        expect(fs::current_path() == cwd);
        args.back() = "empty";
        status = os::run_process(args);
        expect(status && *status == 0);
        expect(!os::unsetenv("OPENSF_PARENT_ONLY"));
        args.front() = (*exe / "missing").string();
        expect(!os::run_process(args));
        args.front() = exe->string();
        args.back() = std::string("empty\0more", 10);
        auto invalid = os::run_process(args);
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
    };

    "ChildReceivesBoundedInputAndEof"_test = []
    {
        auto exe = os::executable_path();
        expect(exe.has_value()) << fatal;
        std::vector<std::string> args{exe->string(), "--child", "stdin"};
        auto status = os::run_process(args, {}, {}, "hello $HOME ; *\n");
        expect(status && *status == 0);
        auto invalid = os::run_process(args, {}, {}, std::string(os::max_process_input + 1, 'x'));
        expect(!invalid && invalid.error() == std::errc::message_size);
    };

    "ProcessAndThreadIdentity"_test = []
    {
        auto process = os::process_id();
        auto thread = os::thread_id();
        std::uint32_t other_process{};
        std::uint64_t other_thread{};
        std::thread worker([&] {
            other_process = os::process_id();
            other_thread = os::thread_id();
        });
        worker.join();
        expect(process != 0 && process == other_process);
        expect(thread != 0 && other_thread != 0 && thread != other_thread);
    };

    "StackCaptureRespectsCallerStorageAndSkip"_test = []
    {
        void * buffer[8]{};
        auto frames = os::capture_stack(buffer);
        expect(!frames.empty() && frames.data() == buffer + 1 && frames.front() != nullptr);
        expect(os::capture_stack(buffer, std::size(buffer)).empty());
        expect(os::capture_stack({}).empty());
    };
}
