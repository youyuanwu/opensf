// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <tuple>

namespace ServiceModel
{
    class ReplicaStatusQueryResult
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        ReplicaStatusQueryResult();

        explicit ReplicaStatusQueryResult(FABRIC_SERVICE_REPLICA_KIND kind);

        ReplicaStatusQueryResult(ReplicaStatusQueryResult && other);

        ReplicaStatusQueryResult const & operator = (ReplicaStatusQueryResult && other);
        
        __declspec(property(get=get_Kind)) FABRIC_SERVICE_REPLICA_KIND Kind;
        FABRIC_SERVICE_REPLICA_KIND get_Kind() const { return kind_; }

        virtual void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPLICA_STATUS_QUERY_RESULT & publicResult) const;
        
        virtual Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_REPLICA_STATUS_QUERY_RESULT const & publicResult);

        virtual void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        virtual std::wstring ToString() const;

        // Needed for serialization activation feature
        static Serialization::IFabricSerializable * FabricSerializerActivator(
            Serialization::FabricTypeInformation typeInformation);

        virtual Common::SfStatus GetTypeInformation(
            /* [out] */ Serialization::FabricTypeInformation & typeInformation) const;

        static ReplicaStatusQueryResult * CreateNew(FABRIC_SERVICE_REPLICA_KIND role);

        static ReplicaStatusQueryResultSPtr CreateSPtr(FABRIC_SERVICE_REPLICA_KIND role);

        FABRIC_FIELDS_01(kind_)
                
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_base_fields);
        }

        JSON_TYPE_ACTIVATOR_METHOD(ReplicaStatusQueryResult, FABRIC_SERVICE_REPLICA_KIND, kind_, CreateSPtr)

    protected:
        FABRIC_SERVICE_REPLICA_KIND kind_;

        static constexpr auto json_base_fields = std::tuple{
            "Kind", Common::JsonWireMember<&ReplicaStatusQueryResult::kind_>{}};
    };
}

