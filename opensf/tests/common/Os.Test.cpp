#include <cerrno>
#include "OsFileFixture.h"

import std;
import boost.ut;
import opensf.os;

namespace os = opensf::os;
namespace fs = std::filesystem;

using opensf::tests::file_fixture;

int main(int argc, char ** argv)
{
    if (argc == 3 && std::string_view(argv[1]) == "--helper")
    {
        if (std::string_view(argv[2]) == "wait")
        {
            std::this_thread::sleep_for(std::chrono::seconds(3));
            return 0;
        }
        if (std::string_view(argv[2]) != "literal $HOME ; *" || os::getenv("OPENSF_HELPER") != "inherited")
            return 1;
        std::cout << std::string(131072, 'o') << "last" << std::flush;
        std::cerr << std::string(131072, 'e') << std::flush;
        std::_Exit(7); // Do not append the test runner's shutdown report to stdout.
    }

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

    "TcpResolutionFiltersFamiliesAndKeepsNetworkByteOrder"_test = []
    {
        auto local = os::resolve_tcp_addresses("localhost", os::ip_family::ipv4).value();
        expect(std::ranges::any_of(local, [](auto const & address) {
            return address.family == os::ip_family::ipv4 && address.bytes[0] == 127;
        }));
        auto v4 = os::resolve_tcp_addresses("192.0.2.17", os::ip_family::ipv4).value();
        expect(v4.size() == 1u && v4.front().family == os::ip_family::ipv4) << fatal;
        std::array<std::uint8_t, 4> const bytes{192, 0, 2, 17};
        expect(std::ranges::equal(bytes, std::span(v4.front().bytes).first<4>()));
        auto v6 = os::resolve_tcp_addresses("2001:db8::17", os::ip_family::ipv6).value();
        expect(v6.size() == 1u && v6.front().family == os::ip_family::ipv6) << fatal;
        expect(v6.front().bytes.front() == 0x20 && v6.front().bytes.back() == 0x17);
        expect(!os::resolve_tcp_addresses("::1", os::ip_family::ipv4));
        expect(!os::resolve_tcp_addresses("127.0.0.1", os::ip_family::ipv6));
    };

    "AsyncTcpResolutionPreservesOrderAndFamily"_test = []
    {
        using namespace std::chrono_literals;
        os::tcp_resolver resolver;
        for (auto family : {os::ip_family::any, os::ip_family::ipv4, os::ip_family::ipv6})
        {
            auto host = family == os::ip_family::ipv6 ? "::1" : "localhost";
            auto expected = os::resolve_tcp_addresses(host, family).value();
            auto done = std::make_shared<std::promise<os::tcp_addresses>>();
            auto ready = done->get_future();
            expect(!resolver.async_resolve(host, family, [done](auto result) {
                done->set_value(std::move(result));
            })) << fatal;
            expect(ready.wait_for(3s) == std::future_status::ready) << fatal;
            auto actual = ready.get().value();
            expect(std::ranges::equal(actual, expected, [](auto const & a, auto const & b) {
                return a.family == b.family && a.bytes == b.bytes && a.scope_id == b.scope_id;
            }));
        }
        std::stop_source stop;
        stop.request_stop();
        expect(resolver.async_resolve("localhost", os::ip_family::any, [](auto) {}, stop.get_token())
            == std::errc::operation_canceled);
    };

    "LocalAddressEnumerationKeepsLoopbackAndFiltersFamilies"_test = []
    {
        auto all = os::local_addresses().value();
        expect(std::ranges::any_of(all, [](auto const & address) {
            return address.family == os::ip_family::ipv4 && address.bytes[0] == 127;
        }));
        for (auto family : {os::ip_family::ipv4, os::ip_family::ipv6})
        {
            auto filtered = os::local_addresses(family).value();
            expect(std::ranges::all_of(filtered, [family](auto const & address) { return address.family == family; }));
        }
    };

    "AdapterPrefixesKeepIPv4NetworkByteOrder"_test = []
    {
        for (bool friendly : {false, true})
        {
            auto adapters = os::ipv4_addresses_by_adapter(friendly).value();
            bool foundLoopback = false;
            for (auto const & [name, prefixes] : adapters)
            {
                expect(!name.empty() && !prefixes.empty());
                for (auto const & prefix : prefixes)
                {
                    expect(prefix.prefix_length <= 32u);
                    auto bytes = std::bit_cast<std::array<std::uint8_t, 4>>(prefix.network_order_address);
                    if (bytes == std::array<std::uint8_t, 4>{127, 0, 0, 1}) { foundLoopback = true; }
                }
            }
            expect(foundLoopback);
        }
    };

    "DnsDiscoveryReturnsIPv4Literals"_test = []
    {
        auto verify = [](std::string const & address) {
            expect(std::ranges::count(address, '.') == 3 && address.find_first_not_of("0123456789.") == std::string::npos);
        };
        auto servers = os::ipv4_dns_servers().value();
        for (auto const & server : servers) { verify(server); }
        auto adapters = os::ipv4_dns_servers_by_adapter().value();
        for (auto const & [name, addresses] : adapters)
        {
            expect(!name.empty() && !addresses.empty());
            for (auto const & address : addresses) { verify(address); }
        }
    };

    "PathSyntaxKeepsVolumePrefixesAndLiteralBackslashes"_test = []
    {
        using namespace std::literals;
        constexpr os::path_syntax windows{L'\\'}, posix{L'/'};
        for (auto path : {LR"(C:\dir/file)"sv, LR"(\\server\share\dir/file)"sv, LR"(\\?\C:\dir/file)"sv,
                          LR"(\??\C:\dir/file)"sv, LR"(\\?\UNC\server\share\dir/file)"sv, LR"(\\?\Volume{1234}\dir/file)"sv})
        {
            expect(windows.first_separator(path) == path.size() - LR"(\dir/file)"sv.size());
            expect(windows.last_separator(path) == path.size() - L"/file"sv.size());
        }
        expect(windows.last_separator(LR"(\\server\share)"sv) == std::wstring_view::npos);
        expect(windows.last_separator(LR"(C:/dir\file)"sv) == 6u);
        expect(posix.last_separator(LR"(C:/dir\file)"sv) == 2u);
    };

    "FileTransfersKeepPositionAcrossResizeAndMove"_test = []
    {
        file_fixture test;
        auto opened = os::file::open(test.path, {os::file_access::read_write, os::file_creation::create_new});
        expect(opened.has_value()) << fatal;
        auto & file = *opened;
        auto data = std::as_bytes(std::span("a\0bc", 4));
        expect(file.write_all(data).has_value() && file.flush().has_value()) << fatal;
        expect(file.size() == 4u && file.resize(3).has_value());
        expect(file.seek(0, std::ios::cur) == 4u);
        expect(file.seek(-2, std::ios::end) == 1u) << fatal;
        auto moved = std::move(file);
        expect(!file.is_open() && moved.is_open());
        std::byte bytes[4]{};
        expect(moved.read(bytes) == 2u && bytes[0] == std::byte{} && bytes[1] == std::byte{'b'});
        expect(moved.read(bytes) == 0u);
        expect(!moved.seek(std::numeric_limits<std::int64_t>::min(), std::ios::cur));
        expect(moved.seek(0, std::ios::cur) == 3u);
        expect(moved.seek(0, std::ios::beg) == 0u);
        auto shortRead = moved.read_exact(bytes);
        expect(!shortRead && shortRead.error() == std::errc::io_error);
        expect(moved.close().has_value() && !moved.read(bytes) && !moved.size());
        expect(!os::file::open(test.directory));
    };

    "PositionalTransfersPreserveSequentialPosition"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {os::file_access::read_write, os::file_creation::create_new});
        expect(file.has_value()) << fatal;
        expect(file->write_all(std::as_bytes(std::span("abcd", 4))).has_value()) << fatal;
        expect(file->seek(1, std::ios::beg) == 1u) << fatal;
        expect(file->write_at(2, std::as_bytes(std::span("XY", 2))) == 2u) << fatal;
        std::array<char, 3> data{};
        expect(file->read_at(2, std::as_writable_bytes(std::span(data))) == 2u) << fatal;
        expect(std::string_view(data.data(), 2) == "XY");
        expect(file->read_exact(std::as_writable_bytes(std::span(data))).has_value()) << fatal;
        expect(std::string_view(data.data(), data.size()) == "bXY");
    };

    "FileLockPrecedesTruncation"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "old";
        auto reader = os::file::open(test.path, {.lock = os::file_lock::shared});
        expect(reader.has_value()) << fatal;
        expect(os::file::open(test.path, {.lock = os::file_lock::shared}).has_value());
        os::file_options options{os::file_access::read_write, os::file_creation::create_always, os::file_lock::exclusive};
        auto failed = os::file::open(test.path, options);
        expect(!failed && failed.error() == std::errc::resource_unavailable_try_again);
        expect(reader->size() == 3u);
        expect(reader->close().has_value());
        auto writer = os::file::open(test.path, options);
        expect(writer && writer->size() == 0u);
    };

    "BorrowedFileTracksOwnerPositionWithoutClosingIt"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "abc";
        auto owner = os::file::open(test.path);
        expect(owner.has_value()) << fatal;
        std::byte byte[1]{};
        expect(owner->read(byte) == 1u && byte[0] == std::byte{'a'});
        {
            auto borrowed = os::file::borrow(owner->native_handle());
            expect(borrowed.read(byte) == 1u && byte[0] == std::byte{'b'});
        }
        expect(owner->read(byte) == 1u && byte[0] == std::byte{'c'});
    };

    "StorageInfoForDirectoriesAndFiles"_test = []
    {
        file_fixture test;
        expect(!os::storage_info(test.path));
        expect(!os::create_directory(test.path, fs::perms::owner_all)) << fatal;
        expect(os::create_directory(test.path, fs::perms::owner_all) == std::errc::file_exists);
        auto directory = os::storage_info(test.path);
        expect(directory && directory->directory);

        auto path = test.directory / "other";
        std::ofstream(path) << "data";
        auto file = os::storage_info(path);
        expect(file && !file->directory && file->size == 4u) << fatal;
        expect(file->modified == os::to_system_time(fs::last_write_time(path)));
    };

    "DirectoryReplacementAndRemoval"_test = []
    {
        file_fixture test;
        auto target = test.directory / "other";
        fs::create_directory(test.path);
        fs::create_directory(target);
        std::ofstream(test.path / "new") << "new";
        std::ofstream(target / "old") << "old";
        expect(bool(os::remove_directory(target, false, false)));
        expect(bool(os::replace_directory(test.directory / "missing", target)));
        expect(fs::exists(target / "old"));
        expect(!os::replace_directory(test.path, target)) << fatal;
        expect(!fs::exists(test.path) && !fs::exists(target / "old") && fs::exists(target / "new"));
        expect(!os::remove_directory(target, true, false));
        expect(!fs::exists(target));
    };

    "FilePublicationDoesNotOverwriteAnExistingPath"_test = []
    {
        file_fixture test;
        auto other = test.directory / "other";
        std::ofstream(test.path) << "first";
        std::ofstream(other) << "next";
        expect(static_cast<bool>(os::rename_no_replace(test.path, other)));
        expect(fs::file_size(test.path) == 5u && fs::file_size(other) == 4u);
        auto exchanged = os::exchange_paths(test.path, other);
        if (exchanged == std::errc::operation_not_supported)
        {
            expect(fs::file_size(test.path) == 5u && fs::file_size(other) == 4u);
        }
        else
        {
            expect(!exchanged && fs::file_size(test.path) == 4u && fs::file_size(other) == 5u);
        }
        fs::remove(other);
        expect(!os::rename_no_replace(test.path, other));
        expect(!fs::exists(test.path) && fs::exists(other));
    };

    "FileCopyProtectsAliasesAndLockedDestinations"_test = []
    {
        file_fixture test;
        auto target = test.directory / "other";
        std::ofstream(test.path) << std::string(40000, 'x');
        fs::create_hard_link(test.path, target);
        expect(static_cast<bool>(os::file::copy(test.path, target, true)));
        expect(fs::file_size(test.path) == 40000u);
        fs::remove(target);
        std::ofstream(target) << "old";
        auto owner = os::file::open(target, {.share = os::file_share::none});
        expect(owner.has_value()) << fatal;
        expect(static_cast<bool>(os::file::copy(test.path, target, true)));
        expect(owner->size() == 3u);
        expect(owner->close().has_value());
        expect(!os::file::copy(test.path, target, true)) << fatal;
        auto info = os::metadata(target);
        expect(info && info->type == fs::file_type::regular && info->size == 40000u);
    };

    "NamedTemporaryFilesRespectExistingPaths"_test = []
    {
        file_fixture test;
        {
            auto temp = os::file::temporary(test.path);
            expect(temp.has_value()) << fatal;
            expect(fs::exists(test.path) && !os::file::temporary(test.path));
        }
        expect(!fs::exists(test.path));
        expect(static_cast<bool>(os::unlink_file(test.directory, false)));
        expect(fs::is_directory(test.directory));
    };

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

    "PageProtectionPreservesDataAcrossPartialPages"_test = []
    {
        auto page = os::page_size();
        auto size = page + 1;
        auto bytes = static_cast<std::byte *>(os::allocate_pages(size));
        expect(bytes != nullptr) << fatal;
        expect(reinterpret_cast<std::uintptr_t>(bytes) % page == 0u);
        expect(bytes[0] == std::byte{} && bytes[page] == std::byte{});
        bytes[page] = std::byte{42};
        expect(!os::protect_pages(bytes + page, 1, os::page_access::none)) << fatal;
        bytes[0] = std::byte{7};
        expect(!os::protect_pages(bytes, size, os::page_access::read)) << fatal;
        expect(bytes[0] == std::byte{7} && bytes[page] == std::byte{42});
        expect(!os::protect_pages(bytes, size, os::page_access::read_write)) << fatal;
        bytes[page] = std::byte{};
        os::free_pages(bytes);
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

    "UtcCalendarHandlesPreEpochAndLeapDays"_test = []
    {
        std::tm value{};
        expect(os::calendar_time(-1, false, value)) << fatal;
        expect(value.tm_year == 69 && value.tm_mon == 11 && value.tm_mday == 31);
        expect(value.tm_hour == 23 && value.tm_min == 59 && value.tm_sec == 59);
        expect(value.tm_wday == 3 && value.tm_yday == 364 && value.tm_isdst == 0);

        expect(os::calendar_time(951782400, false, value)) << fatal;
        expect(value.tm_year == 100 && value.tm_mon == 1 && value.tm_mday == 29);
        expect(value.tm_wday == 2 && value.tm_yday == 59 && value.tm_hour == 0);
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

    "PinningChangesOnlyTheCallingThreadsAllowedProcessors"_test = []
    {
        std::array<os::processor_id, 2> original{};
        auto count = os::allowed_processors(original);
        if (!count && count.error() == std::errc::operation_not_supported) return;
        expect(count && *count > 0 && *count <= original.size()) << fatal;
        auto target = original[*count - 1];
        bool pinned = false;
        std::thread worker([&] {
            if (os::pin_current_thread(target)) return;
            std::array<os::processor_id, 2> current{};
            pinned = os::allowed_processors(current) == 1u && current.front() == target;
        });
        worker.join();
        expect(pinned);
        std::array<os::processor_id, 2> after{};
        expect(os::allowed_processors(after) == count);
        expect(std::ranges::equal(after, original));
        expect(os::pin_current_thread({std::numeric_limits<unsigned>::max()}) == std::errc::invalid_argument);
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

    "HelperCommandsCaptureSeparateStreamsAndKeepNonzeroStatus"_test = []
    {
        std::vector<std::string> args{os::executable_path().value().string(), "--helper", "literal $HOME ; *"};
        expect(!os::setenv("OPENSF_HELPER", "inherited")) << fatal;
        auto captured = os::capture_process(args);
        auto quiet = os::run_command(args, os::command_output::discard);
        expect(!os::unsetenv("OPENSF_HELPER"));
        expect(captured && captured->status == 7) << fatal;
        expect(captured->out == std::string(131072, 'o') + "last");
        expect(captured->err == std::string(131072, 'e'));
        expect(quiet == 7);
        args.front() = (os::executable_path().value() / "missing").string();
        expect(!os::capture_process(args));
    };

    "HelperCommandDeadlinesCoverCaptureAndWait"_test = []
    {
        using namespace std::chrono_literals;
        std::vector<std::string> args{os::executable_path().value().string(), "--helper", "wait"};
        auto started = std::chrono::steady_clock::now();
        auto captured = os::capture_process(args, 100ms);
        auto quiet = os::run_command(args, os::command_output::discard, 100ms);
        expect(!captured && captured.error() == std::errc::timed_out);
        expect(!quiet && quiet.error() == std::errc::timed_out);
        expect(std::chrono::steady_clock::now() - started < 2s);
        auto invalid = os::capture_process(args, 0ms);
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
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

    "StackSymbolsOutliveTheCaptureBuffer"_test = []
    {
        auto capture = [] {
            void * buffer[8]{};
            auto frames = os::capture_stack(buffer);
            return std::pair{os::stack_symbols(frames), frames.size()};
        };
        auto [names, count] = capture();
        expect(count > 0) << fatal;
        for (std::size_t i = 0; i < count; ++i)
        {
            expect(names[i] != nullptr && *names[i] != '\0');
        }
        expect(names[count] == nullptr);
        expect(os::stack_symbols(std::span<void * const>{})[0] == nullptr);
    };
}
