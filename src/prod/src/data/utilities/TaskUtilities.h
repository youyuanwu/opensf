// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <span>

namespace Data 
{
    namespace Utilities
    {
        // TODO: Remove template parameter from here
        template<typename T>
        class TaskUtilities
        {
        public:
            // Note: This function must be co_awaited.
            // Ensure to keep the awaitables array alive and unmodified for the duration of the call.
            template<typename Tasks>
            static ktl::Awaitable<void> WhenAll(/* [in] */ Tasks& awaitables)
            {
                // Wait for all operations to drain.
                bool exceptionCaught = false;
                ktl::Exception snappedException = ktl::Exception(STATUS_SUCCESS);
                for (auto& task : awaitables)
                {
                    try
                    {
                        co_await task;
                    }
                    catch (ktl::Exception & exception)
                    {
                        if (exceptionCaught == false)
                        {
                            snappedException = exception;
                            exceptionCaught = true;
                        }
                    }
                }

                if (exceptionCaught)
                {
                    throw snappedException;
                }

                co_return;
            }

            static ktl::Awaitable<ktl::StatusCode> WhenAll_NoException(/* [in] */ std::span<ktl::Awaitable<ktl::StatusCode>> awaitables)
            {
                // Wait for all operations to drain.
                ktl::StatusCode firstError = STATUS_SUCCESS;

                for (auto& task : awaitables)
                {
                    auto status = co_await task;
                    if (firstError == STATUS_SUCCESS) { firstError = status; }
                }

                co_return firstError;
            }

        };
    }
}
