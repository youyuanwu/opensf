#pragma once

#include "Common/AssertWF.h"
#include "Common/ComInterfaceMacros.h"
#include "Common/ErrorCode.h"
#include "Common/HResultImports.h"

import opensf.common.com;

// Match the Linux MIDL calling convention in the COM interface lists.
#define STDMETHODCALLTYPE __cdecl
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
using REFIID = IID const &;
inline constexpr HRESULT E_POINTER = Common::HResultValues::ArgumentNull;
inline constexpr HRESULT E_NOINTERFACE = opensf::abi::NoInterface;
inline constexpr HRESULT E_INVALIDARG = Common::HResultValues::InvalidArgument;
inline constexpr HRESULT E_NOTIMPL = Common::HResultValues::NotImplemented;
inline constexpr HRESULT E_FAIL = Common::HResultValues::OperationFailed;
