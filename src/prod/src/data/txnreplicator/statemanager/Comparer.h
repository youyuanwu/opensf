// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        class Comparer
        {
        public:
            // #9019461 KUri should support Compare that actually orders.
            // Compare function is used in the StateManager to sort the metadata array.
            static std::int32_t Compare(/* [in] */ Metadata::SPtr const & itemOne, /* [in] */ Metadata::SPtr const & itemTwo);

            // #9019461 KUri should support Compare that actually orders.
            // Compare function is used in CheckpointManager Binary insertion sort to find the right position to insert.
            static std::int32_t Compare(/* [in] */ Metadata::CSPtr const & itemOne, /* [in] */ Metadata::CSPtr const & itemTwo);

            static bool Equals(/* [in] */ KUri::CSPtr const & keyOne, /* [in] */ KUri::CSPtr const & keyTwo);

            static bool Equals(/* [in] */ KString::CSPtr const & keyOne, /* [in] */ KString::CSPtr const & keyTwo);
        };
    }
}
