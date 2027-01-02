// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Hosting2
{
    class ContainerExecCommandJsonWrapper : public Common::IFabricJsonSerializable
    {
    public:
        ContainerExecCommandJsonWrapper() :
            detach_(false),
            tty_(false)
        {
        }

        ~ContainerExecCommandJsonWrapper() {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ContainerExecCommandJsonWrapper::DetachParameter, detach_);
            fields.Field(ContainerExecCommandJsonWrapper::TtyParameter, tty_);
        }

    private:
        bool detach_;
        bool tty_;

        static WStringLiteral const DetachParameter;
        static WStringLiteral const TtyParameter;
    };

    class ContainerIdJsonWrapper : public Common::IFabricJsonSerializable
    {
    public:
        ContainerIdJsonWrapper(wstring containerId) :
            containerId_(containerId)
        {
        }

        ~ContainerIdJsonWrapper() {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ContainerIdJsonWrapper::ContainerIdParameter, containerId_);
        }

    private:
        wstring containerId_;
        static WStringLiteral const ContainerIdParameter;
    };

    class ContainerExecJsonWrapper : public Common::IFabricJsonSerializable
    {
    public:
        ContainerExecJsonWrapper(std::vector<std::wstring> cmd) :
            attachStdin_(true),
            attachStdout_(true),
            attachStderr_(true),
            privileged_(false),
            tty_(true),
            detach_(false),
            detachKeys_(L""),
            cmd_(cmd)
        {
        }

        ~ContainerExecJsonWrapper() {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ContainerExecJsonWrapper::AttachStdinParameter, attachStdin_);
            fields.Field(ContainerExecJsonWrapper::AttachStdoutParameter, attachStdout_);
            fields.Field(ContainerExecJsonWrapper::AttachStderrParameter, attachStderr_);
            fields.Field(ContainerExecJsonWrapper::CmdParameter, cmd_, !cmd_.empty());
            fields.Field(ContainerExecJsonWrapper::DetachKeysParameter, detachKeys_);
            fields.Field(ContainerExecJsonWrapper::DetachParameter, detach_);
            fields.Field(ContainerExecJsonWrapper::PrivilegedParameter, privileged_);
            fields.Field(ContainerExecJsonWrapper::TtyParameter, tty_);
        }

    private:
        bool attachStdin_;
        bool attachStdout_;
        bool attachStderr_;
        bool privileged_;
        bool tty_;
        bool detach_;
        std::vector<std::wstring> cmd_;
        wstring detachKeys_;

        static WStringLiteral const AttachStdinParameter;
        static WStringLiteral const AttachStdoutParameter;
        static WStringLiteral const AttachStderrParameter;
        static WStringLiteral const CmdParameter;
        static WStringLiteral const DetachKeysParameter;
        static WStringLiteral const DetachParameter;
        static WStringLiteral const PrivilegedParameter;
        static WStringLiteral const TtyParameter;
    };

    class SetupExecCommandResponse : public Common::IFabricJsonSerializable
    {
    public:
        SetupExecCommandResponse() {};
        ~SetupExecCommandResponse() {};

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(SetupExecCommandResponse::IdParameter, Id);
        }

        std::wstring Id;
        static Common::WStringLiteral const IdParameter;
    };
}
