// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace ServiceModel
{
    // <ResourceGovernancePolicy> element.
    struct DigestedCodePackageDescription;
    struct ServicePackagePoliciesDescription;
    struct ServiceManifestImportDescription;
    struct ResourceGovernancePolicyDescription : public Serialization::FabricSerializable
    {
        DEFAULT_COPY_ASSIGNMENT(ResourceGovernancePolicyDescription);
        DEFAULT_COPY_CONSTRUCTOR(ResourceGovernancePolicyDescription);
        DEFAULT_MOVE_ASSIGNMENT(ResourceGovernancePolicyDescription);
        DEFAULT_MOVE_CONSTRUCTOR(ResourceGovernancePolicyDescription);

    public:
        ResourceGovernancePolicyDescription(); 

        bool operator == (ResourceGovernancePolicyDescription const & other) const;
        bool operator != (ResourceGovernancePolicyDescription const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        void clear();

        std::wstring ToString() const;

        bool ShouldSetupCgroup() const;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_RESOURCE_GOVERNANCE_POLICY_DESCRIPTION & fabricResourceGovernancePolicyDesc) const;

        FABRIC_FIELDS_15(CodePackageRef, MemoryInMB, MemorySwapInMB, MemoryReservationInMB, CpuShares,
            CpuPercent, MaximumIOps, MaximumIOBytesps, BlockIOWeight, CpusetCpus, NanoCpus, CpuQuota,
            DiskQuotaInMB, KernelMemoryInMB, ShmSizeInMB);

    public:
        std::wstring CodePackageRef;
        unsigned int MemoryInMB;
        unsigned int MemorySwapInMB;
        unsigned int MemoryReservationInMB;
        unsigned int CpuShares;
        unsigned int CpuPercent;
        unsigned int MaximumIOps;
        unsigned int MaximumIOBytesps;
        unsigned int BlockIOWeight;
        std::wstring CpusetCpus;
        std::uint64_t NanoCpus;
        unsigned int CpuQuota;
        unsigned int DiskQuotaInMB;
        unsigned int KernelMemoryInMB;
        unsigned int ShmSizeInMB;

    private:
        friend struct DigestedCodePackageDescription;
        friend struct ServicePackagePoliciesDescription;
        friend struct ServiceManifestImportDescription;
    
        void ReadFromXml(Common::XmlReaderUPtr const &);
        void ReadFromXmlHelper(Common::XmlReaderUPtr const &, std::wstring const & readAttrib, unsigned int & valToUpdate);
        Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const & xmlWriter);
    };
}
