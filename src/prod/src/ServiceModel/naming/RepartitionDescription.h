// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Naming
{
    class RepartitionDescription : public Common::IFabricJsonSerializable, public Serialization::FabricSerializable
    {
        KIND_ACTIVATOR_BASE_CLASS(RepartitionDescription, PartitionKind)

    public:

        void WriteToEtw(std::uint16_t contextSequenceId) const;
        virtual void WriteTo(/* [in] */ Common::TextWriter& writer, Common::FormatOptions const&) const;

    protected:

        virtual void OnWriteToEtw(std::uint16_t contextSequenceId) const;
    };
}
