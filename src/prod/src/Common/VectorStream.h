// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <vector>
#include <stddef.h>
#include "Common/macro.h"
#include "Common/Serialization.h"

namespace Common
{
    struct VectorStream : public ByteStream<VectorStream>
    {
        VectorStream(std::vector<std::byte> & vector)
            : vector_(vector),
              iterator_(vector.begin()),
              isReadonly_(false)
        {
        }

        VectorStream(std::vector<std::byte> const & v)
            : vector_(*(const_cast<std::vector<std::byte>*>(&v))),
              iterator_(vector_.begin()),
              isReadonly_(true)
        {
        }

        void WriteBytes(void const * buf, size_t size);

        void ReadBytes(void * buf, size_t size);

        bool empty();

    private:
        DENY_COPY_ASSIGNMENT(VectorStream);

        std::vector<std::byte> & vector_;
        std::vector<std::byte>::iterator iterator_;
        bool isReadonly_;
    };
}
