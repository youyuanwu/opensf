#pragma once

#include <FabricAbi.h>

#ifdef __cplusplus
#define REFIID const IID &
#else
#define REFIID const IID *
#endif

#define STDMETHODCALLTYPE __cdecl
#define STDMETHODIMP HRESULT STDMETHODCALLTYPE
#define STDMETHODIMP_(type) type STDMETHODCALLTYPE
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
