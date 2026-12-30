#pragma once

#include <rpc.h>

#define __RPCNDR_H_VERSION__ 500
#define DECLSPEC_UUID(id) __declspec(uuid(id))
#define MIDL_INTERFACE(id) struct DECLSPEC_UUID(id)
