// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <vector>

namespace Serialization
{
    class FabricSerializable : public IFabricSerializable, public KObject<FabricSerializable>
    {
    public:

        FabricSerializable();

        virtual ~FabricSerializable();

        FabricSerializable(FabricSerializable const & serializable);

        FabricSerializable(FabricSerializable && serializable);

        FabricSerializable & operator=(FabricSerializable && serializable);

        FabricSerializable & operator=(FabricSerializable  const & serializable);

        bool operator==(FabricSerializable const & serializable) const;

        virtual ktl::StatusCode GetTypeInformation(FabricTypeInformation & typeInformation) const;

        virtual ktl::StatusCode Write(IFabricSerializableStream * stream);

        virtual ktl::StatusCode Read(IFabricSerializableStream * stream);

        virtual ktl::StatusCode GetUnknownData(std::uint32_t scope, FabricIOBuffer & data);

        virtual ktl::StatusCode SetUnknownData(std::uint32_t scope, FabricIOBuffer buffer);

        virtual void ClearUnknownData()
        {
            unknownScopeData_.reset();
        }

    private:

        using Scopes = std::vector<std::vector<std::uint8_t>>;
        std::unique_ptr<Scopes> unknownScopeData_;
    };
}
