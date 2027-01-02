#pragma once

// TStore and its providers still need delayed parsing. Parse their libc++
// headers before importing KTL so Clang doesn't redefine the templates.
#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <exception>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <shared_mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <ktl.h>
import opensf.ktl.tasks;
#include "Common/AssertWF.h"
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
    if (!ktl::status::succeeded(object.Status())) \
    { \
        throw ktl::Exception(object.Status()); \
    } \

// Helper macro used in the product to convert NTSTATUS to exception
#define THROW_ON_FAILURE(statusValue) \
    if (!ktl::status::succeeded(statusValue)) \
    { \
        throw ktl::Exception(statusValue); \
    } \

#define RETURN_ON_FAILURE(statusValue) \
    if (!ktl::status::succeeded(statusValue)) \
    { \
        return statusValue; \
    } \

#define CO_RETURN_ON_FAILURE(statusValue) \
    if (!ktl::status::succeeded(statusValue)) \
    { \
        co_return statusValue; \
    } \

namespace Data
{
    namespace Utilities
    {
        class BinaryReader;
        class BinaryWriter;
    }
}
