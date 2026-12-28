#include "Common/Atomics.h"
#include "Common/Win32Types.h"
#include "Transport/SecurityStatus.h"
#include <security.h>
#include <windef.h>

import std;
import boost.ut;

static_assert(std::is_same_v<Common::atomic_long::value_type, LONG>);
static_assert(std::is_same_v<Common::Win32ULong, ULONG>);
static_assert(std::is_same_v<Common::Win32ULong, DWORD>);
static_assert(std::is_same_v<Common::SfStatus, NTSTATUS>);
static_assert(std::is_same_v<Common::SfResult, HRESULT>);
static_assert(std::is_same_v<Transport::SecurityStatus, SECURITY_STATUS>);

int main()
{
    using namespace boost::ut;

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
