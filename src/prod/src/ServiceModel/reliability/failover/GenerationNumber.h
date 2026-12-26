// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/FabricSerialization.h"
#include "Common/IntegerTypes.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonReaderWriter.h"
#include "Common/Serializable.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/federation/NodeId.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;
    class TraceEvent;
    class TraceEventContext;
}

namespace Reliability
{
    // The generation number is used for rebuild GFUM to prevent messages in 
    // previous generation interfere with the new generation.
    class GenerationNumber 
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        GenerationNumber();

        GenerationNumber(int64 generation, Federation::NodeId const & owner);

        GenerationNumber(GenerationNumber const & oldGeneration, Federation::NodeId const & owner);

        __declspec(property(get=get_Value)) int64 Value;
        int64 get_Value() const { return generation_; }

        bool operator==(GenerationNumber const & other) const;
        bool operator!=(GenerationNumber const & other) const;
        bool operator<(GenerationNumber const & other) const;
        bool operator>(GenerationNumber const & other) const;
        bool operator<=(GenerationNumber const & other) const;
        bool operator>=(GenerationNumber const & other) const;

        // Represents the lowest generation number.
        const static GenerationNumber Zero;

        std::wstring ToString() const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const;

        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);

        void FillEventData(Common::TraceEventContext & context) const;

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY(ServiceModel::Constants::Generation, generation_)
            SERIALIZABLE_PROPERTY(ServiceModel::Constants::NodeId, owner_)
        END_JSON_SERIALIZABLE_PROPERTIES()

        FABRIC_FIELDS_02(generation_, owner_);

    private:
        int64 generation_;
        Federation::NodeId owner_;
    };
}
