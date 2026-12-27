// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <ranges>
#include <utility>
#include <vector>
#include "Common/macro.h"

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace Infrastructure
        {
            template<typename T, typename Predicate>
            class FilteredVector
            {
                DENY_COPY(FilteredVector);

            public:
                FilteredVector(std::vector<T> & vector, Predicate predicate) : vector_(vector), predicate_(predicate)
                {
                }

                __declspec(property(get = get_IsEmpty)) bool IsEmpty;
                bool get_IsEmpty() const { return View().empty(); }

                // A filter_view caches its first match. Start fresh after vector or role changes.
                auto View() { return std::views::filter(vector_, predicate_); }
                auto View() const { return std::views::filter(std::as_const(vector_), predicate_); }

                void Clear()
                {
                    std::erase_if(vector_, predicate_);
                }

            private:
                std::vector<T> & vector_;
                Predicate predicate_;
            };
        }
    }
}



