// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

namespace Naming
{ 
    class ServiceGroupServiceDescription
    {
    public:

        ServiceGroupServiceDescription();

        Common::SfResult FromServiceGroupDescription(FABRIC_SERVICE_GROUP_DESCRIPTION const & description);

        FABRIC_SERVICE_DESCRIPTION * GetRawPointer();

    private:

        Common::SfResult ProcessServiceDescription(FABRIC_SERVICE_GROUP_DESCRIPTION const & description);
        Common::SfResult ProcessMembers(FABRIC_SERVICE_GROUP_DESCRIPTION const & description);
        Common::SfResult ProcessMemberDescription(FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION const & description, size_t memberIndex);
        Common::SfResult UpdateInitializationData();
        void UpdateLoadMetrics();

        std::map<std::wstring, FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION> loadMetrics_;
        
        Common::SfResult AddLoadMetric(FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION const & loadMetric);

        std::set<Common::NamingUri> serviceInstanceNames_;
        Common::NamingUri nameServiceGroupUri_;

        
        std::vector<byte> serializedServiceGroupDescription_;
        
        Common::ReferencePointer<FABRIC_SERVICE_DESCRIPTION> serviceDescription_;
        ServiceModel::CServiceGroupDescription serviceGroupDescription_;

        Common::ScopedHeap heap_;
    };
}
