// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // Contains the recovered or full copied checkpoint lsn
        //
        class RecoveredOrCopiedCheckpointState final
            : public KObject<RecoveredOrCopiedCheckpointState>
            , public KShared<RecoveredOrCopiedCheckpointState>
        {
            K_FORCE_SHARED(RecoveredOrCopiedCheckpointState)

        public:

            static RecoveredOrCopiedCheckpointState::SPtr Create(/* [in] */ KAllocator & allocator);

            __declspec(property(get = get_Lsn)) std::int64_t Lsn;
            std::int64_t get_Lsn() const
            {
                return sequenceNumber_;
            }

            void Update(std::int64_t lsn);

        private:
            
            std::int64_t sequenceNumber_;
        };
    }
}
