// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>

#define KEY_SIZE_ESTIMATOR_TAG 'meSK'

namespace Data
{
    namespace TStore
    {
        class KeySizeEstimator
            : public KObject<KeySizeEstimator>
            , public KShared<KeySizeEstimator>
        {
            K_FORCE_SHARED(KeySizeEstimator)
        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result);

            void AddKeySize(/* [in] */ std::int64_t totalSize, /* [in] */ std::int64_t count=1);

            void SetInitialEstimate(/* [in] */ std::int64_t estimate);
            std::int64_t GetEstimatedKeySize();
    
        private:
            std::atomic<std::int64_t> initialEstimate_{-1};
            std::atomic<std::int64_t> numKeys_{0};
            std::atomic<std::int64_t> totalSize_{0};
        };
    }
}
