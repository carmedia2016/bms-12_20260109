/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-22     ep       the first version
 */
#ifndef MBEDTLS_H_
#define MBEDTLS_H_

#include <stdint.h>
#include <string.h>
#include "ft24c1024.h"

#define WK_BMS

#ifdef WK_BMS
#define SHA1_A  0x67452301
#define SHA1_B  0xEFCDAB89
#define SHA1_C  0x98BADCFE
#define SHA1_D  0x10325476
#define SHA1_E  0xC3D2E1F0
#endif



void sha1_optimized(const uint8_t *input, size_t ilen, uint8_t output[20]);

#endif /* MCU_INC_MBEDTLS_H_ */
