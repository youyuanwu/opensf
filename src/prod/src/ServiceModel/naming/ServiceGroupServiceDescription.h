// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstddef>
#include <vector>

namespace Naming
{ 
    class ServiceGroupServiceDescription
    {
    public:

        ServiceGroupServiceDescription();

        Common::SfResult FromServiceGroupDescription(/* [in] */ FABRIC_SERVICE_GROUP_DESCRIPTION const & description);

        FABRIC_SERVICE_DESCRIPTION * GetRawPointer();

    private:

        Common::SfResult ProcessServiceDescription(/* [in] */ FABRIC_SERVICE_GROUP_DESCRIPTION const & description);
        Common::SfResult ProcessMembers(/* [in] */ FABRIC_SERVICE_GROUP_DESCRIPTION const & description);
        Common::SfResult ProcessMemberDescription(/* [in] */ FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION const & description, /* [in] */ size_t memberIndex);
        Common::SfResult UpdateInitializationData();
        void UpdateLoadMetrics();

        std::map<std::wstring, FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION> loadMetrics_;
        
        Common::SfResult AddLoadMetric(/* [in] */ FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION const & loadMetric);

        std::set<Common::NamingUri> serviceInstanceNames_;
        Common::NamingUri nameServiceGroupUri_;

        
        std::vector<std::byte> serializedServiceGroupDescription_;
        
        Common::ReferencePointer<FABRIC_SERVICE_DESCRIPTION> serviceDescription_;
        ServiceModel::CServiceGroupDescription serviceGroupDescription_;

        Common::ScopedHeap heap_;
    };
}
