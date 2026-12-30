#pragma once

#include "Common/AssertWF.h"
#include "Common/ComInterfaceMacros.h"
#include "Common/ErrorCode.h"
#include "Common/HResultImports.h"

import opensf.common.com;
import opensf.win32.errors;

// Match the Linux MIDL calling convention in the COM interface lists.
#define STDMETHODCALLTYPE __cdecl
#define STDMETHODIMP HRESULT STDMETHODCALLTYPE
#define STDMETHODIMP_(type) type STDMETHODCALLTYPE
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
using REFIID = IID const &;
inline constexpr HRESULT E_POINTER = Common::HResultValues::ArgumentNull;
inline constexpr HRESULT E_NOINTERFACE = opensf::abi::NoInterface;
inline constexpr HRESULT E_INVALIDARG = Common::HResultValues::InvalidArgument;
inline constexpr HRESULT E_NOTIMPL = Common::HResultValues::NotImplemented;
inline constexpr HRESULT E_FAIL = Common::HResultValues::OperationFailed;
inline constexpr HRESULT E_ABORT = Common::HResultValues::OperationCanceled;
inline constexpr HRESULT E_OUTOFMEMORY = Common::HResultValues::OutOfMemory;
inline constexpr HRESULT E_UNEXPECTED = opensf::win32::Unexpected;
inline constexpr HRESULT E_PENDING = opensf::win32::Pending;
inline constexpr HRESULT S_FALSE = opensf::win32::FalseResult;
