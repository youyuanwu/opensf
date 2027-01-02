// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <tuple>

namespace ServiceModel
{
    class ReplicatorStatusQueryResult
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        ReplicatorStatusQueryResult();

        explicit ReplicatorStatusQueryResult(FABRIC_REPLICA_ROLE kind);

        ReplicatorStatusQueryResult(ReplicatorStatusQueryResult && other);

        ReplicatorStatusQueryResult const & operator = (ReplicatorStatusQueryResult && other);
        
        virtual Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT & publicResult) const;
        
        virtual Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT const & publicResult);

        virtual void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        virtual std::wstring ToString() const;

        // Needed for serialization activation feature
        static Serialization::IFabricSerializable * FabricSerializerActivator(
            Serialization::FabricTypeInformation typeInformation);

        virtual Common::SfStatus GetTypeInformation(
            /* [out] */ Serialization::FabricTypeInformation & typeInformation) const;

        static ReplicatorStatusQueryResult * CreateNew(FABRIC_REPLICA_ROLE role);

        static ReplicatorStatusQueryResultSPtr CreateSPtr(FABRIC_REPLICA_ROLE role);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_base_fields);
        }

        JSON_TYPE_ACTIVATOR_METHOD(ReplicatorStatusQueryResult, FABRIC_REPLICA_ROLE, role_, CreateSPtr)

    protected:
        FABRIC_REPLICA_ROLE role_;

        static constexpr auto json_base_fields = std::tuple{
            "Kind", Common::JsonWireMember<&ReplicatorStatusQueryResult::role_>{}};
    };
}
