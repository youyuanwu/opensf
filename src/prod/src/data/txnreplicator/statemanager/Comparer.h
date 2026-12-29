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
            static std::int32_t Compare(Metadata::SPtr const & itemOne, Metadata::SPtr const & itemTwo);

            // #9019461 KUri should support Compare that actually orders.
            // Compare function is used in CheckpointManager Binary insertion sort to find the right position to insert.
            static std::int32_t Compare(Metadata::CSPtr const & itemOne, Metadata::CSPtr const & itemTwo);

            static bool Equals(KUri::CSPtr const & keyOne, KUri::CSPtr const & keyTwo);

            static bool Equals(KString::CSPtr const & keyOne, KString::CSPtr const & keyTwo);
        };
    }
}
