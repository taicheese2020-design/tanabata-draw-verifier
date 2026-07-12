#ifndef ULTRA_TANABATA_COMMITMENT_H
#define ULTRA_TANABATA_COMMITMENT_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TANABATA_KEY_BYTES 32
#define TANABATA_HEX_LENGTH (TANABATA_KEY_BYTES * 2)

typedef struct {
    uint32_t state[8];
    uint64_t bit_count;
    unsigned char buffer[64];
    size_t buffer_length;
} tanabata_sha256_context;

static uint32_t tanabata_rotr32(uint32_t value, unsigned int count) {
    return (value >> count) | (value << (32U - count));
}

static void tanabata_sha256_transform(tanabata_sha256_context *context,
                                      const unsigned char block[64]) {
    static const uint32_t round_constants[64] = {
        0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U,
        0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
        0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U,
        0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
        0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
        0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
        0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
        0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
        0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U,
        0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
        0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U,
        0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
        0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U,
        0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
        0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
        0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U
    };
    uint32_t words[64];
    uint32_t a, b, c, d, e, f, g, h;
    size_t i;

    for (i = 0; i < 16; i++) {
        words[i] = ((uint32_t)block[i * 4] << 24) |
                   ((uint32_t)block[i * 4 + 1] << 16) |
                   ((uint32_t)block[i * 4 + 2] << 8) |
                   (uint32_t)block[i * 4 + 3];
    }
    for (i = 16; i < 64; i++) {
        uint32_t s0 = tanabata_rotr32(words[i - 15], 7) ^
                      tanabata_rotr32(words[i - 15], 18) ^ (words[i - 15] >> 3);
        uint32_t s1 = tanabata_rotr32(words[i - 2], 17) ^
                      tanabata_rotr32(words[i - 2], 19) ^ (words[i - 2] >> 10);
        words[i] = words[i - 16] + s0 + words[i - 7] + s1;
    }

    a = context->state[0]; b = context->state[1]; c = context->state[2]; d = context->state[3];
    e = context->state[4]; f = context->state[5]; g = context->state[6]; h = context->state[7];
    for (i = 0; i < 64; i++) {
        uint32_t s1 = tanabata_rotr32(e, 6) ^ tanabata_rotr32(e, 11) ^ tanabata_rotr32(e, 25);
        uint32_t choice = (e & f) ^ (~e & g);
        uint32_t temporary1 = h + s1 + choice + round_constants[i] + words[i];
        uint32_t s0 = tanabata_rotr32(a, 2) ^ tanabata_rotr32(a, 13) ^ tanabata_rotr32(a, 22);
        uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temporary2 = s0 + majority;
        h = g; g = f; f = e; e = d + temporary1;
        d = c; c = b; b = a; a = temporary1 + temporary2;
    }
    context->state[0] += a; context->state[1] += b; context->state[2] += c; context->state[3] += d;
    context->state[4] += e; context->state[5] += f; context->state[6] += g; context->state[7] += h;
}

static void tanabata_sha256(const unsigned char *input, size_t length,
                            unsigned char output[32]) {
    tanabata_sha256_context context = {
        {0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
         0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U},
        0, {0}, 0
    };
    size_t i;
    uint64_t bit_length = (uint64_t)length * 8U;

    while (length > 0) {
        size_t amount = 64 - context.buffer_length;
        if (amount > length) amount = length;
        memcpy(context.buffer + context.buffer_length, input, amount);
        context.buffer_length += amount;
        input += amount;
        length -= amount;
        if (context.buffer_length == 64) {
            tanabata_sha256_transform(&context, context.buffer);
            context.buffer_length = 0;
        }
    }
    context.buffer[context.buffer_length++] = 0x80U;
    if (context.buffer_length > 56) {
        while (context.buffer_length < 64) context.buffer[context.buffer_length++] = 0;
        tanabata_sha256_transform(&context, context.buffer);
        context.buffer_length = 0;
    }
    while (context.buffer_length < 56) context.buffer[context.buffer_length++] = 0;
    for (i = 0; i < 8; i++) context.buffer[63 - i] = (unsigned char)(bit_length >> (i * 8));
    tanabata_sha256_transform(&context, context.buffer);
    for (i = 0; i < 8; i++) {
        output[i * 4] = (unsigned char)(context.state[i] >> 24);
        output[i * 4 + 1] = (unsigned char)(context.state[i] >> 16);
        output[i * 4 + 2] = (unsigned char)(context.state[i] >> 8);
        output[i * 4 + 3] = (unsigned char)context.state[i];
    }
}

static void tanabata_commit(const unsigned char key[TANABATA_KEY_BYTES],
                            unsigned char commitment[32]) {
    tanabata_sha256(key, TANABATA_KEY_BYTES, commitment);
}

#ifndef TANABATA_DRAW_PROGRAM
static void tanabata_hex_encode(const unsigned char *input, size_t length, char *output) {
    static const char digits[] = "0123456789abcdef";
    size_t i;
    for (i = 0; i < length; i++) {
        output[i * 2] = digits[input[i] >> 4];
        output[i * 2 + 1] = digits[input[i] & 0x0fU];
    }
    output[length * 2] = '\0';
}
#endif

static int tanabata_hex_value(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

static int tanabata_read_hex(const char *prompt, unsigned char output[TANABATA_KEY_BYTES]) {
    char line[128];
    size_t i;
    size_t length;
    printf("%s", prompt);
    if (fgets(line, sizeof(line), stdin) == NULL) return 0;
    length = strcspn(line, "\r\n");
    if (length != TANABATA_HEX_LENGTH) return 0;
    for (i = 0; i < TANABATA_KEY_BYTES; i++) {
        int high = tanabata_hex_value(line[i * 2]);
        int low = tanabata_hex_value(line[i * 2 + 1]);
        if (high < 0 || low < 0) return 0;
        output[i] = (unsigned char)((high << 4) | low);
    }
    return 1;
}

#ifdef TANABATA_DRAW_PROGRAM
typedef struct {
    unsigned char key[TANABATA_KEY_BYTES];
    uint64_t counter;
    unsigned char block[32];
    size_t position;
} tanabata_rng;

static void tanabata_rng_init(tanabata_rng *rng, const unsigned char key[TANABATA_KEY_BYTES]) {
    memcpy(rng->key, key, TANABATA_KEY_BYTES);
    rng->counter = 0;
    rng->position = sizeof(rng->block);
}

static uint32_t tanabata_rng_u32(tanabata_rng *rng) {
    size_t i;
    uint32_t value;
    if (rng->position == sizeof(rng->block)) {
        unsigned char input[40];
        memcpy(input, rng->key, TANABATA_KEY_BYTES);
        for (i = 0; i < 8; i++) input[32 + i] = (unsigned char)(rng->counter >> (56 - i * 8));
        tanabata_sha256(input, sizeof(input), rng->block);
        rng->counter++;
        rng->position = 0;
    }
    value = ((uint32_t)rng->block[rng->position] << 24) |
            ((uint32_t)rng->block[rng->position + 1] << 16) |
            ((uint32_t)rng->block[rng->position + 2] << 8) |
            (uint32_t)rng->block[rng->position + 3];
    rng->position += 4;
    return value;
}

static unsigned int tanabata_uniform(tanabata_rng *rng, unsigned int upper_bound) {
    uint64_t limit = (UINT64_C(1) << 32) / upper_bound * upper_bound;
    uint32_t value;
    do {
        value = tanabata_rng_u32(rng);
    } while ((uint64_t)value >= limit);
    return value % upper_bound;
}
#endif

#endif
