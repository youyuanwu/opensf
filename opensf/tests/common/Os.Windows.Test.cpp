#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <shlobj.h>
#include "OsFileFixture.h"

import std;
import boost.ut;
import opensf.os;

namespace os = opensf::os;

int main(int argc, char ** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--child") { return 1; }

    using namespace boost::ut;
    using opensf::tests::file_fixture;

    "SuspendedChildKeepsProcessAndThreadHandles"_test = []
    {
        auto command = L"\"" + os::executable_path().value().wstring() + L"\" --child";
        wchar_t malformed[] = L"ONLY_ONE_TERMINATOR=1";
        auto invalid = os::create_process(command, L"", malformed, CREATE_UNICODE_ENVIRONMENT);
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
        wchar_t empty[] = L"";
        auto child = os::create_process(command, L"", empty,
            CREATE_UNICODE_ENVIRONMENT | CREATE_SUSPENDED | CREATE_NO_WINDOW);
        expect(child.has_value()) << fatal;
        expect(::GetProcessId(child->process.get()) == child->id);
        expect(::GetThreadId(child->thread.get()) == child->thread_id);
        auto peer = os::open_process(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, false, child->id);
        expect(::WaitForSingleObject(child->process.get(), 0) == WAIT_TIMEOUT);
        expect(!os::terminate_process(child->process.get(), 37)) << fatal;
        child->process.reset();
        expect(peer.has_value()) << fatal;
        expect(::WaitForSingleObject(peer->get(), 5000) == WAIT_OBJECT_0);
        DWORD status{};
        expect(::GetExitCodeProcess(peer->get(), &status) && status == 37);
    };

    "SocketOwnerPreservesWinsockHandlesAndErrors"_test = []
    {
        os::socket_handle socket;
        expect(!socket.open(os::socket_protocol::tcp, AF_INET)) << fatal;
        SOCKET handle = socket.get();
        expect(!socket.set_non_blocking());
        expect(socket.shutdown(SD_BOTH).value() == WSAENOTCONN);
        expect(socket.get() == handle);
        os::socket_handle adopted(socket.release());
        expect(socket.get() == INVALID_SOCKET && adopted.get() == handle);
        expect(!adopted.close() && !adopted.close());
        expect(adopted.set_non_blocking().value() == WSAENOTSOCK);
    };

    "NamedEventCanBeSignaledThroughASeparateHandle"_test = []
    {
        auto name = L"Local\\OpenSFIpcEvent-" + std::to_wstring(os::process_id());
        auto event = os::ipc_event::create(name.c_str()).value();
        auto peer = ::OpenEventW(EVENT_MODIFY_STATE, FALSE, name.c_str());
        expect(peer != nullptr) << fatal;
        std::promise<std::error_code> result;
        os::ipc_event::service service;
        expect(!service.async_wait(event, [&](auto error) { result.set_value(error); })) << fatal;
        expect(!os::ipc_event::close(event));
        expect(!os::ipc_event::signal(peer)) << fatal;
        expect(!os::ipc_event::close(peer));
        expect(!result.get_future().get());
    };

    "ExtendedPathsPreserveUNCAndRelativeComponents"_test = []
    {
        expect(os::native_path(L"D:\\") == L"D:\\");
        expect(os::native_path(L"D:\\path") == L"\\\\?\\D:\\path");
        expect(os::native_path(L"\\\\server\\share") == L"\\\\?\\UNC\\server\\share");
        expect(os::native_path(L"D:\\path\\\\abc").native() == L"\\\\?\\D:\\path\\abc");
        expect(os::native_path(L"\\\\?\\D:\\path") == L"\\\\?\\D:\\path");
        expect(os::native_path(L"D:\\path\\..\\abc") == L"D:\\path\\..\\abc");
        expect(os::native_path(L"D:relative") == L"D:relative");
        expect(os::native_path(LR"(\??\D:\path)", os::path_format::native) == LR"(\\?\D:\path)");
        expect(os::native_path(LR"(\??\UNC\server\share\file)", os::path_format::native) ==
               LR"(\\?\UNC\server\share\file)");
    };

    "FlushWindowsVolume"_test = []
    {
        wchar_t directory[MAX_PATH]{};
        auto length = ::GetWindowsDirectoryW(directory, MAX_PATH);
        expect(length > 2 && length < MAX_PATH && directory[1] == L':') << fatal;
        auto error = os::flush_volume(directory[0]);
        if (::IsUserAnAdmin()) { expect(!error); }
        else { expect(error == std::error_code(ERROR_ACCESS_DENIED, std::system_category())); }
    };

    "FlushVolumeRejectsInvalidDrive"_test = []
    {
        expect(os::flush_volume(0) == std::errc::invalid_argument);
        expect(os::flush_volume(L'.') == std::error_code(ERROR_FILE_NOT_FOUND, std::system_category()));
    };

    "FileSharingPermitsReadersButDeniesWriters"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "original";
        auto owner = os::file::open(test.path, {.share = os::file_share::read});
        expect(owner.has_value()) << fatal;
        expect(os::file::open(test.path, {.share = os::file_share::read}).has_value());
        auto writer = os::file::open(test.path, {.access = os::file_access::write,
            .creation = os::file_creation::create_always, .share = os::file_share::all});
        expect(!writer && writer.error() == std::error_code(ERROR_SHARING_VIOLATION, std::system_category()));
        expect(owner->size() == 8u);
    };

    "DuplicateHandleOutlivesFile"_test = []
    {
        file_fixture test;
        std::ofstream(test.path) << "abc";
        HANDLE duplicate;
        {
            auto file = os::file::open(test.path);
            expect(file.has_value()) << fatal;
            auto copy = file->duplicate_handle();
            expect(copy.has_value()) << fatal;
            expect(*copy != file->native_handle());
            duplicate = reinterpret_cast<HANDLE>(*copy);
        }
        DWORD flags{};
        expect(::GetHandleInformation(duplicate, &flags) && !(flags & HANDLE_FLAG_INHERIT));
        char value{};
        DWORD count{};
        expect(::ReadFile(duplicate, &value, 1, &count, nullptr) && count == 1 && value == 'a');
        expect(::CloseHandle(duplicate) != FALSE);
    };
}
