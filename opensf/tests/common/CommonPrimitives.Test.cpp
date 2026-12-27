#include <algorithm>
#include <array>
#include <memory>
#include <windows.h>
#include "Common/ComUnknownBase.h"
#include "Common/ErrorCode.h"
#include "Common/Global.h"
#include "Common/IntrusivePtr.h"
#include "Common/RwLock.h"
#include "Common/SequenceNumber.h"
#include "Common/TimeSpan.h"
#include <boost/test/unit_test.hpp>
#include <latch>
#include <thread>

namespace Common
{
    BOOST_AUTO_TEST_SUITE(CommonPrimitivesTests)

    BOOST_AUTO_TEST_CASE(ConcurrentSequenceNumbersAreUniqueAndIncreasing)
    {
        constexpr size_t workerCount = 4;
        constexpr size_t count = 512;
        std::array<int64, workerCount * count> values;
        std::latch start(workerCount);
        {
            std::array<std::jthread, workerCount> workers;
            for (size_t i = 0; i < workers.size(); ++i)
            {
                workers[i] = std::jthread([&, i]
                {
                    start.arrive_and_wait();
                    std::generate_n(values.begin() + i * count, count, SequenceNumber::GetNext);
                });
            }
        }
        for (size_t i = 0; i < values.size(); i += count)
        {
            BOOST_REQUIRE(std::is_sorted(values.begin() + i, values.begin() + i + count));
        }
        std::sort(values.begin(), values.end());
        BOOST_REQUIRE(std::adjacent_find(values.begin(), values.end()) == values.end());
    }

    BOOST_AUTO_TEST_CASE(ConcurrentErrorsKeepTheFirstFailure)
    {
        FirstErrorTracker tracker;
        std::latch start(2);
        auto update = [&](ErrorCodeValue::Enum error)
        {
            start.arrive_and_wait();
            tracker.Update(error);
            return tracker.ReadValue();
        };
        ErrorCodeValue::Enum observed;
        std::jthread worker([&] { observed = update(ErrorCodeValue::Timeout); });
        auto const first = update(ErrorCodeValue::StaleRequest);
        worker.join();
        BOOST_REQUIRE(first == ErrorCodeValue::Timeout || first == ErrorCodeValue::StaleRequest);
        BOOST_REQUIRE(observed == first);
        tracker.Update(ErrorCodeValue::ObjectClosed);
        BOOST_REQUIRE(tracker.ReadValue() == first);
    }

    BOOST_AUTO_TEST_CASE(GlobalForwardsArgumentsAndPreservesBorrowedPointers)
    {
        struct Item
        {
            Item(std::unique_ptr<int> value, int & destination)
            {
                destination = *value;
            }
        };

        int result = 0;
        auto global = make_global<Item>(std::make_unique<int>(42), result);
        auto const alias = global;
        auto borrowed = global.get();
        global = {};
        BOOST_REQUIRE_EQUAL(result, 42);
        BOOST_REQUIRE(alias.get() == borrowed);
        BOOST_REQUIRE(&*alias == borrowed);
    }

    BOOST_AUTO_TEST_CASE(ConcurrentReadersAndExclusiveWriters)
    {
        RwLock lock;
        std::latch readers(2);
        int value = 0;
        auto update = [&]
        {
            {
                AcquireReadLock read(lock);
                readers.arrive_and_wait();
            }
            for (int i = 0; i < 1000; ++i)
            {
                AcquireWriteLock write(lock);
                ++value;
            }
        };
        {
            std::jthread first(update);
            std::jthread second(update);
        }
        BOOST_REQUIRE_EQUAL(value, 2000);
    }

    BOOST_AUTO_TEST_CASE(ConditionWaitReturnsWithCallerLockHeld)
    {
        Mutex mutex;
        ConditionVariable condition(mutex);
        bool ready = false;
        std::jthread worker;
        AcquireMutexLock guard(&mutex);
        condition.Sleep(TimeSpan::FromMilliseconds(1));
        worker = std::jthread([&]
        {
            AcquireMutexLock writer(&mutex);
            ready = true;
            condition.Wake();
        });
        while (!ready)
        {
            condition.Sleep(TimeSpan::MaxValue);
        }
        BOOST_REQUIRE(ready);
    }

    BOOST_AUTO_TEST_CASE(TryAddRefCannotResurrectAReleasedObject)
    {
        struct Object : ComUnknownBase
        {
            explicit Object(ULONG & result) : result_(result) {}
            ~Object() override { result_ = BaseTryAddRef(); }
            using ComUnknownBase::BaseRelease;
            using ComUnknownBase::BaseTryAddRef;
            ULONG & result_;
        };

        ULONG finalAttempt = 1;
        auto object = new Object(finalAttempt);
        BOOST_REQUIRE_EQUAL(object->BaseTryAddRef(), 2u);
        BOOST_REQUIRE_EQUAL(object->BaseRelease(), 1u);
        BOOST_REQUIRE_EQUAL(object->BaseRelease(), 0u);
        BOOST_REQUIRE_EQUAL(finalAttempt, 0u);
    }

    BOOST_AUTO_TEST_CASE(IntrusiveBulkReferencesSurviveConcurrentCopies)
    {
        struct Object : basic_ref_counted
        {
            explicit Object(bool & destroyed) : destroyed_(destroyed) {}
            ~Object() override { destroyed_ = true; }
            bool & destroyed_;
        };

        bool destroyed = false;
        auto owner = make_intrusive<Object>(destroyed);
        owner->NonInterlockedAddRef(1);
        intrusive_ptr<Object> reserved(owner.get(), false);
        {
            std::jthread worker([&]
            {
                for (int i = 0; i < 1000; ++i) { auto copy = reserved; }
            });
            owner.reset();
        }
        BOOST_REQUIRE(!destroyed);
        reserved.reset();
        BOOST_REQUIRE(destroyed);
    }

    BOOST_AUTO_TEST_SUITE_END()
}
