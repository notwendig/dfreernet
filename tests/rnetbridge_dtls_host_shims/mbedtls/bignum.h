#pragma once
// ESP-IDF adds a public-header include to upstream PSA bignum.c. Native
// testing needs the declaration wrapper only, without ESP hardware APIs.
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#include "mbedtls/private/bignum.h"
