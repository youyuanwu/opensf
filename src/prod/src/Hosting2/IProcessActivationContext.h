// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Hosting2
{
    class IProcessActivationContext
    {
        

    public:
        IProcessActivationContext() 
        {
        }

        virtual ~IProcessActivationContext()
        {
        }

        virtual Common::ErrorCode TerminateAndCleanup(bool processGracefulExited, uint uExitCode) = 0;
        virtual Common::ErrorCode ResumeProcess() = 0;

        __declspec(property(get=get_ProcessId)) uint32 ProcessId;
        virtual uint32 get_ProcessId() const = 0;

        __declspec(property(get = get_ContainerId)) std::wstring ContainerId;
        virtual std::wstring get_ContainerId() const = 0;

        __declspec(property(get = get_DebuggerProcessId)) uint32 DebuggerProcessId;
        virtual uint32 get_DebuggerProcessId() const = 0;

        __declspec(property(get=get_HasConsole)) bool const & HasConsole;
        virtual bool const & get_HasConsole() const = 0;
    };
}
