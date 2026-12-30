// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        class ActiveStateProviderEnumerator :
            public IEnumerator<KeyValuePair<KUri::CSPtr, Metadata::SPtr>>
        {
            K_FORCE_SHARED(ActiveStateProviderEnumerator)

        public:
            static ktl::StatusCode Create(
                /* [in] */ IEnumerator<KeyValuePair<KUri::CSPtr, Metadata::SPtr>> & enumerator,
                /* [in] */ StateProviderFilterMode::FilterMode mode,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result);

            KeyValuePair<KUri::CSPtr, Metadata::SPtr> Current() override;

            bool MoveNext() override;

        private:
            NOFAIL ActiveStateProviderEnumerator(
                /* [in] */ IEnumerator<KeyValuePair<KUri::CSPtr, Metadata::SPtr>> & enumerator,
                /* [in] */ StateProviderFilterMode::FilterMode mode);

        private:
            KSharedPtr<IEnumerator<KeyValuePair<KUri::CSPtr, Metadata::SPtr>>> enumerator_;
            StateProviderFilterMode::FilterMode mode_;
        };
    }
}
