// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Atomics.h"
#include <cstdint>
#include <limits>

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    class TestAtomics
    {
    };

    namespace TestAtomicsSuite
    {
    struct Cases : TestAtomics
    {
        void Atomic64();
        void AtomicPointerTest();
        void AtomicFlagTest();
        void AtomicLongTest();
        void AtomicFetchTest();
    };

    void Cases::Atomic64()
    {
        atomic_uint64 p;

        expect((p |= 1) == 1) << fatal;
        expect((p |= 1) == 1) << fatal;

        expect((p |= 2) == 3) << fatal;
        expect((p |= 2) == 3) << fatal;

        expect((p |= 4) == 7) << fatal;
        expect((p |= 4) == 7) << fatal;

        expect((p &= ~2u) == 5) << fatal;
        expect((p &= ~2u) == 5) << fatal;

        std::uint64_t xor2 = p ^= 2; expect(xor2 == 7) << fatal;
        xor2 = p ^= 2; expect(xor2 == 5) << fatal;
    }

    struct MyClass {};

    void Cases::AtomicPointerTest()
    {
        MyClass a;
        MyClass b;
        atomic<MyClass*> p;
        atomic<MyClass*> q(&a);

        expect(p.load() == nullptr) << fatal;
        expect(q.load() != nullptr) << fatal;
        expect(p.load() != q.load()) << fatal;

        p.store(&b);
        MyClass * ret = p.exchange(nullptr);
        expect(ret == &b) << fatal;
        expect(p.load() == nullptr) << fatal;
    }

    void Cases::AtomicFlagTest()
    {
        atomic_flag f;

        expect(f.test_and_set() == false) << fatal;
        expect(f.test_and_set() == true) << fatal;
        expect(f.test_and_set() == true) << fatal;

        f.clear();

        expect(f.test_and_set() == false) << fatal;
    }

    void Cases::AtomicLongTest()
    {
        atomic_long p;
        atomic_long q(15);

        expect(p.load() == 0) << fatal;
        expect(q.load() == 15) << fatal;

        expect(++p == 1) << fatal;
        expect(++p == 2) << fatal;
        expect(p++ == 2) << fatal;
        expect(p++ == 3) << fatal;
        expect(p.load() == 4) << fatal;

        p.exchange(15);

        expect(p.load() == 15) << fatal;

        atomic_long::value_type expected = 15;

        expect(p.compare_exchange_weak(expected, 30)) << fatal;
        expect(p.load() == 30) << fatal;
        expect(expected == 15) << fatal;

        expected = 60;

        expect(!(p.compare_exchange_weak(expected, 20))) << fatal;
        expect(p.load() == 30) << fatal;
        expect(expected == 30) << fatal;

        p += 20;

        expect(p.load() == 50) << fatal;

        p -= 30;

        expect(p.load() == 20) << fatal;

        atomic_long enumFlags(0);
        expect(enumFlags.load() == 0) << fatal;
    }

    void Cases::AtomicFetchTest()
    {
        // Verify fetch_add with atomic_long
        atomic_long p(0);
        long q;
        q = p.fetch_add(100);
        expect(q == 0) << fatal;
        expect(p.load() == 100) << fatal;

        // Verify fetch_add with negative atomic_long
        p.store(-1);
        q = 0;
        q = p.fetch_add(10);
        expect(q == -1) << fatal;
        expect(p.load() == 9) << fatal;

        // Verify fetch_sub with atomic_long
        atomic_long r(10);
        long s;
        s = r.fetch_sub(100);
        expect(s == 10) << fatal;
        expect(r.load() == -90) << fatal;

        // Verify fetch_sub with negative atomic long
        r.store(-1);
        s = 0;
        s = r.fetch_sub(10);
        expect(s == -1) << fatal;
        expect(r.load() == -11) << fatal;

        // Verify fetch_add with atomic_uint64
        atomic_uint64 t(0);
        std::uint64_t u;
        u = t.fetch_add(100);
        expect(u == 0) << fatal;
        expect(t.load() == 100) << fatal;

        // Verify fetch_sub with atomic_uint64
        atomic_uint64 v(100);
        std::uint64_t w;
        w = v.fetch_sub(100);
        expect(w == 100) << fatal;
        expect(v.load() == 0) << fatal;

        // Verify fetch_sub with negative atomic_uint64
        v.store(10);
        w = 0;
        w = v.fetch_sub(100);
        expect(w == 10) << fatal;

        // Confirm overflow when setting an unsigned integer to a value below zero
        expect(v.load() == (std::numeric_limits<std::uint64_t>::max() - 89)) << fatal;
    }

    static const boost::ut::suite<"TestAtomicsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestAtomicsSuite/Atomic64"_test = [] { Cases().Atomic64(); };
        "TestAtomicsSuite/AtomicPointerTest"_test = [] { Cases().AtomicPointerTest(); };
        "TestAtomicsSuite/AtomicFlagTest"_test = [] { Cases().AtomicFlagTest(); };
        "TestAtomicsSuite/AtomicLongTest"_test = [] { Cases().AtomicLongTest(); };
        "TestAtomicsSuite/AtomicFetchTest"_test = [] { Cases().AtomicFetchTest(); };
    };
    }
}
