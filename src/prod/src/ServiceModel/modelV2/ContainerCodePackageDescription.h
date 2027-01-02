//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class ContainerCodePackageDescription
            : public ModelType
            , public Common::ISizeEstimator
        {
        public:
            __declspec(property(get=get_Name)) std::wstring const & Name;
            std::wstring const & get_Name() const { return name_; }

            __declspec(property(get=get_VolumeRefs)) std::vector<IndependentVolumeRef> & VolumeRefs;
            std::vector<IndependentVolumeRef> & get_VolumeRefs() { return volumeRefs_; }

            __declspec(property(get=get_EndpointRefs)) std::vector<ContainerEndpointDescription> const & EndpointRefs;
            std::vector<ContainerEndpointDescription> const & get_EndpointRefs() const { return endpoints_; }

            __declspec(property(get=get_InstanceViewPtr, put=put_InstanceViewPtr)) std::shared_ptr<CodePackageInstanceView> & InstanceViewSPtr;
            std::shared_ptr<CodePackageInstanceView> & get_InstanceViewPtr() { return instanceViewPtr_; }
            void put_InstanceViewPtr(std::shared_ptr<CodePackageInstanceView> && value) { instanceViewPtr_ = move(value); }

            bool operator==(ContainerCodePackageDescription const & other) const;

            bool CanUpgrade(ContainerCodePackageDescription const & other) const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_15(name_, image_, imageRegistryCredential_, entryPoint_, commands_, volumeRefs_, volumes_, endpoints_, environmentVariables_, resources_, instanceViewPtr_, settings_, diagnostics_, reliableCollectionsRefs_, labels_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(image_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(imageRegistryCredential_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(entryPoint_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(commands_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(endpoints_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(reliableCollectionsRefs_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(environmentVariables_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(settings_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(instanceViewPtr_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(resources_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(volumeRefs_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(volumes_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(diagnostics_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(labels_)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const &traceId) const override;

        private:
            std::wstring name_;
            std::wstring image_;
            ImageRegistryCredential imageRegistryCredential_;
            std::wstring entryPoint_;
            std::vector<std::wstring> commands_;
            std::vector<ReliableCollectionsRef> reliableCollectionsRefs_;
            std::vector<IndependentVolumeRef> volumeRefs_;
            std::vector<ApplicationScopedVolume> volumes_;
            std::vector<ContainerEndpointDescription> endpoints_;
            std::vector<SettingDescription> settings_;
            std::vector<ServiceModel::EnvironmentVariableDescription> environmentVariables_;
            CodePackageResourceDescription resources_;
            std::shared_ptr<CodePackageInstanceView> instanceViewPtr_;
            std::shared_ptr<DiagnosticsRef> diagnostics_;
            std::vector<ContainerLabel> labels_;

        public:
            static constexpr auto json_fields = std::tuple{
                "name", &ContainerCodePackageDescription::name_,
                "image", &ContainerCodePackageDescription::image_,
                "imageRegistryCredential", &ContainerCodePackageDescription::imageRegistryCredential_,
                "entryPoint", Common::JsonConditionalMember<&ContainerCodePackageDescription::entryPoint_,
                    [](auto const & model) { return !model.entryPoint_.empty(); }>{},
                "commands", Common::JsonConditionalMember<&ContainerCodePackageDescription::commands_,
                    [](auto const & model) { return !model.commands_.empty(); }>{},
                "reliableCollectionsRefs", Common::JsonConditionalMember<&ContainerCodePackageDescription::reliableCollectionsRefs_,
                    [](auto const & model) { return !model.reliableCollectionsRefs_.empty(); }>{},
                "volumeRefs", Common::JsonConditionalMember<&ContainerCodePackageDescription::volumeRefs_,
                    [](auto const & model) { return !model.volumeRefs_.empty(); }>{},
                "volumes", Common::JsonConditionalMember<&ContainerCodePackageDescription::volumes_,
                    [](auto const & model) { return !model.volumes_.empty(); }>{},
                "endpoints", Common::JsonConditionalMember<&ContainerCodePackageDescription::endpoints_,
                    [](auto const & model) { return !model.endpoints_.empty(); }>{},
                "environmentVariables", Common::JsonConditionalMember<&ContainerCodePackageDescription::environmentVariables_,
                    [](auto const & model) { return !model.environmentVariables_.empty(); }>{},
                "settings", Common::JsonConditionalMember<&ContainerCodePackageDescription::settings_,
                    [](auto const & model) { return !model.settings_.empty(); }>{},
                "resources", &ContainerCodePackageDescription::resources_,
                "instanceView", Common::JsonConditionalMember<&ContainerCodePackageDescription::instanceViewPtr_,
                    [](auto const & model) { return model.instanceViewPtr_ != nullptr; }>{},
                "diagnostics", Common::JsonConditionalMember<&ContainerCodePackageDescription::diagnostics_,
                    [](auto const & model) { return model.diagnostics_ != nullptr; }>{},
                "labels", Common::JsonConditionalMember<&ContainerCodePackageDescription::labels_,
                    [](auto const & model) { return !model.labels_.empty(); }>{}};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::ContainerCodePackageDescription);
