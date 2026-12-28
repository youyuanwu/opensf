#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>
#include <unistd.h>
#include "Common/AssertWF.h"
#include "Common/EnumTrace.h"
#include "Common/FabricSerializationMacros.h"
#include "Common/IntegerTypes.h"
#include "Common/RwLock.h"
#include "Common/Win32Types.h"

import opensf.common.components;

// These declarations are imported. Only their code-generating macros are textual.
#define OPENSF_IMPORT_COMPONENTS
#include "Common/ComponentConfig.h"
#include "Common/StateMachine.h"
#include "Common/Serializable.h"

inline constexpr HRESULT S_OK = Common::HResultValues::Success;
inline constexpr bool FAILED(HRESULT result) { return result < 0; }
inline constexpr bool SUCCEEDED(HRESULT result) { return result >= 0; }
