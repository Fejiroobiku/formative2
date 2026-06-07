#ifndef CRYPTO_H
#define CRYPTO_H

#include <stdint.h>
#include <stddef.h>

#define SHA256_HASH_SIZE 32
#define SHA256_STRING_SIZE 65

// SHA-256 context structure
typedef struct {
    uint32_t state[8];
    uint64_t count;
    uint8_t buffer[64];
} SHA256_CTX;

// Initialize SHA-256 context
void sha256_init(SHA256_CTX *ctx);

// Update SHA-256 with data
void sha256_update(SHA256_CTX *ctx, const uint8_t *data, size_t len);

// Finalize SHA-256 hash
void sha256_final(SHA256_CTX *ctx, uint8_t *hash);

// Compute SHA-256 hash of a string
void sha256_string(const char *input, char *output);

// Generate transaction ID
void generate_transaction_id(const char *student_id, const char *status, 
                              long timestamp, char *output);

// Verify mock signature (for simulation)
int verify_mock_signature(const char *student_id, const char *data, const char *signature);

#endif