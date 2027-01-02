// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Hosting2
{
    class ExposedPort : public Common::IFabricJsonSerializable
    {
    public:
        ExposedPort(){};
        ~ExposedPort(){};
        void JsonProperties(Common::JsonFields &) override
        {
        }
    };

    class IPAMConfig : public Common::IFabricJsonSerializable
    {
    public:
        IPAMConfig();
        ~IPAMConfig();
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(IPAMConfig::IPv4AddressParameter, IPv4Address, !IPv4Address.empty());
            fields.Field(IPAMConfig::IPv6AddressParameter, IPv6Address, !IPv6Address.empty());
        }
    public:
        std::wstring IPv4Address;
        std::wstring IPv6Address;
        static Common::WStringLiteral const IPv4AddressParameter;
        static Common::WStringLiteral const IPv6AddressParameter;
        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
        {
            w.Write("IPAMConfig { ");
            w.Write("IPv4Address = {0}", IPv4Address);
            w.Write("IPv6Address = {0}", IPv6Address);
            w.Write("}");
        }
    };

    class UnderlayNetworkConfig : public Common::IFabricJsonSerializable
    {
    public:
        UnderlayNetworkConfig();
        ~UnderlayNetworkConfig();
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(UnderlayNetworkConfig::IPAMConfigParameter, IpamConfig);
        }
    public:
        IPAMConfig IpamConfig;
        static Common::WStringLiteral const IPAMConfigParameter;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
        {
            w.Write("UnderlayNetworkConfig { ");
            w.Write("{0}", IpamConfig);
            w.Write("}");
        }
    };

    class EndpointsConfig : public Common::IFabricJsonSerializable
    {
    public:
        EndpointsConfig();
        ~EndpointsConfig();
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(EndpointsConfig::UnderlayNetworkConfigParameter, UnderlayConfig);
        }
    public:
        UnderlayNetworkConfig UnderlayConfig;
        static Common::WStringLiteral const UnderlayNetworkConfigParameter;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
        {
            w.Write("EndpointsConfig { ");
            w.Write("{0}", UnderlayConfig);
            w.Write("}");
        }
    };

    class NetworkingConfig : public Common::IFabricJsonSerializable
    {
    public:
        NetworkingConfig();
        ~NetworkingConfig();
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(NetworkingConfig::EndpointsConfigParameter, EndpointConfig);
        }
    public:
        EndpointsConfig EndpointConfig;
        static Common::WStringLiteral const EndpointsConfigParameter;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
        {
            w.Write("NetworkingConfig { ");
            w.Write("{0}", EndpointConfig);
            w.Write("}");
        }
    };

    class ContainerConfig
        : public Common::IFabricJsonSerializable
    {
    public:
        ContainerConfig();
        ContainerConfig(ContainerConfig &&);
        ContainerConfig const & operator =(ContainerConfig && other);

        ~ContainerConfig();

        static Common::ErrorCode CreateContainerConfig(
            std::vector<ServiceModel::ContainerVolumeDescription> const & localVolumes,
            std::vector<ServiceModel::ContainerVolumeDescription> const & mappedVolumes,
            ProcessDescription const & processDescription,
            ContainerDescription const & containerDescription,
            std::wstring const & dockerVersion,
            __out ContainerConfig & containerConfig);

        static std::wstring GetDnsSearchOptions(std::wstring const & appName);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ContainerConfig::ImageParameter, Image);
            fields.Field(ContainerConfig::EnvParameter, Env, !Env.empty());
            fields.Field(ContainerConfig::CmdParameter, Cmd, !Cmd.empty());
            fields.Field(ContainerConfig::EntryPointParameter, EntryPoint, !EntryPoint.empty());
            fields.Field(ContainerConfig::HostConfigParameter, HostConfig);
            fields.Field(ContainerConfig::HostnameParameter, Hostname, !Hostname.empty());
            fields.SimpleMap(ContainerConfig::LabelsParameter, Labels);
            fields.SimpleMap(ContainerConfig::ExposedPortsParameter, ExposedPorts);
            fields.Field(ContainerConfig::NetworkingConfigParameter, NetworkConfig, !(NetworkConfig.EndpointConfig.UnderlayConfig.IpamConfig.IPv4Address.empty()));
            fields.Field(ContainerConfig::LogPathParameter, LogPath);
            fields.Field(ContainerConfig::TtyParameter, Tty, Tty);
            fields.Field(ContainerConfig::OpenStdinParameter, OpenStdin, OpenStdin);
        }

    public:
        std::wstring Image;
        std::vector<std::wstring> Env;
        std::vector<std::wstring> Cmd;
        std::vector<std::wstring> EntryPoint;
        std::map<std::wstring, std::wstring> Labels;
        std::map<std::wstring, ExposedPort> ExposedPorts;
        ContainerHostConfig HostConfig;
        NetworkingConfig NetworkConfig;
        std::wstring Hostname;
        std::wstring LogPath;
        bool Tty;
        bool OpenStdin;

        static Common::WStringLiteral const ImageParameter;
        static Common::WStringLiteral const EnvParameter;
        static Common::WStringLiteral const CmdParameter;
        static Common::WStringLiteral const EntryPointParameter;
        static Common::WStringLiteral const HostConfigParameter;
        static Common::WStringLiteral const LabelsParameter;
        static Common::WStringLiteral const ExposedPortsParameter;
        static Common::WStringLiteral const NetworkingConfigParameter;
        static Common::WStringLiteral const HostnameParameter;
        static Common::GlobalWString const FabricPackageFileNameEnvironment;
        static Common::GlobalWString const RuntimeSslConnectionCertFilePath;
        static Common::WStringLiteral const LogPathParameter;
        static Common::WStringLiteral const TtyParameter;
        static Common::WStringLiteral const OpenStdinParameter;
        static Common::WStringLiteral const UserLogsDirectoryEnvVarName;
        static double const DockerVersionThreshold;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

    private:
        void AddEnvironmentVariable(std::wstring const &name, std::wstring const &value);
        void AddBinding(std::wstring const &binding);
        Common::ErrorCode SetFabricRuntimeSettings(
            ProcessDescription const & processDescription,
            ContainerDescription const & containerDescription);
        static void AddVolumesToBinds(
            std::vector<std::wstring> & binds,
            std::vector<ServiceModel::ContainerVolumeDescription> const & volumeDescriptions);
    };

    class ContainerInspectResponse : public Common::IFabricJsonSerializable
    {
    public:
        ContainerInspectResponse() = default;
        ~ContainerInspectResponse() = default;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ContainerConfig::HostConfigParameter, HostConfig);
        }

        TestContainerHostConfig HostConfig;
    };

    class CreateContainerResponse : public Common::IFabricJsonSerializable
    {
    public:
        CreateContainerResponse();
        ~CreateContainerResponse();

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(CreateContainerResponse::IdParameter, Id);
        }

        std::wstring Id;
        static Common::WStringLiteral const IdParameter;
    };

    class ContainerState : public Common::IFabricJsonSerializable
    {
    public:
        ContainerState();
        ~ContainerState();
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ContainerState::ErrorParameter, Error);
            fields.Field(ContainerState::PidParameter, Pid);
            fields.Field(ContainerState::IsDeadParameter, IsDead);
        }
    public:
        std::wstring Error;
        DWORD Pid;
        bool IsDead;
        static Common::WStringLiteral const ErrorParameter;
        static Common::WStringLiteral const PidParameter;
        static Common::WStringLiteral const IsDeadParameter;
    };

    class GetContainerResponse : public Common::IFabricJsonSerializable
    {
    public:
        GetContainerResponse();
        ~GetContainerResponse();
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(GetContainerResponse::NamesParameter, Names);
            fields.Field(CreateContainerResponse::IdParameter, Id);
            fields.Field(GetContainerResponse::StateParameter, State);
        }
    public:
        std::vector<std::wstring> Names;
        std::wstring Id;
        std::wstring State;
        static Common::WStringLiteral const NamesParameter;
        static Common::WStringLiteral const StateParameter;
    };

    class DockerResponse : public Common::IFabricJsonSerializable
    {
    public:
        DockerResponse();
        ~DockerResponse();
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(DockerResponse::MessageParameter, Message);
        }
    public:
        std::wstring Message;
        static Common::WStringLiteral const MessageParameter;
    };

    class DockerVersionQueryResponse : public Common::IFabricJsonSerializable
    {
    public:
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(DockerVersionQueryResponse::VersionParameter, Version);
        }
    public:
        std::wstring Version;
        static Common::WStringLiteral const VersionParameter;
    };
}
