#pragma once

#include <ktl.h>
#include <KTpl.h>
#include <kstream.h>
#include <kfilestream.h>
#include <FabricRuntime_.h>
#include <SfStatus.h>
#include "Common/AssertWF.h"
#include "Common/ComPointer.h"
#include "Common/ErrorCode.h"
#include "Common/Guid.h"
#include "Common/TextTraceComponent.h"
#include "Common/TimeSpan.h"
#include "Common/TraceEventWriter.h"
#include "data/data.public.h"

namespace Data
{
    namespace Utilities
    {
        using ::_delete;
    }
}

// Helper macro used in the product to throw exceptions on allocation failures
#define THROW_ON_ALLOCATION_FAILURE(pointer) \
    if (!pointer) \
    { \
        throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); \
    } \

// Helper macro used in the product to throw exceptions on constructor status failures of sub objects used
#define THROW_ON_CONSTRUCTOR_FAILURE(object) \
    if (!NT_SUCCESS(object.Status())) \
    { \
        throw ktl::Exception(object.Status()); \
    } \

// Helper macro used in the product to convert NTSTATUS to exception
#define THROW_ON_FAILURE(status) \
    if (!NT_SUCCESS(status)) \
    { \
        throw ktl::Exception(status); \
    } \

#define RETURN_ON_FAILURE(status) \
    if (!NT_SUCCESS(status)) \
    { \
        return status; \
    } \

#define CO_RETURN_ON_FAILURE(status) \
    if (!NT_SUCCESS(status)) \
    { \
        co_return status; \
    } \

namespace Data
{
    namespace Utilities
    {
        class BinaryReader;
        class BinaryWriter;
    }
}
