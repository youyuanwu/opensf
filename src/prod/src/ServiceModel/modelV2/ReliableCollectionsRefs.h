//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        // 
        // TEMPORARY to support reliable collections demo for //BUILD
        //
        class ReliableCollectionsRef
        : public Common::ISizeEstimator
        , public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
        {
        public:
            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_02(name_, doNotPersistState_);

            bool operator ==(ReliableCollectionsRef const &other) const
            {
                return name_ == other.name_ && doNotPersistState_ == other.doNotPersistState_;
            } 

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(doNotPersistState_)
            END_DYNAMIC_SIZE_ESTIMATION()
        private:
            std::wstring name_;
            bool doNotPersistState_ { false };

        public:
            static constexpr auto json_fields = std::tuple{
                "name", &ReliableCollectionsRef::name_,
                "doNotPersistState", &ReliableCollectionsRef::doNotPersistState_};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::ReliableCollectionsRef);
