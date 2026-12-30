// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define HEALTH_ENTITY_CACHE_ENTITY_TEMPLATED_METHODS_DEFINITIONS( ENTITY_CACHE, ENTITY_ID, ENTITY, ATTRIB ) \
    Common::ErrorCode ENTITY_CACHE::LoadEntities(Common::ActivityId const & activityId, /* [in][out] */ std::vector<AttributesStoreDataSPtr> & entities, /* [in][out] */ std::vector<SequenceStreamStoreDataUPtr> & sequenceStreams) const { \
        return HealthEntityCacheHelper::LoadEntities<ENTITY_ID, ATTRIB>(this->HealthManagerReplicaObj, activityId, entities, sequenceStreams); \
    } \
    ENTITY * ENTITY_CACHE::GetCastedEntityPtr(HealthEntitySPtr const & entity) { \
        return HealthEntityCacheHelper::GetCastedEntityPtr<ENTITY>(entity); \
    } \
    HealthEntitySPtr ENTITY_CACHE::AddNewEntityCallerHoldsLock(AttributesStoreDataSPtr && attributes, HealthEntityState::Enum entityState) { \
        auto entity = std::make_shared<ENTITY>(std::move(attributes), this->HealthManagerReplicaObj, entityState); \
        this->AddEntityCallerHoldsLock(entity->EntityId, entity); \
        return entity; \
    } \
    AttributesStoreDataSPtr ENTITY_CACHE::CreateAttributes(ENTITY_ID const & entityId, Store::ReplicaActivityId const & replicaActivityId) const { \
        return std::make_shared<ATTRIB>(entityId, replicaActivityId); \
    } \
    AttributesStoreDataSPtr ENTITY_CACHE::CreateAttributes(ENTITY_ID const & entityId, ReportRequestContext const & context) const { \
        return std::make_shared<ATTRIB>(entityId, context); \
    }
