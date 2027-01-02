#include <cstddef>
#include <cstdint>
#include "KtlTestDirectory.h"

import std;
import boost.ut;
import opensf.ktl.physical_log.format;
import opensf.ktl.system;

using boost::ut::expect;
using boost::ut::fatal;

static_assert(sizeof(RvdLogRecordHeader) == 128 && offsetof(RvdLogRecordHeader, LogId) == 32 &&
              offsetof(RvdLogRecordHeader, ThisBlockChecksum) == 120);
static_assert(sizeof(RvdLogUserRecordHeader) == 168);
static_assert(sizeof(RvdLogUserStreamCheckPointRecordHeader) == 168);
static_assert(sizeof(RvdLogPhysicalCheckpointRecord) == 136 && sizeof(RvdLogStreamInformation) == 56);
static_assert(sizeof(RvdLogMasterBlock) == 1160 && sizeof(RvdLogOnDiskConfig) == 16);
static_assert(sizeof(AsnLsnMappingEntry) == 32 && offsetof(AsnLsnMappingEntry, RecordLsn) == 16);
static_assert(sizeof(RvdLogLsnEntry) == 16 && offsetof(RvdLogLsnEntry, HeaderAndMetaDataSize) == 8);

static void CheckSequenceNumbers()
{
    RvdLogAsn asn;
    RvdLogLsn lsn;
    expect(std::bit_cast<std::uint64_t>(asn) == 0 && std::bit_cast<std::int64_t>(lsn) == -1) << fatal;
    expect(!lsn.SetIfLarger(-2) && lsn.SetIfLarger(0)) << fatal;
    expect(!lsn.SetIfLarger(0) && (lsn += 0) == RvdLogLsn::Min()) << fatal;
    RvdLogAsn high(std::uint64_t{1} << 63);
    expect(asn.SetIfLarger(high) && !asn.SetIfLarger(INT64_MAX)) << fatal;
    expect(std::bit_cast<std::uint64_t>(asn) == high.Get()) << fatal;

    constexpr unsigned workers = 4;
    constexpr unsigned iterations = 1000;
    std::latch ready(workers);
    std::atomic<unsigned> winners{};
    auto advance = [&] {
        ready.arrive_and_wait();
        for (unsigned i = 1; i <= iterations; ++i)
        {
            if (asn.SetIfLarger(high.Get() + i)) { ++winners; }
            lsn += 1;
        }
    };
    {
        std::array<std::jthread, workers> threads;
        for (auto& thread : threads) { thread = std::jthread(advance); }
    }
    expect(winners == iterations && asn.Get() == high.Get() + iterations) << fatal;
    expect(lsn.Get() == workers * iterations) << fatal;
}

void CheckPhysicalLog(KAllocator& allocator, std::filesystem::path const& file, std::wstring const& path);

static void CheckLogPath(KAllocator& allocator)
{
    RvdLogUserRecordHeader user;
    RvdLogUserStreamCheckPointRecordHeader checkpoint;
    expect(user.UserMetaData == reinterpret_cast<std::byte*>(&user + 1)) << fatal;
    expect(checkpoint.AsnLsnMappingArray == reinterpret_cast<AsnLsnMappingEntry*>(&checkpoint + 1)) << fatal;

    namespace fs = std::filesystem;
    KtlTestDirectory temporary;
    fs::path name = u8"log-\U0001f30d";
    auto file = temporary.file(name);
    auto path = temporary.path(name);
    CheckPhysicalLog(allocator, file, path);
}

namespace
{
    const boost::ut::suite<"KLogPath"> tests = []
    {
        using boost::ut::operator""_test;
        "KLogPath/SequenceNumbers"_test = [] { CheckSequenceNumbers(); };
        "KLogPath/WriteReopenAndRead"_test = [] { CheckLogPath(KtlSystem::GlobalNonPagedAllocator()); };
    };
}
