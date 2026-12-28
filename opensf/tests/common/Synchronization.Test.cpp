#include "BitScan.h"
#include "DecimalPrefix.h"
#include "RetryOnce.h"
#include "Common/Atomics.h"
#include "Common/Win32Types.h"
#include <windef.h>

import std;
import boost.ut;

static_assert(std::is_same_v<Common::atomic_long::value_type, LONG>);
static_assert(std::is_same_v<Common::Win32ULong, ULONG>);
static_assert(std::is_same_v<Common::Win32ULong, DWORD>);

int main()
{
    using namespace boost::ut;
    using opensf::compat::decimal_prefix;
    using opensf::compat::try_once;

    "ParseTests/DecimalPrefix"_test = []
    {
        expect(decimal_prefix("\t +123ms") == 123);
        expect(decimal_prefix(" -42.5") == -42);
        expect(decimal_prefix("+-42") == 0);
        expect(decimal_prefix("0xff") == 0);
        expect(decimal_prefix(" \t") == 0);
        expect(decimal_prefix("+") == 0);
        expect(decimal_prefix("2147483648") == 0);
    };

    "InitOnceRetriesFailureAndPublishesToAllWaiters"_test = []
    {
        constexpr int count = 8;
        std::latch arriving{count};
        std::atomic<int> attempts{0};
        int published = 0;
        void * once = nullptr;
        auto initialize = [&] {
            if (++attempts == 1)
            {
                arriving.wait();
                return false;
            }
            published = 42;
            return true;
        };

        std::array<int, count> results{};
        {
            std::array<std::jthread, count> callers;
            for (std::size_t i = 0; i < callers.size(); ++i)
            {
                callers[i] = std::jthread([&, i]
                {
                    arriving.count_down();
                    if (try_once(once, initialize)) results[i] = published;
                });
            }
        }
        expect(eq(std::count(results.begin(), results.end(), 0), 1));
        expect(eq(std::count(results.begin(), results.end(), 42), count - 1));
        expect(try_once(once, initialize));
        expect(eq(attempts.load(), 2));
    };

    "ThrowingInitializerDoesNotStrandTheNextCaller"_test = []
    {
        void * once = nullptr;
        auto fail = []() -> bool { throw std::runtime_error("init failed"); };
        expect(throws<std::runtime_error>([&] { try_once(once, fail); }));
        int value = 7;
        int * result = nullptr;
        auto status = try_once(once, [&] {
            result = &value;
            return value;
        });
        expect(status == value);
        expect(result == &value);
    };

    "BitScansSelectTheOuterSetBitsAndLeaveZeroAlone"_test = []
    {
        using opensf::compat::first_set_bit;
        using opensf::compat::last_set_bit;
        unsigned index = 99;
        expect(!first_set_bit(index, 0u));
        expect(!last_set_bit(index, 0u));
        expect(!first_set_bit(index, 0ull));
        expect(!last_set_bit(index, 0ull));
        expect(eq(index, 99u));
        expect(first_set_bit(index, 0x80000004u) && index == 2);
        expect(last_set_bit(index, 0x80000004u) && index == 31);
        expect(first_set_bit(index, 0x8000000100000000ull) && index == 32);
        expect(last_set_bit(index, 0x8000000100000000ull) && index == 63);
    };

    "CompoundArithmeticReturnsThePreviousValue"_test = []
    {
        Common::atomic_long count(4);
        expect(eq(count += 3, 4));
        expect(eq(count -= 10, 7));
        expect(eq(count++, -3));
        expect(eq(++count, -1));

        Common::atomic_uint64 bits(0);
        expect(eq(bits -= 1, 0u));
        expect(eq(bits += 2, UINT64_MAX));
        expect(eq(bits |= 4, 5u));
        expect(eq(bits.fetch_and(1), 5u));
        expect(eq(bits.load(), 1u));
    };

    "AtomicCompareExchangeUpdatesExpectedOnFailure"_test = []
    {
        Common::atomic<bool> flag(false);
        bool expected = true;
        expect(!flag.compare_exchange_weak(expected, true));
        expect(!expected);
        expect(flag.compare_exchange_strong(expected, true));
        expect(flag.exchange(false));

        Common::atomic<LONG> count(12);
        LONG previous = 0;
        expect(!count.compare_exchange_weak(previous, 17));
        expect(eq(previous, 12));
        expect(count.compare_exchange_weak(previous, 17));
        expect(eq(count.load(), 17));
    };

    "AddressOffsetsUseBytesAndTypedOffsetsUseElements"_test = []
    {
        int values[3]{};
        Common::atomic<int *> items(values);
        expect(items.fetch_add(2) == values);
        expect(items.fetch_sub(1) == &values[2]);
        expect(items.load() == &values[1]);

        unsigned char bytes[3]{};
        Common::atomic_address address(bytes);
        expect(address.fetch_add(2) == bytes);
        expect(address.fetch_sub(1) == &bytes[2]);
        expect(address.load() == &bytes[1]);
    };
}
