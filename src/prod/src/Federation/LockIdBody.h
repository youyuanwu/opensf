// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Federation
{

class LockIdBody : public Serialization::FabricSerializable
{
public:
    LockIdBody() 
        : id_(0)
    {
    }

    LockIdBody(std::int64_t id)
        : id_(id)
    {
    }

    std::int64_t get_Id() const { return this->id_; }

    FABRIC_FIELDS_01(id_);

private:

    std::int64_t id_;
};

}
