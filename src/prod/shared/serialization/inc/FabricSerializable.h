// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <memory>
#include <vector>

namespace Serialization
{
    class FabricSerializable : public IFabricSerializable, public KObject<FabricSerializable>
    {
    public:

        FabricSerializable();

        virtual ~FabricSerializable();

        FabricSerializable(/* [in] */ FabricSerializable const & serializable);

        FabricSerializable(/* [in] */ FabricSerializable && serializable);

        FabricSerializable & operator=(/* [in] */ FabricSerializable && serializable);

        FabricSerializable & operator=(/* [in] */ FabricSerializable  const & serializable);

        bool operator==(/* [in] */ FabricSerializable const & serializable) const;

        virtual ktl::StatusCode GetTypeInformation(/* [out] */ FabricTypeInformation & typeInformation) const;

        virtual ktl::StatusCode Write(/* [in] */ IFabricSerializableStream * stream);

        virtual ktl::StatusCode Read(/* [in] */ IFabricSerializableStream * stream);

        virtual ktl::StatusCode GetUnknownData(/* [in] */ std::uint32_t scope, /* [out] */ FabricIOBuffer & data);

        virtual ktl::StatusCode SetUnknownData(/* [in] */ std::uint32_t scope, /* [in] */ FabricIOBuffer buffer);

        virtual void ClearUnknownData()
        {
            unknownScopeData_.reset();
        }

    private:

        using Scopes = std::vector<std::vector<std::byte>>;
        std::unique_ptr<Scopes> unknownScopeData_;
    };
}
