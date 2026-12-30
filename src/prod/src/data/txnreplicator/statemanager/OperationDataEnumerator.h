// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

namespace Data
{
    namespace StateManager
    {
        class OperationDataEnumerator:
            public IEnumerator<Utilities::OperationData::CSPtr>
        {
            K_FORCE_SHARED(OperationDataEnumerator)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result);

            Utilities::OperationData::CSPtr Current() override;

            bool MoveNext() override;

            ktl::StatusCode Add(/* [in] */ KBuffer const & buffer);

        private:
            std::vector<KBuffer::CSPtr> bufferCollection_;

            std::int32_t currentIndex_ = -1;

            // OperationDataEnumerator has two phase, add phase and read phase,
            // read phase only happened after the add phase.
            // Add should assert if add operation gets called after isReadCalled_ sets to true.
            bool isReadCalled_ = false;
        };
    }
}
