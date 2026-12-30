#pragma once

#include <FabricAbi.h>

#ifdef __cplusplus
#define REFIID const IID &
#else
#define REFIID const IID *
#endif

#define STDMETHODCALLTYPE __cdecl
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
