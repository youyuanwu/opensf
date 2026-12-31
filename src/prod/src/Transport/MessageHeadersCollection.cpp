// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.transport.messages;

namespace Transport
{
    MessageHeadersCollection::MessageHeadersCollection(std::size_t size)
            : headers_(std::make_unique<std::vector<std::unique_ptr<MessageHeaders>>>(size))
    {
    }

    MessageHeadersCollection::MessageHeadersCollection(MessageHeadersCollection&& other)
        : headers_(std::move(other.headers_))
    {
    }

    MessageHeadersCollection::~MessageHeadersCollection()
    {
    }

    std::size_t MessageHeadersCollection::size()
    {
        return headers_->size();
    }
        
    MessageHeaders& MessageHeadersCollection::operator[](std::size_t index)
    {
        if ((*headers_)[index].get() == 0)
        {
            (*headers_)[index] = std::make_unique<MessageHeaders>();
        }

        return *(*headers_)[index].get();
    }
}
