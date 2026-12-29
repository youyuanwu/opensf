#pragma once

#include <stdint.h>

// Borrowed bytes shared by native certificate selectors and the Linux SDK.
typedef struct _CRYPTOAPI_BLOB
{
    uint32_t cbData;
    unsigned char *pbData;
} opensf_crypto_blob;
