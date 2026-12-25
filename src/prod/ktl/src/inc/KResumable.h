/***
*  KtlResumable wrapper 
*
*       Copyright (c) Microsoft Corporation. All rights reserved.
*
****/
#pragma once

#if defined(__cpp_impl_coroutine) && __cpp_impl_coroutine >= 201902L
#include <coroutine>
using std::coroutine_handle;
using std::suspend_always;
using std::suspend_never;
#else
#include <experimental/resumable>
using namespace std::experimental;
#endif

