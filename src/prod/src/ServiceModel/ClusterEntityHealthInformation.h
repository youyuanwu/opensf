// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ServiceModel
{
    class ClusterEntityHealthInformation
        : public EntityHealthInformation
    {
        DENY_COPY(ClusterEntityHealthInformation)

    public:
        ClusterEntityHealthInformation();

        ClusterEntityHealthInformation(ClusterEntityHealthInformation && other);
        ClusterEntityHealthInformation & operator = (ClusterEntityHealthInformation && other);

        std::wstring const & get_EntityId() const;
        
        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [in] */ FABRIC_HEALTH_INFORMATION * commonHealthInformation,
            /* [out] */ FABRIC_HEALTH_REPORT & healthReport) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_REPORT const & healthReport,
            /* [in][out] */ HealthInformation & commonHealthInformation,
            /* [out] */ AttributeList & attributes);

        FABRIC_FIELDS_01(kind_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
        END_DYNAMIC_SIZE_ESTIMATION()
    };
    
    DEFINE_HEALTH_ENTITY_ACTIVATOR(ClusterEntityHealthInformation, FABRIC_HEALTH_REPORT_KIND_CLUSTER)
}
