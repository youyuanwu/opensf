// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Data
{
    namespace Interop
    {

        class ConfigurationPackageChangeHandler final
            : public KObject<ConfigurationPackageChangeHandler>
            , public KShared<ConfigurationPackageChangeHandler>
            , public IFabricConfigurationPackageChangeHandler
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::RCR>
        {
            K_FORCE_SHARED(ConfigurationPackageChangeHandler)

                K_BEGIN_COM_INTERFACE_LIST(ConfigurationPackageChangeHandler)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricConfigurationPackageChangeHandler)
                COM_INTERFACE_ITEM(IID_IFabricConfigurationPackageChangeHandler, IFabricConfigurationPackageChangeHandler)
                K_END_COM_INTERFACE_LIST()

        public:
            static HRESULT ConfigurationPackageChangeHandler::Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceType,
                /* [in] */ IFabricStatefulServicePartition* statefulServicePartition,
                /* [in] */ IFabricPrimaryReplicator* fabricPrimaryReplicator,
                /* [in] */ std::wstring const & configPackageName,
                /* [in] */ std::wstring const & replicatorSettingsSectionName,
                /* [in] */ std::wstring const & replicatorSecuritySectionName,
                /* [in] */ KAllocator & allocator,
                /* [out] */ Common::ComPointer<IFabricConfigurationPackageChangeHandler>& result);

            //
            // IFabricConfigurationPackageChangeHandler
            //
            void STDMETHODCALLTYPE OnPackageAdded(
                /* [in] */ IFabricCodePackageActivationContext *source,
                /* [in] */ IFabricConfigurationPackage *configPackage);
            void STDMETHODCALLTYPE OnPackageRemoved(
                /* [in] */ IFabricCodePackageActivationContext *source,
                /* [in] */ IFabricConfigurationPackage *configPackage);
            void STDMETHODCALLTYPE OnPackageModified(
                /* [in] */ IFabricCodePackageActivationContext *source,
                /* [in] */ IFabricConfigurationPackage *previousConfigPackage,
                /* [in] */ IFabricConfigurationPackage *configPackage);

        private:
            ConfigurationPackageChangeHandler(
                /* [in] */ Utilities::PartitionedReplicaId const & partitionedReplicId,
                /* [in] */ IFabricStatefulServicePartition* statefulServicePartition,
                /* [in] */ IFabricPrimaryReplicator* fabricPrimaryReplicator,
                /* [in] */ std::wstring const & configPackageName,
                /* [in] */ std::wstring const & replicatorSettingsSectionName,
                /* [in] */ std::wstring const & replicatorSecuritySectionName);

            Common::ComPointer<IFabricStatefulServicePartition> statefulServicePartition_;
            Common::ComPointer<IFabricPrimaryReplicator> fabricPrimaryReplicator_;
            std::wstring configPackageName_;
            std::wstring replicatorSettingsSectionName_;
            std::wstring replicatorSecuritySectionName_;
        };
    }
}