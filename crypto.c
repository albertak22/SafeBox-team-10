#include "safebox.h"

#define CRYPTO_BUFFER_SIZE 4096

static int derive_key(const char *password, const unsigned char *salt, unsigned char *key) {
    if (PKCS5_PBKDF2_HMAC(password, strlen(password), salt, AES_SALT_SIZE,
                          AES_PBKDF2_ITER, EVP_sha256(), AES_KEY_SIZE, key) != 1) {
        return -1;
    }
    return 0;
}

int encrypt_file_aes(const char *src, const char *dest, const char *password) {
    int src_fd = -1, dest_fd = -1, result = -1;
    unsigned char salt[AES_SALT_SIZE], iv[AES_IV_SIZE], key[AES_KEY_SIZE];
    unsigned char inbuf[CRYPTO_BUFFER_SIZE];
    unsigned char outbuf[CRYPTO_BUFFER_SIZE + EVP_MAX_BLOCK_LENGTH];
    int outlen = 0;
    ssize_t n;
    EVP_CIPHER_CTX *ctx = NULL;

    if (RAND_bytes(salt, sizeof(salt)) != 1 || RAND_bytes(iv, sizeof(iv)) != 1) {
        fprintf(stderr, "RAND_bytes failed.\n");
        return -1;
    }
    if (derive_key(password, salt, key) == -1) {
        fprintf(stderr, "Key derivation failed.\n");
        return -1;
    }
    src_fd = open(src, O_RDONLY);
    if (src_fd == -1) { perror("open source file"); goto cleanup; }
    dest_fd = open(dest, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (dest_fd == -1) { perror("open encrypted file"); goto cleanup; }

    if (write(dest_fd, AES_MAGIC, AES_MAGIC_SIZE) != AES_MAGIC_SIZE ||
        write(dest_fd, salt, AES_SALT_SIZE) != AES_SALT_SIZE ||
        write(dest_fd, iv, AES_IV_SIZE) != AES_IV_SIZE) {
        perror("write AES header");
        goto cleanup;
    }

    ctx = EVP_CIPHER_CTX_new();
    if (ctx == NULL) { fprintf(stderr, "EVP_CIPHER_CTX_new failed.\n"); goto cleanup; }
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "EVP_EncryptInit_ex failed.\n"); goto cleanup;
    }
    while ((n = read(src_fd, inbuf, sizeof(inbuf))) > 0) {
        if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, (int)n) != 1) {
            fprintf(stderr, "EVP_EncryptUpdate failed.\n"); goto cleanup;
        }
        if (write(dest_fd, outbuf, outlen) != outlen) { perror("write encrypted data"); goto cleanup; }
    }
    if (n == -1) { perror("read source file"); goto cleanup; }
    if (EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "EVP_EncryptFinal_ex failed.\n"); goto cleanup;
    }
    if (write(dest_fd, outbuf, outlen) != outlen) { perror("write final encrypted data"); goto cleanup; }
    result = 0;
cleanup:
    if (ctx != NULL) EVP_CIPHER_CTX_free(ctx);
    if (src_fd != -1) close(src_fd);
    if (dest_fd != -1) close(dest_fd);
    memset(key, 0, sizeof(key));
    return result;
}

int decrypt_file_aes(const char *src, const char *dest, const char *password) {
    int src_fd = -1, dest_fd = -1, result = -1;
    unsigned char magic[AES_MAGIC_SIZE], salt[AES_SALT_SIZE], iv[AES_IV_SIZE], key[AES_KEY_SIZE];
    unsigned char inbuf[CRYPTO_BUFFER_SIZE];
    unsigned char outbuf[CRYPTO_BUFFER_SIZE + EVP_MAX_BLOCK_LENGTH];
    int outlen = 0;
    ssize_t n;
    EVP_CIPHER_CTX *ctx = NULL;

    src_fd = open(src, O_RDONLY);
    if (src_fd == -1) { perror("open encrypted file"); goto cleanup; }
    if (read(src_fd, magic, AES_MAGIC_SIZE) != AES_MAGIC_SIZE ||
        memcmp(magic, AES_MAGIC, AES_MAGIC_SIZE) != 0) {
        fprintf(stderr, "Invalid SafeBox encrypted file.\n"); goto cleanup;
    }
    if (read(src_fd, salt, AES_SALT_SIZE) != AES_SALT_SIZE || read(src_fd, iv, AES_IV_SIZE) != AES_IV_SIZE) {
        fprintf(stderr, "Invalid AES header.\n"); goto cleanup;
    }
    if (derive_key(password, salt, key) == -1) {
        fprintf(stderr, "Key derivation failed.\n"); goto cleanup;
    }
    dest_fd = open(dest, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (dest_fd == -1) { perror("open output file"); goto cleanup; }
    ctx = EVP_CIPHER_CTX_new();
    if (ctx == NULL) { fprintf(stderr, "EVP_CIPHER_CTX_new failed.\n"); goto cleanup; }
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "EVP_DecryptInit_ex failed.\n"); goto cleanup;
    }
    while ((n = read(src_fd, inbuf, sizeof(inbuf))) > 0) {
        if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, (int)n) != 1) {
            fprintf(stderr, "EVP_DecryptUpdate failed.\n"); goto cleanup;
        }
        if (write(dest_fd, outbuf, outlen) != outlen) { perror("write decrypted data"); goto cleanup; }
    }
    if (n == -1) { perror("read encrypted file"); goto cleanup; }
    if (EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Decryption failed. Wrong password or corrupted file.\n"); goto cleanup;
    }
    if (write(dest_fd, outbuf, outlen) != outlen) { perror("write final decrypted data"); goto cleanup; }
    result = 0;
cleanup:
    if (ctx != NULL) EVP_CIPHER_CTX_free(ctx);
    if (src_fd != -1) close(src_fd);
    if (dest_fd != -1) close(dest_fd);
    memset(key, 0, sizeof(key));
    return result;
}
