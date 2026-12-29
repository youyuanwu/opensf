#pragma once

// Only the legacy PAL build defines _WIN64 on Linux.
#pragma push_macro("_WIN64")
#undef _WIN64
#include <openssl/err.h>
#include <openssl/ssl.h>
#pragma pop_macro("_WIN64")
