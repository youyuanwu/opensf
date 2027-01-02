#include "OsFileFixture.h"

import std;
import boost.ut;
import opensf.os;

namespace os = opensf::os;
using opensf::tests::file_fixture;
using namespace boost::ut;

namespace
{
    struct result
    {
        std::error_code error;
        std::size_t bytes;
        std::thread::id thread;
    };

    result wait(auto submit)
    {
        std::promise<result> done;
        auto future = done.get_future();
        submit([&](std::error_code error, std::size_t bytes) {
            done.set_value({error, bytes, std::this_thread::get_id()});
        });
        return future.get();
    }

    void check_transfers()
    {
        file_fixture test;
        std::ofstream(test.path).close();
        os::async_file_service service;
        auto file = service.open(test.path, os::file_access::read_write);
        expect(file.has_value()) << fatal;

        // More buffers than fit in a single native request, with EOF inside the last buffer.
        std::array<std::byte, 257> source;
        std::array<std::span<std::byte const>, 258> writes{};
        for (std::size_t i = 0; i < source.size(); ++i)
        {
            source[i] = static_cast<std::byte>(i);
            writes[i + 1] = {&source[i], 1};
        }
        auto write = wait([&](auto done) { file->async_write_at(31, writes, done); });
        expect(!write.error && write.bytes == source.size() && write.thread != std::this_thread::get_id()) << fatal;
        expect(!wait([&](auto done) { file->async_flush(done); }).error);
        std::array<std::byte, 260> target{};
        std::span<std::byte> reads[] = {{target.data(), 3}, {target.data() + 3, 257}};
        auto read = wait([&](auto done) { file->async_read_at(31, reads, done); });
        expect(!read.error && read.bytes == source.size());
        expect(std::equal(source.begin(), source.end(), target.begin()));
        auto eof = wait([&](auto done) { file->async_read_at(31 + source.size(), reads, done); });
        expect(!eof.error && eof.bytes == 0u);
        auto invalid = wait([&](auto done) {
            file->async_read_at(std::numeric_limits<std::uint64_t>::max(), reads, done);
        });
        expect(invalid.error == std::errc::invalid_argument && invalid.bytes == 0u);
        std::stop_source stop;
        stop.request_stop();
        auto canceled = wait([&](auto done) { file->async_write_at(512, writes, done, stop.get_token()); });
        expect(canceled.error == std::errc::operation_canceled && canceled.bytes == 0u);
        auto skipped = wait([&](auto done) { file->async_flush(done, stop.get_token()); });
        expect(skipped.error == std::errc::operation_canceled && skipped.bytes == 0u);
        expect(std::filesystem::file_size(test.path) == 31 + source.size());

        auto reader = service.open(test.path, os::file_access::read);
        expect(reader.has_value()) << fatal;
        auto denied = wait([&](auto done) { reader->async_write_at(31, writes, done); });
        expect(bool(denied.error) && denied.bytes == 0u);
    }
}

int main()
{
    "NativeFileTransfers"_test = [] { check_transfers(); };
    "DirectReadStopsAtUnalignedEndOfFile"_test = [] {
        file_fixture test(std::filesystem::current_path());
        std::ofstream(test.path, std::ios::binary) << "tail";
        os::async_file_service service;
        auto source = os::file::open(test.path, {.direct_io = true});
        expect(source.has_value()) << fatal;
        auto file = service.bind(*source);
        expect(file.has_value()) << fatal;
        auto size = os::page_size();
        std::unique_ptr<void, decltype(&os::free_pages)> page(os::allocate_pages(size), os::free_pages);
        expect(page != nullptr) << fatal;
        std::span<std::byte> reads[] = {{static_cast<std::byte*>(page.get()), size}};
        auto read = wait([&](auto done) { file->async_read_at(0, reads, done); });
        expect(!read.error && read.bytes == 4u) << read.error.message() << fatal;
        expect(std::memcmp(page.get(), "tail", 4) == 0);
    };
    "MissingFileUsesNativeErrorCategory"_test = [] {
        file_fixture test;
        os::async_file_service service;
        auto missing = service.open(test.path, os::file_access::read);
        expect(!missing && missing.error() == os::native_error_code(missing.error().value()));
    };
    "BindingRetainsTheOpenFileAfterSourceClose"_test = [] {
        file_fixture test;
        os::async_file_service service;
        auto source = os::file::open(test.path, {.access = os::file_access::read_write,
            .creation = os::file_creation::create_new});
        expect(source.has_value()) << fatal;
        auto original = test.directory / "other";
        std::filesystem::rename(test.path, original);
        std::ofstream(test.path) << "replacement";
        auto bound = service.bind(*source);
        expect(bound.has_value() && source->is_open()) << fatal;
        expect(source->close().has_value()) << fatal;
        auto invalid = service.bind(*source);
        expect(!invalid && invalid.error() == std::errc::bad_file_descriptor);

        std::span<std::byte const> writes[] = {std::as_bytes(std::span("ok", 2))};
        auto write = wait([&](auto done) { bound->async_write_at(3, writes, done); });
        expect(!write.error && write.bytes == 2u && bound->flush().has_value()) << fatal;
        expect(std::filesystem::file_size(original) == 5u && std::filesystem::file_size(test.path) == 11u);

        auto reader = os::file::open(original);
        expect(reader.has_value()) << fatal;
        auto readOnly = service.bind(*reader);
        expect(readOnly.has_value()) << fatal;
        auto denied = wait([&](auto done) { readOnly->async_write_at(0, writes, done); });
        expect(bool(denied.error) && denied.bytes == 0u);
        std::array<std::byte, 2> data{};
        std::span<std::byte> reads[] = {data};
        auto read = wait([&](auto done) { readOnly->async_read_at(3, reads, done); });
        expect(!read.error && read.bytes == 2u && data[0] == std::byte{'o'} && data[1] == std::byte{'k'});
        expect(reader->seek(0, std::ios::cur) == 0u);
    };
    "MutableWriteBuffersAreCopiedBeforeSubmissionReturns"_test = [] {
        file_fixture test;
        std::ofstream(test.path).close();
        os::async_file_service service(1);
        auto file = service.open(test.path, os::file_access::read_write);
        expect(file.has_value()) << fatal;

        std::array source{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}};
        std::latch release(1);
        file->async_read_at(0, {}, [&](auto, auto) { release.wait(); });
        std::promise<result> first, second;
        std::span<std::byte> pair[] = {{&source[0], 1}, {&source[1], 1}};
        std::span<std::byte> rest[] = {{&source[2], 1}, {}, {&source[3], 1}, {&source[4], 1}};
        file->async_write_at(0, pair, [&](auto ec, auto bytes) { first.set_value({ec, bytes, {}}); });
        file->async_write_at(2, rest, [&](auto ec, auto bytes) { second.set_value({ec, bytes, {}}); });
        std::ranges::fill(pair, std::span<std::byte>{});
        std::ranges::fill(rest, std::span<std::byte>{});
        release.count_down();
        auto a = first.get_future().get();
        auto b = second.get_future().get();
        expect(!a.error && a.bytes == 2u && !b.error && b.bytes == 3u);

        std::array<std::byte, 6> target{};
        std::span<std::byte> reads[] = {{target.data(), 2}, {target.data() + 2, 1}, {target.data() + 3, 3}};
        auto read = wait([&](auto done) { file->async_read_at(0, reads, done); });
        expect(!read.error && read.bytes == source.size());
        expect(std::equal(source.begin(), source.end(), target.begin()));
        auto empty = wait([&](auto done) { file->async_write_at(0, {}, done); });
        expect(!empty.error && empty.bytes == 0u);
    };
    "ShutdownDrainsTransfersStartedByFlushCompletion"_test = [] {
        file_fixture test;
        std::ofstream(test.path) << "x";
        std::byte byte{};
        bool completed = false;
        {
            os::async_file_service service(1);
            auto file = service.open(test.path, os::file_access::read_write);
            expect(file.has_value()) << fatal;
            file->async_flush([owner = *file, &byte, &completed](auto error, auto) mutable {
                if (error) { return; }
                std::span<std::byte> reads[] = {{&byte, 1}};
                owner.async_read_at(0, reads, [&completed](auto ec, auto bytes) {
                    completed = !ec && bytes == 1;
                });
            });
        }
        expect(completed && byte == std::byte{'x'});
    };
    "ServiceDrainsAcceptedTransfersAndCopiesDescriptors"_test = [] {
        file_fixture test;
        std::ofstream(test.path).close();
        std::atomic<unsigned> completed = 0;
        std::latch release(1);
        {
            os::async_file_service service(1);
            auto file = service.open(test.path, os::file_access::read_write);
            expect(file.has_value()) << fatal;
            file->async_read_at(0, {}, [&](auto, auto) { release.wait(); });
            for (unsigned i = 0; i < 32; ++i)
            {
                std::span<std::byte const> data[] = {std::as_bytes(std::span("ok", 2))};
                file->async_write_at(2 * i, data, [&](auto error, auto bytes) {
                    if (!error && bytes == 2) { ++completed; }
                });
                data[0] = {};
            }
            release.count_down();
        }
        expect(completed.load() == 32u && std::filesystem::file_size(test.path) == 64u);
    };
}
