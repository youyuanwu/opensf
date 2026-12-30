#pragma once

#include "Common/Win32Types.h"
import opensf.fabrictypes;

inline constexpr Common::SfResult S_OK = Common::HResultValues::Success;
inline constexpr bool FAILED(Common::SfResult result) { return result < 0; }
inline constexpr bool SUCCEEDED(Common::SfResult result) { return result >= 0; }
