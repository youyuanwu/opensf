// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class StaleRequestFailureReplyBody : public Serialization::FabricSerializable
    {
    public:
        StaleRequestFailureReplyBody() : instance_(0) { }

        explicit StaleRequestFailureReplyBody(std::int64_t instance) : instance_(instance) { }

        __declspec(property(get=get_Instance)) std::int64_t Instance;
        std::int64_t get_Instance() const { return instance_; }

        FABRIC_FIELDS_01(instance_);

    private:
        std::int64_t instance_;
    };
}

