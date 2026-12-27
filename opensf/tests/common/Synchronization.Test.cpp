#include <synchapi.h>
#include <windows.h>
#include "Common/Atomics.h"

import std;
import boost.ut;

namespace
{
    struct Initialization
    {
        static constexpr int callers = 8;
        std::latch arriving{callers};
        std::atomic<int> attempts{0};
        int published = 0;

        static BOOL CALLBACK Run(PINIT_ONCE, PVOID parameter, PVOID *)
        {
            auto & state = *static_cast<Initialization *>(parameter);
            if (++state.attempts == 1)
            {
                state.arriving.wait();
                return FALSE;
            }
            state.published = 42;
            return TRUE;
        }
    };
}

int main()
{
    using namespace boost::ut;

    "ParseTests/PalDecimalPrefix"_test = []
    {
        expect(_wtoi(L"\t +123ms") == 123);
        expect(_wtoi(L" -42.5") == -42);
        expect(_wtoi(L"+-42") == 0);
        expect(_wtoi(L"0xff") == 0);
    };

    "InitOnceRetriesFailureAndPublishesToAllWaiters"_test = []
    {
        INIT_ONCE once = INIT_ONCE_STATIC_INIT;
        Initialization state;
        std::array<int, Initialization::callers> results{};
        {
            std::array<std::jthread, Initialization::callers> callers;
            for (std::size_t i = 0; i < callers.size(); ++i)
            {
                callers[i] = std::jthread([&, i]
                {
                    state.arriving.count_down();
                    if (InitOnceExecuteOnce(&once, Initialization::Run, &state, nullptr))
                    {
                        results[i] = state.published;
                    }
                });
            }
        }
        expect(eq(std::count(results.begin(), results.end(), 0), 1));
        expect(eq(std::count(results.begin(), results.end(), 42), Initialization::callers - 1));
        expect(InitOnceExecuteOnce(&once, Initialization::Run, &state, nullptr) != FALSE);
        expect(eq(state.attempts.load(), 2));
    };

    "ThrowingInitializerDoesNotStrandTheNextCaller"_test = []
    {
        INIT_ONCE once = INIT_ONCE_STATIC_INIT;
        auto fail = [](PINIT_ONCE, PVOID, PVOID *) -> BOOL { throw std::runtime_error("init failed"); };
        expect(throws<std::runtime_error>([&] { InitOnceExecuteOnce(&once, fail, nullptr, nullptr); }));
        int value = 7;
        PVOID result = nullptr;
        auto succeed = [](PINIT_ONCE, PVOID input, PVOID * output) -> BOOL { *output = input; return TRUE; };
        expect(InitOnceExecuteOnce(&once, succeed, &value, &result) != FALSE);
        expect(result == &value);
    };

    "BitScansSelectTheOuterSetBitsAndLeaveZeroAlone"_test = []
    {
        DWORD index = 99;
        expect(!BitScanForward(&index, 0));
        expect(!BitScanReverse(&index, 0));
        expect(!BitScanForward64(&index, 0));
        expect(!BitScanReverse64(&index, 0));
        expect(eq(index, 99u));
        expect(BitScanForward(&index, 0x80000004u) && index == 2);
        expect(BitScanReverse(&index, 0x80000004u) && index == 31);
        expect(BitScanForward64(&index, 0x8000000100000000ull) && index == 32);
        expect(BitScanReverse64(&index, 0x8000000100000000ull) && index == 63);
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
