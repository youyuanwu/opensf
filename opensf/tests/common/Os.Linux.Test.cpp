#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>
#include "OsFileFixture.h"

import std;
import boost.ut;
import opensf.os;

namespace os = opensf::os;
namespace ipc = opensf::os::ipc_socket;
namespace fs = std::filesystem;

static std::future<ipc::result> submit(auto start)
{
    using namespace boost::ut;
    auto promise = std::make_shared<std::promise<ipc::result>>();
    auto ready = promise->get_future();
    expect(!start([promise](ipc::result result) { promise->set_value(result); })) << fatal;
    return ready;
}

int main()
{
    using namespace boost::ut;
    using opensf::tests::file_fixture;

    "RawLeaseClockIgnoresWallOffsetAndTruncatesSubticks"_test = []
    {
        // Just past double's exact integer range, rounding would advance one tick.
        constexpr std::int64_t raw = 9'007'199'254'740'999;
        expect(os::timestamp_to_ticks(raw, 12345) == raw / 100);
        expect(os::timestamp_to_ticks(raw + 1) == raw / 100 + 1);
        expect(os::timestamp_to_ticks(-199) == -1);
    };

    "ResolverDoesNotInventPerAdapterSettings"_test = []
    {
        expect(os::ipv4_dns_servers_by_adapter().value().empty());
        auto gateways = os::ipv4_gateways_by_adapter();
        expect(!gateways && gateways.error() == std::errc::operation_not_supported);
    };

    "ProcessDataSizeCountsUntouchedWritablePages"_test = []
    {
        os::process_metrics_reader reader;
        auto unopened = reader.data_size();
        expect(!unopened && unopened.error() == std::errc::bad_file_descriptor);
        expect(!reader.open()) << fatal;

        // The mapping contributes to virtual size immediately, but only
        // counts as data once writable. No pages need to be resident.
        auto bytes = os::page_size() * 64;
        auto before = reader.data_size().value();
        auto region = ::mmap(nullptr, bytes, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        expect(region != MAP_FAILED) << fatal;
        auto readOnly = reader.data_size();
        auto changed = ::mprotect(region, bytes, PROT_READ | PROT_WRITE);
        auto writable = reader.data_size();
        expect(::munmap(region, bytes) == 0);
        expect(changed == 0);
        expect(readOnly == before);
        expect(writable == before + bytes);
    };

    "ProcessSnapshotIncludesPeaksAndLiveThreads"_test = []
    {
        os::process_metrics_reader reader;
        expect(!reader.open()) << fatal;
        auto before = reader.read().value();
        expect(before.data_size > 0 && before.virtual_size >= before.data_size);
        expect(before.resident_size > 0 && before.peak_resident_size >= before.resident_size);
        expect(before.peak_virtual_size >= before.virtual_size);
        expect(before.thread_count > 0);

        std::latch release(1);
        std::thread worker([&] { release.wait(); });
        auto active = reader.read();
        release.count_down();
        worker.join();
        expect(active && active->thread_count == before.thread_count + 1);
    };

    "SpawnPassesLiteralArgumentsAndLeavesReapingToCaller"_test = []
    {
        std::vector<std::string> argv{
            "/bin/sh", "-c", R"(test "$1" = 'literal $HOME ; *' && test "$2" = '' && test "$PWD" = /tmp &&
                test -z "$OPENSF_PARENT_ONLY" && test "$CHILD_VALUE" = "$3" && exit 37; exit 1)",
            "child", "literal $HOME ; *", "", ""};
        expect(!os::setenv("OPENSF_PARENT_ONLY", "not inherited")) << fatal;
        for (bool supplyEnvironment : {false, true})
        {
            std::vector<std::string> environment;
            if (supplyEnvironment)
            {
                environment.emplace_back("CHILD_VALUE=two words");
                argv.back() = "two words";
            }
            auto child = os::spawn_process(argv, environment, "/tmp");
            expect(child && *child > 0) << fatal;
            int status{};
            expect(::waitpid(*child, &status, 0) == *child && WIFEXITED(status) && WEXITSTATUS(status) == 37);
        }
        expect(!os::unsetenv("OPENSF_PARENT_ONLY"));

        file_fixture test;
        auto missing = os::spawn_process(argv, {}, test.path.string());
        expect(!missing && missing.error() == std::errc::no_such_file_or_directory);
        argv.back() = std::string("a\0b", 3);
        auto invalid = os::spawn_process(argv);
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
    };

    "TerminatingASpawnedChildPreservesSignalStatus"_test = []
    {
        std::vector<std::string> argv{"/bin/sleep", "5"};
        auto child = os::spawn_process(argv);
        expect(child && *child > 0) << fatal;
        expect(!os::terminate_process(*child));
        int status{};
        expect(::waitpid(*child, &status, 0) == *child && WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
    };

    "NativeCommandHandlesDoNotReapOrKillOnClose"_test = []
    {
        char environment[] = "FIRST=one\0SECOND=two words\0";
        auto child = os::create_process(
            R"("\bin\sh" -c "test \"$FIRST\" = one && test \"$SECOND\" = \"two words\" && test -z \"$1\" && exit 37" sh "")",
            "/tmp", environment, 0);
        expect(child && child->process && !child->thread) << fatal;
        auto pid = static_cast<pid_t>(child->id);
        auto peer = os::open_process(0, false, child->id);
        expect(peer && peer->get() == child->process.get()) << fatal;
        child->process.reset();
        peer->reset();
        int status{};
        expect(::waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 37);
    };

    "NativeCommandRejectsMalformedInput"_test = []
    {
        auto quoted = os::create_process("\"unterminated", "", {}, 0);
        expect(!quoted && quoted.error() == std::errc::invalid_argument);
        std::string malformed = "NO_TERMINATOR=1";
        auto block = os::create_process("/bin/true", "", malformed, 0);
        expect(!block && block.error() == std::errc::invalid_argument);
    };

    "CommandTimeoutDoesNotWaitForInheritedExitPipe"_test = []
    {
        using namespace std::chrono_literals;
        auto start = std::chrono::steady_clock::now();
        auto output = os::capture_process(std::vector<std::string>{"/bin/sh", "-c", "/bin/sleep 1; exit 0"}, 100ms);
        expect(!output && output.error() == std::errc::timed_out);
        expect(std::chrono::steady_clock::now() - start < 800ms);
    };

    "ProcessObservationDoesNotReapTheChild"_test = []
    {
        using namespace std::chrono_literals;
        int gate[2];
        expect(::pipe2(gate, O_CLOEXEC) == 0) << fatal;
        auto pid = ::fork();
        if (pid == 0)
        {
            ::close(gate[1]);
            char byte;
            while (::read(gate[0], &byte, 1) < 0 && errno == EINTR) {}
            ::_exit(37);
        }
        ::close(gate[0]);
        expect(pid > 0) << fatal;

        std::promise<void> changed;
        std::once_flag once;
        std::promise<std::error_code> observed;
        os::process_wait::service service([&] { std::call_once(once, [&] { changed.set_value(); }); });
        auto running = os::process_wait::try_reap(pid);
        expect(!running && running.error() == std::errc::resource_unavailable_try_again);
        auto setup = service.async_wait(pid, [&](auto error) { observed.set_value(error); });
        ::close(gate[1]);
        expect(!setup) << fatal;
        auto exit = observed.get_future();
        expect(exit.wait_for(2s) == std::future_status::ready && !exit.get());
        expect(changed.get_future().wait_for(2s) == std::future_status::ready);
        auto status = os::process_wait::try_reap(pid);
        expect(status && WIFEXITED(*status) && WEXITSTATUS(*status) == 37);
        auto reaped = os::process_wait::try_reap(pid);
        expect(!reaped && reaped.error() == std::errc::no_child_process);
    };

    "ProcessObservationsCancelIndependentlyAndDrainOnShutdown"_test = []
    {
        using namespace std::chrono_literals;
        std::promise<std::error_code> first, second;
        auto canceled = first.get_future();
        auto drained = second.get_future();
        {
            os::process_wait::service service([] {});
            std::stop_source stop;
            expect(!service.async_wait(::getpid(), [&](auto error) { first.set_value(error); }, stop.get_token())) << fatal;
            expect(!service.async_wait(::getpid(), [&](auto error) { second.set_value(error); })) << fatal;
            stop.request_stop();
            expect(canceled.wait_for(2s) == std::future_status::ready && canceled.get() == std::errc::operation_canceled);
            expect(drained.wait_for(0s) == std::future_status::timeout);
            expect(service.async_wait(::getpid(), [](auto) { std::terminate(); }, stop.get_token())
                == std::errc::operation_canceled);
        }
        expect(drained.wait_for(0s) == std::future_status::ready && drained.get() == std::errc::operation_canceled);
    };

    "DescriptorReadinessIsOneShotAndBorrowsTheSocket"_test = []
    {
        using namespace std::chrono_literals;
        using loop = os::descriptor_loop;
        int pair[2];
        expect(::socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, pair) == 0) << fatal;
        os::socket_handle local(pair[0]), remote(pair[1]);
        expect(::send(remote.get(), "x", 1, MSG_NOSIGNAL) == 1) << fatal;

        std::mutex mutex;
        std::condition_variable ready;
        std::vector<std::pair<std::uint64_t, unsigned>> reports;
        {
            loop service([&](std::error_code error, std::uint64_t token, unsigned events) {
                std::lock_guard guard(mutex);
                reports.emplace_back(error ? 0 : token, events);
                ready.notify_one();
            });
            auto next = [&](std::uint64_t token, unsigned events) {
                std::unique_lock guard(mutex);
                if (!ready.wait_for(guard, 2s, [&] { return !reports.empty(); })) { return false; }
                auto report = reports.front();
                reports.erase(reports.begin());
                return report.first == token && (report.second & events) == events;
            };

            expect(service.add(local.get(), 0) == std::errc::invalid_argument);
            expect(!service.add(local.get(), 1) && !service.add(remote.get(), 2)) << fatal;
            expect(!service.arm(remote.get(), 2, loop::writable) && next(2, loop::writable)) << fatal;
            // Leave the byte unread: another notification requires an explicit rearm.
            expect(!service.arm(local.get(), 1, loop::readable) && next(1, loop::readable)) << fatal;
            expect(!service.arm(remote.get(), 2, loop::writable) && next(2, loop::writable)) << fatal;
            expect(!service.arm(local.get(), 1, loop::readable) && next(1, loop::readable)) << fatal;
            expect(!service.remove(local.get()) && !service.remove(remote.get())) << fatal;
            expect(service.arm(local.get(), 1, loop::readable) == std::errc::no_such_file_or_directory);
            expect(!service.add(local.get(), 3) && !service.arm(local.get(), 3, loop::readable)) << fatal;
            expect(next(3, loop::readable)) << fatal;
        }
        char byte{};
        expect(::recv(local.get(), &byte, 1, MSG_DONTWAIT) == 1 && byte == 'x');
    };

    "SocketOwnerPreservesFlagsAndTransfersTheDescriptor"_test = []
    {
        os::socket_handle socket;
        expect(!socket.open(os::socket_protocol::tcp, AF_INET)) << fatal;
        int fd = socket.get();
        expect(::fcntl(fd, F_GETFD) == FD_CLOEXEC);
        int flags = ::fcntl(fd, F_GETFL);
        expect(flags >= 0 && !(flags & O_NONBLOCK)) << fatal;
        expect(!socket.set_non_blocking() && ::fcntl(fd, F_GETFL) == (flags | O_NONBLOCK));
        expect(socket.open(os::socket_protocol::udp, -1) == std::errc::address_family_not_supported);
        expect(!os::socket_handle::supports_family(-1));
        expect(socket.get() == fd && socket.shutdown(SHUT_RDWR) == std::errc::not_connected);

        os::socket_handle moved(std::move(socket));
        expect(socket.get() == os::socket_handle::invalid && !socket.close());
        {
            os::socket_handle adopted(moved.release());
            expect(moved.get() == os::socket_handle::invalid && adopted.get() == fd);
            expect(::fcntl(fd, F_GETFD) == FD_CLOEXEC);
        }
        expect(::fcntl(fd, F_GETFD) == -1 && errno == EBADF);
    };

    "TcpListenerReuseAndKeepaliveMatchNativeOptions"_test = []
    {
        using namespace std::chrono_literals;
        os::socket_handle socket;
        expect(!socket.open(os::socket_protocol::tcp, AF_INET)) << fatal;
        auto option = [&](int level, int name) {
            int value = 0;
            socklen_t size = sizeof(value);
            expect(::getsockopt(socket.get(), level, name, &value, &size) == 0) << fatal;
            return value;
        };
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        std::error_code reuseError;
        expect(!socket.bind_listener(reinterpret_cast<sockaddr const &>(address), sizeof(address), reuseError)) << fatal;
        expect(!reuseError && option(SOL_SOCKET, SO_REUSEADDR) == 1);
        expect(!socket.set_no_delay(true) && option(IPPROTO_TCP, TCP_NODELAY) == 1);
        expect(!socket.enable_keepalive(7500ms)) << fatal;
        expect(option(SOL_SOCKET, SO_KEEPALIVE) == 1);
        expect(option(IPPROTO_TCP, TCP_KEEPIDLE) == 7);
        expect(option(IPPROTO_TCP, TCP_KEEPINTVL) == 1);
        expect(!socket.close()) << fatal;
        auto size = socket.buffer_size(os::socket_buffer::receive);
        expect(!size && size.error() == std::errc::bad_file_descriptor);
    };

    "SocketShutdownLeavesTheReadSideOpen"_test = []
    {
        int pair[2];
        expect(::socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, pair) == 0) << fatal;
        os::socket_handle local(pair[0]), remote(pair[1]);
        expect(!local.shutdown(SHUT_WR)) << fatal;
        char byte{};
        expect(::recv(remote.get(), &byte, 1, MSG_DONTWAIT) == 0);
        expect(::send(remote.get(), "x", 1, MSG_NOSIGNAL) == 1);
        expect(::recv(local.get(), &byte, 1, MSG_DONTWAIT) == 1 && byte == 'x');
        expect(!local.close() && !local.close() && !local.shutdown(SHUT_RDWR));
    };

    "ChildProcessCanSignalAnInheritedEventDescriptor"_test = []
    {
        auto event = os::ipc_event::create().value();
        expect((::fcntl(event, F_GETFD) & FD_CLOEXEC) != 0);
        auto child = ::fork();
        if (child == 0) ::_exit(os::ipc_event::signal(event) ? 1 : 0);
        expect(child > 0) << fatal;
        int status{};
        expect(::waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0) << fatal;
        std::promise<std::error_code> result;
        os::ipc_event::service service;
        expect(!service.async_wait(event, [&](auto error) { result.set_value(error); })) << fatal;
        expect(!os::ipc_event::close(event));
        expect(!result.get_future().get());
    };

    "IpcSocketPreservesAbstractAddressAndPacketBoundaries"_test = []
    {
        auto address = (std::uint64_t{0x5346} << 32) | os::process_id();
        int listener = ipc::listen(address).value();
        ipc::service service;
        auto accepted = submit([&](auto done) { return service.async_accept(listener, done); });
        int peer = ::socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
        expect(peer >= 0) << fatal;
        sockaddr_un endpoint{};
        endpoint.sun_family = AF_UNIX;
        std::memcpy(endpoint.sun_path + 1, &address, sizeof(address));
        expect(::connect(peer, reinterpret_cast<sockaddr *>(&endpoint), sizeof(endpoint)) == 0) << fatal;
        int socket = accepted.get().value();
        ipc::close(listener);
        expect((::fcntl(socket, F_GETFD) & FD_CLOEXEC) != 0);
        expect(::send(peer, "abc", 3, 0) == 3 && ::send(peer, "d", 1, 0) == 1) << fatal;
        std::array<std::byte, 8> buffer{};
        auto receive = [&](auto done) { return service.async_receive(socket, buffer, false, done); };
        expect(submit(receive).get() == 3 && buffer[2] == std::byte{'c'});
        expect(submit(receive).get() == 1 && buffer[0] == std::byte{'d'});
        ipc::close(peer);
        auto closed = submit(receive).get();
        expect(!closed && closed.error() == std::errc::broken_pipe);
        ipc::close(socket);
        auto refused = submit([&](auto done) { return service.async_connect(address, done); }).get();
        expect(!refused && refused.error() == std::errc::connection_refused);
    };

    "RightsPacketsReportPayloadBytesAndDeliverDescriptors"_test = []
    {
        int pair[2];
        expect(::socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, pair) == 0) << fatal;
        ipc::service service;
        auto event = os::ipc_event::create().value();
        for (std::size_t size : {1u, 4u, 8u})
        {
            alignas(cmsghdr) std::byte control[CMSG_SPACE(sizeof(int))]{};
            std::byte payload[8]{};
            iovec data{payload, size};
            msghdr message{};
            message.msg_iov = &data;
            message.msg_iovlen = 1;
            message.msg_control = control;
            message.msg_controllen = sizeof(control);
            auto header = CMSG_FIRSTHDR(&message);
            header->cmsg_level = SOL_SOCKET;
            header->cmsg_type = SCM_RIGHTS;
            header->cmsg_len = CMSG_LEN(sizeof(int));
            std::memcpy(CMSG_DATA(header), &event, sizeof(event));
            expect(::sendmsg(pair[0], &message, 0) == static_cast<ssize_t>(size)) << fatal;

            int received = -1;
            auto result = submit([&](auto done) {
                return service.async_receive(pair[1], std::as_writable_bytes(std::span(&received, 1)), true, done);
            }).get();
            expect(result == static_cast<int>(std::min(size, sizeof(int)))) << fatal;
            expect(received >= 0 && received != event && (::fcntl(received, F_GETFD) & FD_CLOEXEC)) << fatal;
            expect(!os::ipc_event::signal(received)) << fatal;
            std::uint64_t counter{};
            expect(::read(event, &counter, sizeof(counter)) == sizeof(counter) && counter == 1);
            expect(!os::ipc_event::close(received));
        }
        expect(!os::ipc_event::close(event));
        ipc::close(pair[0]);
        ipc::close(pair[1]);
    };

    "MismatchedRightsPacketReleasesReceivedDescriptors"_test = []
    {
        int pair[2], pipe[2];
        expect(::socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, pair) == 0) << fatal;
        expect(::pipe2(pipe, O_CLOEXEC | O_NONBLOCK) == 0) << fatal;
        ipc::service service;
        int writers[] = {pipe[1], pipe[1]};
        auto sent = submit([&](auto done) {
            return service.async_send(pair[0], std::as_bytes(std::span(writers)), true, done);
        });
        expect(sent.get() == 0) << fatal;
        ::close(pipe[1]);
        std::array<std::byte, sizeof(int)> one{};
        auto received = submit([&](auto done) { return service.async_receive(pair[1], one, true, done); }).get();
        expect(!received && received.error() == std::errc::invalid_argument);
        // EOF rather than EAGAIN proves no duplicate of the write end is still open.
        expect(::read(pipe[0], one.data(), 1) == 0);
        ::close(pipe[0]);
        ipc::close(pair[0]);
        ipc::close(pair[1]);
    };

    "BlockedSendCanBeCancelledWithoutStoppingReceives"_test = []
    {
        int pair[2];
        expect(::socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, pair) == 0) << fatal;
        std::array<std::byte, 4096> packet{};
        while (::send(pair[0], packet.data(), packet.size(), 0) > 0) {}
        expect(errno == EAGAIN) << fatal;
        ipc::service service;
        std::stop_source stop;
        auto blocked = submit([&](auto done) {
            return service.async_send(pair[0], packet, false, done, stop.get_token());
        });
        std::array<std::byte, 4> reply{};
        auto incoming = submit([&](auto done) { return service.async_receive(pair[0], reply, false, done); });
        expect(::send(pair[1], "ok", 2, 0) == 2) << fatal;
        expect(incoming.get() == 2 && reply[0] == std::byte{'o'});
        stop.request_stop();
        auto cancelled = blocked.get();
        expect(!cancelled && cancelled.error() == std::errc::operation_canceled);
        ipc::close(pair[0]);
        ipc::close(pair[1]);
    };

    "NativePathsPreserveBackslashesWithoutChangingPortableDefaults"_test = []
    {
        fs::path name = R"(dir/file\name)";
        expect(os::native_path(name) == "dir/file/name");
        expect(os::native_path(name, os::path_format::native) == name);
    };

    "DriveLetterVolumeFlushIsUnsupported"_test = []
    {
        expect(os::flush_volume(L'C') == std::errc::operation_not_supported);
    };

    "FileAccessDiagnostics"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "data";
        auto diagnostics = os::file_access_diagnostics(test.path);
        expect(diagnostics.contains("fsuid=") && diagnostics.contains("fsgid="));
    };

    "DirectoryCreationAppliesModeBeforeUmask"_test = []
    {
        file_fixture test;
        auto mask = ::umask(0021);
        auto error = os::create_directory(test.path, fs::perms::all & ~fs::perms::others_write);
        ::umask(mask);
        expect(!error) << fatal;
        struct stat info{};
        expect(::stat(test.path.c_str(), &info) == 0 && (info.st_mode & 0777) == 0754);
    };

    "FileOpenWithPermissions"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {.access = os::file_access::write,
            .creation = os::file_creation::create_new, .permissions = fs::perms::owner_read | fs::perms::owner_write});
        expect(file.has_value()) << fatal;
        auto fd = static_cast<int>(file->native_handle());
        expect((::fcntl(fd, F_GETFL) & O_ACCMODE) == O_WRONLY);
        struct stat info{};
        expect(::fstat(fd, &info) == 0) << fatal;
        expect((info.st_mode & 0777) == 0600);
    };

    "FileChmod"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "a";
        expect(::chmod(test.path.c_str(), 0750) == 0) << fatal;
        expect(!os::set_file_attributes(test.path, true, 0)) << fatal;
        struct stat info{};
        expect(::stat(test.path.c_str(), &info) == 0 && (info.st_mode & 0777) == 0550);
        expect(!os::set_file_attributes(test.path, false, 0)) << fatal;
        expect(::stat(test.path.c_str(), &info) == 0 && (info.st_mode & 0777) == 0750);
        auto file = os::file::open(test.path);
        expect(file.has_value()) << fatal;
        std::byte value[1]{};
        expect(file->read_exact(value).has_value() && value[0] == std::byte{'a'});
    };

    "CopyPreservesPermissions"_test = []
    {
        file_fixture test;
        auto target = test.directory / "other";
        std::ofstream(test.path) << "data";
        expect(::chmod(test.path.c_str(), 0500) == 0) << fatal;
        expect(!os::file::copy(test.path, target, false)) << fatal;
        struct stat info{};
        expect(::stat(target.c_str(), &info) == 0 && (info.st_mode & 0777) == 0500);
    };

    "DuplicateDescriptorOutlivesFile"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "abc";
        int fd;
        {
            auto file = os::file::open(test.path);
            expect(file.has_value()) << fatal;
            auto duplicate = file->duplicate_handle();
            expect(duplicate.has_value()) << fatal;
            fd = static_cast<int>(*duplicate);
            expect(fd != file->native_handle());
        }
        expect(::fcntl(fd, F_GETFD) == FD_CLOEXEC);
        char value{};
        expect(::read(fd, &value, 1) == 1 && value == 'a');
        expect(::close(fd) == 0);
    };

    "CloseFailureDetachesDescriptor"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {os::file_access::write, os::file_creation::create_new});
        expect(file.has_value()) << fatal;
        expect(::close(static_cast<int>(file->native_handle())) == 0) << fatal;
        auto closed = file->close();
        expect(!closed && closed.error() == std::errc::bad_file_descriptor);
        expect(!file->is_open() && file->close().has_value());
    };

    "WriteThroughFilesUseSyncAndCloseOnExec"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {.access = os::file_access::read_write,
            .creation = os::file_creation::create_new, .permissions = fs::perms::owner_all, .write_through = true});
        expect(file.has_value()) << fatal;
        auto fd = static_cast<int>(file->native_handle());
        expect((::fcntl(fd, F_GETFL) & O_SYNC) == O_SYNC);
        expect(::fcntl(fd, F_GETFD) == FD_CLOEXEC);
    };

    "DirectFileTransfers"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "data";
        auto file = os::file::open(test.path, {.access = os::file_access::read_write, .direct_io = true,
            .write_through = true});
        if (!file && (file.error() == std::errc::invalid_argument || file.error() == std::errc::operation_not_supported))
        {
            return; // Some filesystems do not support O_DIRECT.
        }
        expect(file.has_value()) << fatal;
        auto flags = ::fcntl(static_cast<int>(file->native_handle()), F_GETFL);
        expect((flags & (O_DIRECT | O_SYNC)) == (O_DIRECT | O_SYNC));
        alignas(4096) std::array<std::byte, 4096> data{};
        auto invalid = file->read(std::span(data).subspan(1));
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
        auto unaligned = file->write_at(1, data);
        expect(!unaligned && unaligned.error() == std::errc::invalid_argument);
        data.back() = std::byte{42};
        expect(file->write_all(data).has_value()) << fatal;
        expect(file->seek(0, std::ios::beg) == 0u) << fatal;
        data.fill(std::byte{});
        expect(file->read_exact(data).has_value() && data.back() == std::byte{42});
    };
}
