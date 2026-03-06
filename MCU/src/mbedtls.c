/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-22     ep       the first version
 */

#include "mbedtls.h"

//#include <immintrin.h> // 针对SIMD优化

// 强制内联和优化提示
#define ALWAYS_INLINE __attribute__((always_inline)) inline
#define LIKELY(x) __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)

// 平台相关的快速旋转操作
#if defined(__x86_64__) || defined(__i386__)
#define ROTL32(x, n) ({ \
    uint32_t _x = (x); \
    uint8_t _n = (n); \
    asm("roll %%cl, %0" : "+r" (_x) : "c" (_n)); \
    _x; \
})
#else
#define ROTL32(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
#endif

typedef struct {
    uint32_t state[5];
    uint64_t count;
    uint8_t buffer[64];
} sha1_context;

// 一次性处理完整块，减少函数调用开销
ALWAYS_INLINE static void sha1_process_block_optimized(uint32_t state[5], const uint8_t block[64]) {
    uint32_t a, b, c, d, e;
    uint32_t w[16]; // 只存储16个字，其余动态计算

    // 批量加载，减少内存访问
    const uint32_t *block32 = (const uint32_t*)block;

    // 使用寄存器存储状态
    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];

    // 预加载前16个字（大端序转换）
    for (int i = 0; i < 16; i++) {
        w[i] = __builtin_bswap32(block32[i]);
    }

    // 阶段1: 0-19轮 (使用f1)
    #define F1(b, c, d) (((b) & (c)) | ((~(b)) & (d)))
    #define K1 0x5A827999

    // 展开前4轮
    e += ROTL32(a, 5) + F1(b, c, d) + K1 + w[0]; b = ROTL32(b, 30);
    d += ROTL32(e, 5) + F1(a, b, c) + K1 + w[1]; a = ROTL32(a, 30);
    c += ROTL32(d, 5) + F1(e, a, b) + K1 + w[2]; e = ROTL32(e, 30);
    b += ROTL32(c, 5) + F1(d, e, a) + K1 + w[3]; d = ROTL32(d, 30);

    // 继续展开阶段1的剩余轮次
    for (int i = 4; i < 20; i++) {
        uint32_t wt;
        if (i < 16) {
            wt = w[i];
        } else {
            wt = ROTL32(w[(i-3)&15] ^ w[(i-8)&15] ^ w[(i-14)&15] ^ w[(i-16)&15], 1);
            w[i&15] = wt;
        }
        a += ROTL32(b, 5) + F1(c, d, e) + K1 + wt; c = ROTL32(c, 30);

        // 轮换变量（避免实际移动）
        uint32_t temp = e; e = d; d = c; c = b; b = a; a = temp;
    }

    // 阶段2: 20-39轮 (使用f2)
    #define F2(b, c, d) ((b) ^ (c) ^ (d))
    #define K2 0x6ED9EBA1

    for (int i = 20; i < 40; i++) {
        uint32_t wt = ROTL32(w[(i-3)&15] ^ w[(i-8)&15] ^ w[(i-14)&15] ^ w[(i-16)&15], 1);
        w[i&15] = wt;

        a += ROTL32(b, 5) + F2(c, d, e) + K2 + wt; c = ROTL32(c, 30);
        uint32_t temp = e; e = d; d = c; c = b; b = a; a = temp;
    }

    // 阶段3: 40-59轮 (使用f3)
    #define F3(b, c, d) (((b) & (c)) | ((b) & (d)) | ((c) & (d)))
    #define K3 0x8F1BBCDC

    for (int i = 40; i < 60; i++) {
        uint32_t wt = ROTL32(w[(i-3)&15] ^ w[(i-8)&15] ^ w[(i-14)&15] ^ w[(i-16)&15], 1);
        w[i&15] = wt;

        a += ROTL32(b, 5) + F3(c, d, e) + K3 + wt; c = ROTL32(c, 30);
        uint32_t temp = e; e = d; d = c; c = b; b = a; a = temp;
    }

    // 阶段4: 60-79轮 (使用f4 = f2)
    #define K4 0xCA62C1D6

    for (int i = 60; i < 80; i++) {
        uint32_t wt = ROTL32(w[(i-3)&15] ^ w[(i-8)&15] ^ w[(i-14)&15] ^ w[(i-16)&15], 1);
        w[i&15] = wt;

        a += ROTL32(b, 5) + F2(c, d, e) + K4 + wt; c = ROTL32(c, 30);
        uint32_t temp = e; e = d; d = c; c = b; b = a; a = temp;
    }

    // 更新状态
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

// 批量处理多个块，减少函数调用开销
void sha1_process_blocks(sha1_context *ctx, const uint8_t *data, size_t len) {
    const size_t block_count = len / 64;

    // 批量处理完整块
    for (size_t i = 0; i < block_count; i++) {
        sha1_process_block_optimized(ctx->state, data + i * 64);
    }

    ctx->count += block_count * 64;
}

// 使用查找表优化字节序转换
ALWAYS_INLINE static uint32_t bswap32_optimized(uint32_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_bswap32(x);
#elif defined(_MSC_VER)
    return _byteswap_ulong(x);
#else
    return ((x & 0xFF000000) >> 24) |
           ((x & 0x00FF0000) >> 8) |
           ((x & 0x0000FF00) << 8) |
           ((x & 0x000000FF) << 24);
#endif
}

// 内存对齐的数据处理
void sha1_update_aligned(sha1_context *ctx, const uint8_t *input, size_t ilen) {
    size_t fill;
    uint32_t left;

    if (UNLIKELY(ilen == 0)) return;

    left = (uint32_t)(ctx->count & 0x3F);
    fill = 64 - left;

    ctx->count += ilen;

    if (left && ilen >= fill) {
        memcpy(ctx->buffer + left, input, fill);
        sha1_process_block_optimized(ctx->state, ctx->buffer);
        input += fill;
        ilen -= fill;
        left = 0;
    }

    // 处理完整块
    if (ilen >= 64) {
        size_t blocks = ilen / 64;
        sha1_process_blocks(ctx, input, blocks * 64);
        input += blocks * 64;
        ilen -= blocks * 64;
    }

    if (ilen > 0) {
        memcpy(ctx->buffer + left, input, ilen);
    }
}

// 优化的初始化函数
void sha1_init_optimized(sha1_context *ctx) {
    memset(ctx, 0, sizeof(sha1_context));

    ft24c1024_Read_Random(SHA1_A_ADD,(uint8_t *)&ctx->state[0],4);
    rt_thread_delay(5);
    ft24c1024_Read_Random(SHA1_B_ADD,(uint8_t *)&ctx->state[1],4);
    rt_thread_delay(5);
    ft24c1024_Read_Random(SHA1_C_ADD,(uint8_t *)&ctx->state[2],4);
    rt_thread_delay(5);
    ft24c1024_Read_Random(SHA1_D_ADD,(uint8_t *)&ctx->state[3],4);
    rt_thread_delay(5);
    ft24c1024_Read_Random(SHA1_E_ADD,(uint8_t *)&ctx->state[4],4);
    rt_thread_delay(5);
    /*
    ctx->state[0] = SHA1_A;
    ctx->state[1] = SHA1_B;
    ctx->state[2] = SHA1_C;
    ctx->state[3] = SHA1_D;
    ctx->state[4] = SHA1_E;
    */
}

// 优化的完成函数
void sha1_finish_optimized(sha1_context *ctx, uint8_t output[20]) {
    uint8_t msglen[8];
    uint32_t high, low;

    high = (ctx->count >> 29);
    low = (ctx->count << 3);

    // 大端序存储长度
    msglen[0] = (uint8_t)(high >> 24);
    msglen[1] = (uint8_t)(high >> 16);
    msglen[2] = (uint8_t)(high >> 8);
    msglen[3] = (uint8_t)(high);
    msglen[4] = (uint8_t)(low >> 24);
    msglen[5] = (uint8_t)(low >> 16);
    msglen[6] = (uint8_t)(low >> 8);
    msglen[7] = (uint8_t)(low);

    size_t last = ctx->count & 0x3F;
    size_t padn = (last < 56) ? (56 - last) : (120 - last);

    uint8_t padding[64] = {0x80}; // 第一个字节是0x80，其余为0

    sha1_update_aligned(ctx, padding, padn);
    sha1_update_aligned(ctx, msglen, 8);

    // 输出结果（大端序）
    for (int i = 0; i < 5; i++) {
        uint32_t val = bswap32_optimized(ctx->state[i]);
        memcpy(output + i * 4, &val, 4);
    }
}

// 一次性计算接口（最高效）
void sha1_optimized(const uint8_t *input, size_t ilen, uint8_t output[20]) {
    sha1_context ctx;
    sha1_init_optimized(&ctx);
    sha1_update_aligned(&ctx, input, ilen);
    sha1_finish_optimized(&ctx, output);
}
