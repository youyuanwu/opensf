// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <cstdarg>
#include <functional>
#include "Common/Random.h"
#include "Common/WaitHandle.h"
#include "Test.Utility.Verify.h"

// Defines for things specific to this test dll
namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace ReliabilityUnitTest
        {
            class UnitTestContext;

            // Used to validate that a sequence of steps happens in a unit test
            template<typename T>
            class StepValidator
            {
            public:
                void OnStep(T step)
                {
                    steps_.push_back(step);
                }

                void AssertExactStepOrder(int n, ...)
                {
                    std::vector<T> expected;

                    va_list ap;

                    va_start(ap, n);
                    for (int i = 0; i < n; i++)
                    {
                        T elem = va_arg(ap, T);
                        expected.push_back(elem);
                    }

                    va_end(ap);

                    Verify::IsTrueLogOnError(expected.size() == steps_.size(), L"expected.size() == steps_.size()");

                    for (int i = 0; i < n; i++)
                    {
                        TestLog::WriteInfo(Common::wformatString("Comparing step at index {0}. Expected: {1}. Actual: {2}", i, (int)expected[i], (int)steps_[i]));
                        Verify::IsTrueLogOnError(expected[i] == steps_[i], L"expected[i] == steps_[i]");
                    }
                }

                void AssertStepOrder(int n, ...)
                {
                    std::vector<T> expected;

                    va_list ap;

                    va_start(ap, n);
                    for (int i = 0; i < n; i++)
                    {
                        T elem = va_arg(ap, T);
                        expected.push_back(elem);
                    }

                    va_end(ap);

                    std::vector<size_t> indexes;
                    for (size_t i = 0; i < n; i++)
                    {
                        auto it = find(steps_.begin(), steps_.end(), expected[i]);
                        if (it == steps_.end())
                        {
                            TestLog::WriteError(Common::wformatString("Failed to find step at {0}", i));
                            return;
                        }
                        else
                        {
                            indexes.push_back(it - steps_.begin());
                        }
                    }

                    // assert that all the indexes are in ascending order
                    for (size_t i = 0; i < n - 1; i++)
                    {
                        Verify::IsTrueLogOnError(indexes[i] < indexes[i + 1], L"indexes[i] < indexes[i + 1]");
                    }
                }


            private:
                std::vector<T> steps_;
            };

            const std::uint32_t DefaultAsyncTestWaitTimeoutInMs = 10000;
            const std::uint32_t DefaultAsyncTestPollTimeoutInMs = 10;

            void BusyWaitUntil(
                std::function<bool()> processor,
                std::uint32_t pollTimeoutInMs = DefaultAsyncTestPollTimeoutInMs,
                std::uint32_t waitTimeoutInMs = DefaultAsyncTestWaitTimeoutInMs
                );

            const double DefaultConfidenceIntervalLowerBoundMultiplier = 0.5;
            const double DefaultConfidenceIntervalUpperBoundMultiplier = 3.0;

            void VerifyWithinConfidenceInterval(
                double expected,
                double actual,
                double lowerBoundMultiplier = DefaultConfidenceIntervalLowerBoundMultiplier,
                double upperBoundMultiplier = DefaultConfidenceIntervalUpperBoundMultiplier
                );

            std::wstring GetRandomString(std::wstring const & prefix, Common::Random& random);
        }
    }
}
