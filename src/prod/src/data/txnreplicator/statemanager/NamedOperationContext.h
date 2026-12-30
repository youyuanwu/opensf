// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        //
        // NamedOperationContext allows state provider Id to be piggy backed in 
        // the user's (or SM's) operation context.
        //
        class NamedOperationContext final :
            public TxnReplicator::OperationContext
        {
            K_FORCE_SHARED(NamedOperationContext)

        public: // Static creator
            static ktl::StatusCode Create(
                /* [in] */ OperationContext const * operationContext,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;
        
        public: // Properties.
            __declspec(property(get = get_OperationContext)) OperationContext::CSPtr OperationContextCSPtr;
            OperationContext::CSPtr NamedOperationContext::get_OperationContext() const;

            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t NamedOperationContext::get_StateProviderId() const;

        private: // Constructor
            NOFAIL NamedOperationContext(
                /* [in] */ OperationContext const * operationContext,
                /* [in] */ std::int64_t stateProviderId);

        private:
            OperationContext::CSPtr operationContextCSPtr_;
            std::int64_t stateProviderId_;
        };
    }
}
