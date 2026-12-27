// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/AssertWF.h"

namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement
{
    // This class is used to encapsulate default values that are passed down to the individual template functions
    // Callers should derive from this class and in the implementation of their class pass down the correct object
    class ReadContext
    {
    public:
        template<typename T>
        T & GetDerived()
        {
            T* derivedPtr = TryGetDerived<T>();
            ASSERT_IF(derivedPtr == nullptr, "Invalid Read Context");
            return *derivedPtr;
        }

        template<typename T>
        T const & GetDerived() const
        {
            T const * derivedPtr = TryGetDerived<T>();
            ASSERT_IF(derivedPtr == nullptr, "Invalid Read Context");
            return *derivedPtr;
        }

        template<typename T>
        T const * TryGetDerived() const
        {
            return dynamic_cast<T const *>(this);
        }

        template<typename T>
        T * TryGetDerived()
        {
            return dynamic_cast<T*>(this);
        }

        virtual ~ReadContext() {}
    };
}
