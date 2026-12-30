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
                Utilities::PartitionedReplicaId const & traceType,
                IFabricStatefulServicePartition* statefulServicePartition,
                IFabricPrimaryReplicator* fabricPrimaryReplicator,
                std::wstring const & configPackageName,
                std::wstring const & replicatorSettingsSectionName,
                std::wstring const & replicatorSecuritySectionName,
                KAllocator & allocator,
                Common::ComPointer<IFabricConfigurationPackageChangeHandler>& result);

            //
            // IFabricConfigurationPackageChangeHandler
            //
            void STDMETHODCALLTYPE OnPackageAdded(
                IFabricCodePackageActivationContext *source,
                IFabricConfigurationPackage *configPackage);
            void STDMETHODCALLTYPE OnPackageRemoved(
                IFabricCodePackageActivationContext *source,
                IFabricConfigurationPackage *configPackage);
            void STDMETHODCALLTYPE OnPackageModified(
                IFabricCodePackageActivationContext *source,
                IFabricConfigurationPackage *previousConfigPackage,
                IFabricConfigurationPackage *configPackage);

        private:
            ConfigurationPackageChangeHandler(
                Utilities::PartitionedReplicaId const & partitionedReplicId,
                IFabricStatefulServicePartition* statefulServicePartition,
                IFabricPrimaryReplicator* fabricPrimaryReplicator,
                std::wstring const & configPackageName,
                std::wstring const & replicatorSettingsSectionName,
                std::wstring const & replicatorSecuritySectionName);

            Common::ComPointer<IFabricStatefulServicePartition> statefulServicePartition_;
            Common::ComPointer<IFabricPrimaryReplicator> fabricPrimaryReplicator_;
            std::wstring configPackageName_;
            std::wstring replicatorSettingsSectionName_;
            std::wstring replicatorSecuritySectionName_;
        };
    }
}