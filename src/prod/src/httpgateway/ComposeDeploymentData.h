// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <optional>
#include <tuple>

namespace HttpGateway
{
    class RegistryCredential : public Common::IFabricJsonSerializable
    {
    public:
        __declspec(property(get = get_RegistryUserName)) std::wstring const& RegistryUserName;
        std::wstring const& get_RegistryUserName() const { return registryUserName_; }

        __declspec(property(get = get_RegistryPassword)) std::wstring const& RegistryPassword;
        std::wstring const& get_RegistryPassword() const { return registryPassword_; }

        __declspec(property(get = get_PasswordEncrypted)) bool PasswordEncrypted;
        bool get_PasswordEncrypted() const { return passwordEncrypted_; }

        std::wstring && TakeUserName() { return std::move(registryUserName_); }
        std::wstring && TakePassword() { return std::move(registryPassword_); }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        std::wstring registryUserName_;
        std::wstring registryPassword_;
        bool passwordEncrypted_ = false;

        // Apply deprecated names last within each occurrence of a credential object.
        template<class Target>
        struct Input
        {
            Target & target;
            std::optional<std::wstring> userName;
            std::optional<std::wstring> password;

            static constexpr auto json_fields = std::tuple{
                "RegistryUserName", [](auto & input) -> auto & { return input.target.registryUserName_; },
                "RegistryPassword", [](auto & input) -> auto & { return input.target.registryPassword_; },
                "PasswordEncrypted", [](auto & input) -> auto & { return input.target.passwordEncrypted_; },
                "RepositoryUserName", &Input::userName,
                "RepositoryPassword", &Input::password};

            void apply()
            {
                if (userName) { target.registryUserName_ = std::move(*userName); }
                if (password) { target.registryPassword_ = std::move(*password); }
            }
        };

    public:
        static constexpr auto json_fields = std::tuple{
            "RegistryUserName", &RegistryCredential::registryUserName_,
            "RegistryPassword", &RegistryCredential::registryPassword_,
            "PasswordEncrypted", &RegistryCredential::passwordEncrypted_,
            "RepositoryUserName", &RegistryCredential::registryUserName_,
            "RepositoryPassword", &RegistryCredential::registryPassword_};

        auto json_input() { return Input<RegistryCredential>{*this, {}, {}}; }

        // RepositoryCredential overlays individual fields, not the whole object.
        struct Patch
        {
            Patch() = default;

            std::optional<std::wstring> registryUserName_;
            std::optional<std::wstring> registryPassword_;
            std::optional<bool> passwordEncrypted_;

            auto json_input() { return Input<Patch>{*this, {}, {}}; }

            void apply(RegistryCredential & target)
            {
                if (registryUserName_) { target.registryUserName_ = std::move(*registryUserName_); }
                if (registryPassword_) { target.registryPassword_ = std::move(*registryPassword_); }
                if (passwordEncrypted_) { target.passwordEncrypted_ = *passwordEncrypted_; }
            }
        };
    };

    class CreateComposeDeploymentData : public Common::IFabricJsonSerializable
    {
    public:
        __declspec(property(get = get_DeploymentName)) std::wstring const & DeploymentName;
        std::wstring const & get_DeploymentName() const { return deploymentName_; }

        __declspec(property(get = get_ComposeFileContent)) std::wstring const& ComposeFileContent;
        std::wstring const& get_ComposeFileContent() const { return composeFileContent_; }

        __declspec(property(get = get_RegistryCredential)) RegistryCredential const& RegistryCredentialObj;
        RegistryCredential const& get_RegistryCredential() const { return registryCredential_; }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    protected:
        std::wstring deploymentName_;
        std::wstring composeFileContent_;
        RegistryCredential registryCredential_;

        template<class Model>
        using Input = Common::JsonAliasInput<Model, &CreateComposeDeploymentData::registryCredential_,
            "RepositoryCredential", RegistryCredential::Patch>;

    public:
        static constexpr auto json_fields = std::tuple{
            "DeploymentName", &CreateComposeDeploymentData::deploymentName_,
            "ComposeFileContent", &CreateComposeDeploymentData::composeFileContent_,
            "RegistryCredential", &CreateComposeDeploymentData::registryCredential_,
            "RepositoryCredential", Common::JsonWireMember<&CreateComposeDeploymentData::registryCredential_>{}};

        auto json_input() { return Input<CreateComposeDeploymentData>{*this, {}}; }
    };

    class UpgradeComposeDeploymentData : public CreateComposeDeploymentData
    {
    public:
        __declspec(property(get = get_RegistryCredential)) RegistryCredential & RegistryCredentialObj;
        RegistryCredential & get_RegistryCredential() { return registryCredential_; }

        __declspec(property(get=get_UpgradeKind)) ServiceModel::UpgradeType::Enum &UpgradeKind;
        ServiceModel::UpgradeType::Enum const& get_UpgradeKind() const { return upgradeType_; }

        __declspec(property(get=get_UpgradeMode)) ServiceModel::RollingUpgradeMode::Enum &UpgradeMode;
        ServiceModel::RollingUpgradeMode::Enum const& get_UpgradeMode() const { return rollingUpgradeMode_; }

        __declspec(property(get=get_ForceRestart)) bool ForceRestart;
        bool get_ForceRestart() const { return forceRestart_; }

        __declspec(property(get=get_ReplicaChkTimeout)) std::uint32_t ReplicaSetTimeoutInSec;
        std::uint32_t get_ReplicaChkTimeout() const { return replicaSetCheckTimeoutInSeconds_; }

        __declspec(property(get=get_MonitoringPolicy)) ServiceModel::RollingUpgradeMonitoringPolicy const & MonitoringPolicy;
        ServiceModel::RollingUpgradeMonitoringPolicy const& get_MonitoringPolicy() const { return monitoringPolicy_; }

        __declspec(property(get=get_HealthPolicy)) std::shared_ptr<ServiceModel::ApplicationHealthPolicy> const & HealthPolicy;
        std::shared_ptr<ServiceModel::ApplicationHealthPolicy> const& get_HealthPolicy() const { return healthPolicy_; }

        ServiceModel::RollingUpgradeMonitoringPolicy && TakeMonitoringPolicy() { return std::move(monitoringPolicy_); }
        std::wstring && TakeDeploymentName() { return std::move(deploymentName_); }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        ServiceModel::UpgradeType::Enum upgradeType_{};
        std::uint32_t replicaSetCheckTimeoutInSeconds_{};
        ServiceModel::RollingUpgradeMode::Enum rollingUpgradeMode_{};
        bool forceRestart_{};
        ServiceModel::RollingUpgradeMonitoringPolicy monitoringPolicy_;
        std::shared_ptr<ServiceModel::ApplicationHealthPolicy> healthPolicy_;

        static constexpr auto isRolling = [](auto const & model) { return model.upgradeType_ == ServiceModel::UpgradeType::Rolling; };

    public:
        static constexpr auto json_fields = std::tuple_cat(CreateComposeDeploymentData::json_fields, std::tuple{
            "UpgradeKind", Common::JsonWireMember<&UpgradeComposeDeploymentData::upgradeType_>{},
            "RollingUpgradeMode", Common::JsonConditionalMember<&UpgradeComposeDeploymentData::rollingUpgradeMode_, isRolling>{},
            "UpgradeReplicaSetCheckTimeoutInSeconds", Common::JsonConditionalMember<&UpgradeComposeDeploymentData::replicaSetCheckTimeoutInSeconds_, isRolling>{},
            "ForceRestart", Common::JsonConditionalMember<&UpgradeComposeDeploymentData::forceRestart_, isRolling>{},
            "MonitoringPolicy", Common::JsonConditionalMember<&UpgradeComposeDeploymentData::monitoringPolicy_, isRolling>{},
            "ApplicationHealthPolicy", Common::JsonConditionalMember<&UpgradeComposeDeploymentData::healthPolicy_,
                [](auto const & model) { return isRolling(model) && model.healthPolicy_ != nullptr; }>{}});

        auto json_input() { return Input<UpgradeComposeDeploymentData>{*this, {}}; }
    };
}
