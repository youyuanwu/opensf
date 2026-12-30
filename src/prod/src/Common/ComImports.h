#pragma once

#include "Common/ComponentImports.h"
import opensf.fabricruntime.contracts;

// Match the Linux MIDL calling convention in the COM interface lists.
#define STDMETHODCALLTYPE __cdecl
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
using REFIID = IID const &;
inline constexpr HRESULT E_POINTER = Common::HResultValues::ArgumentNull;
inline constexpr HRESULT E_NOINTERFACE = opensf::abi::NoInterface;
#include "Common/ComInterfaceMacros.h"
