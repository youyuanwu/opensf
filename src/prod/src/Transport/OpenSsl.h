#pragma once

// SF defines _WIN64 for its ABI. OpenSSL must select the host's socket headers.
#pragma push_macro("_WIN64")
#undef _WIN64
#include <openssl/err.h>
#include <openssl/ssl.h>
#pragma pop_macro("_WIN64")
