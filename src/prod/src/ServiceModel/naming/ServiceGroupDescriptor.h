// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

namespace Naming
{
    class ServiceGroupDescriptor 
    {
    public:

        ServiceGroupDescriptor();

        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SERVICE_GROUP_DESCRIPTION & serviceGroupDescription) const;

        static Common::ErrorCode Create(/* [in] */ PartitionedServiceDescriptor const & serviceDescription, /* [out] */ ServiceGroupDescriptor &);
        Common::ErrorCode GetServiceDescriptorForMember(/* [in] */ Common::NamingUri const & name, /* [out] */ PartitionedServiceDescriptor & memberServiceDescription);
        Naming::PartitionedServiceDescriptor get_PartitionedServiceDescriptor() { return serviceDescriptor_; }
        ServiceModel::CServiceGroupDescription get_CServiceGroupDescription() { return serviceGroupDescription_; }

    private:
        ServiceModel::CServiceGroupDescription serviceGroupDescription_;
        PartitionedServiceDescriptor serviceDescriptor_;
    };

}
