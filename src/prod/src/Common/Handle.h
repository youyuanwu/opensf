// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include "Common/NativeHandle.h"
#include "Common/macro.h"
#include "Common/StringLiteral.h"
#include "Common/TextTraceWriter.h"
#include "Common/TraceTaskCodes.h"
#include "Common/VariableArgument.h"

namespace Common
{
    // A simple wrapper type to Windows HANDLE type to support RAII and 
    // sharing of the handles between multiple parts of the program
    class Handle :
        Common::TextTraceComponent<Common::TraceTaskCodes::Common>
    {
        DENY_COPY(Handle);

    public:
            struct DUPLICATE{};

            explicit Handle(NativeHandle hValue) : hValue_(hValue) { }

            explicit Handle(Handle && other) : hValue_(other.hValue_) 
            {
                other.hValue_ = nullptr;
            }

            Handle(Handle const & other, DUPLICATE)
                : hValue_(nullptr)
            {
                if (other.Value)
                {
#if !defined(PLATFORM_UNIX)
                    if(!::DuplicateHandle(
                            ::GetCurrentProcess(),
                            other.Value,
                            ::GetCurrentProcess(),
                            &hValue_,
                            0,
                            false,
                            DUPLICATE_SAME_ACCESS))
                    {
                        WriteWarning(
                            "Handle",
                            "DuplicateHandle failed for {0}. Reason: {1}",
                            other.Value,
                            ::GetLastError());
                    }
#else
                    hValue_ = other.Value;
#endif
                }
            }

            Handle(NativeHandle hValue, DUPLICATE)
                : hValue_(nullptr)
            {
                if (hValue)
                {
#if !defined(PLATFORM_UNIX)
                    if(!::DuplicateHandle(
                            ::GetCurrentProcess(),
                            hValue,
                            ::GetCurrentProcess(),
                            &hValue_,
                            0,
                            false,
                            DUPLICATE_SAME_ACCESS))
                    {
                        WriteWarning(
                            "Handle",
                            "DuplicateHandle failed for {0}. Reason: {1}",
                            hValue,
                            ::GetLastError());
                    }
#else
                    hValue_ = hValue;
#endif
                }
            }

            ~Handle()
            {
#if !defined(PLATFORM_UNIX)
                if (hValue_)
                {
                    if (!::CloseHandle(hValue_))
                    {
                        WriteWarning(
                            "Handle",
                            "CloseHandle failed for {0}. Reason: {1}",
                            hValue_,
                            ::GetLastError());
                    }
                }
#endif
            }
        
            __declspec(property(get=get_Value)) NativeHandle Value;
            NativeHandle get_Value() const { return hValue_; }

            void clear_Value() { hValue_ = nullptr; }

        private:
            NativeHandle hValue_;
    };

    typedef std::unique_ptr<Handle> HandleUPtr;
    typedef std::shared_ptr<Handle> HandleSPtr;
}
