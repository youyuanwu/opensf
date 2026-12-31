#include "OsFileFixture.h"

import std;
import boost.ut;
import opensf.os;

namespace os = opensf::os;

int main()
{
    using namespace boost::ut;
    using opensf::tests::file_fixture;

    "BlockAllocationPreservesLogicalSize"_test = []
    {
        file_fixture test;
        auto file = os::file::open(test.path, {.access = os::file_access::read_write,
            .creation = os::file_creation::create_new, .allow_sparse_creation = false});
        expect(file.has_value()) << fatal;
        constexpr auto limit = std::numeric_limits<std::int64_t>::max();
        auto invalid = os::query_extents(*file, limit, 1);
        expect(!invalid && invalid.error() == std::errc::invalid_argument);
        expect(os::punch_hole(*file, 0, 0) == std::errc::invalid_argument);
        expect(os::punch_hole(*file, limit, 1) == std::errc::invalid_argument);
        expect(os::preallocate(*file, 0) == std::errc::invalid_argument);
        auto empty = os::query_extents(*file, 0, 0);
        expect(empty && !empty->count && !empty->next);

        constexpr std::size_t unit = 64 * 1024;
        auto error = os::preallocate(*file, 2 * unit);
        if (error == std::errc::operation_not_supported) { return; }
        expect(!error && file->size() == 0u) << fatal;
        std::vector<std::byte> data(2 * unit, std::byte{42});
        expect(file->write_all(data).has_value()) << fatal;
        expect(!os::preallocate(*file, unit) && file->size() == data.size()) << fatal;
        error = os::punch_hole(*file, 0, unit);
        if (error == std::errc::operation_not_supported) { return; }
        expect(!error && file->size() == data.size()) << fatal;
        expect(file->seek(0, std::ios::beg) == 0u && file->read_exact(data).has_value()) << fatal;
        expect(data.front() == std::byte{} && data[unit - 1] == std::byte{} && data[unit] == std::byte{42});
    };

    "SparseAllocationQueriesResumeAfterEachBatch"_test = []
    {
        // The temporary directory may be tmpfs, which has no FIEMAP support.
        file_fixture test(std::filesystem::current_path());
        auto file = os::file::open(test.path, {.access = os::file_access::read_write,
            .creation = os::file_creation::create_new, .allow_sparse_creation = false});
        expect(file.has_value() && !os::enable_sparse(*file)) << fatal;
        constexpr std::uint64_t stride = 256 * 1024;
        constexpr std::uint64_t count = 35;
        constexpr auto size = count * stride;
        expect(file->resize(size).has_value()) << fatal;
        std::array marker{std::byte{42}};
        for (std::uint64_t i = 0; i < count; ++i)
        {
            expect(file->write_at(i * stride, marker) == 1u) << fatal;
        }
        expect(file->flush().has_value()) << fatal;

        std::uint64_t offset = 0, found = 0;
        do
        {
            auto batch = os::query_extents(*file, offset, size - offset);
            expect(batch.has_value()) << fatal;
            for (auto const & range : std::span(batch->entries).first(batch->count))
            {
                expect(range.logical == found * stride && range.length > 0 && range.length < stride);
                ++found;
            }
            expect(!batch->next || (batch->next > offset && batch->next < size)) << fatal;
            offset = batch->next;
        } while (offset);
        expect(found == count && file->size() == size);
    };
}
