#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "tpm_sim.h"
#include "tpm_definitions.h"
#include "tpm_commands.h"

void build_getrandom_cmd(uint8_t *buf, size_t *len, uint16_t bytes_requested) {
    // Tag (2 bytes)
    buf[0] = (TPM_ST_NO_SESSIONS >> 8) & 0xFF;
    buf[1] = TPM_ST_NO_SESSIONS & 0xFF;

    // CommandSize (4 bytes)
    uint32_t cmd_size = 10 + 2; // header + param
    buf[2] = (cmd_size >> 24) & 0xFF;
    buf[3] = (cmd_size >> 16) & 0xFF;
    buf[4] = (cmd_size >> 8) & 0xFF;
    buf[5] = cmd_size & 0xFF;

    // CommandCode (4 bytes)
    buf[6] = (TPM_CC_GetRandom >> 24) & 0xFF;
    buf[7] = (TPM_CC_GetRandom >> 16) & 0xFF;
    buf[8] = (TPM_CC_GetRandom >> 8) & 0xFF;
    buf[9] = TPM_CC_GetRandom & 0xFF;

    // Bytes requested (2 bytes)
    buf[10] = (bytes_requested >> 8) & 0xFF;
    buf[11] = bytes_requested & 0xFF;
    *len = cmd_size;
}

int main() {
    printf("Initializing test...\n");

    tpm_sim_ctx ctx;
    uint8_t cmd_buf[32];
    size_t cmd_len;
    uint8_t *resp_buf = NULL;
    size_t resp_len = 0;

    printf("\n");
    printf("Testing TPM2_GetRandom command...\n");
    build_getrandom_cmd(cmd_buf, &cmd_len, 16);

    TPM_RC result = tpm_sim_execute(&ctx, cmd_buf, cmd_len, &resp_buf, &resp_len);

    printf("tpm_sim_execute returned: %d\n", result);
    printf("Response length: %zu\n", resp_len);
    if (resp_buf && resp_len > 0) {
        printf("Response bytes: ");
        for (size_t i = 0; i < resp_len; ++i) {
            printf("%02X ", resp_buf[i]);
        }
        printf("\n");
        free(resp_buf);
    }
    else {
        printf("No response buffer.\n");
    }

    printf("\n");
    printf("Testing crypto_compute_symmetric_unique_sha256...\n");
    TPMT_SENSITIVE sensitive;
    sensitive.auth_value.size = 0;
    sensitive.seed_value.size = 32;
    printf("Seed value: ");
    for (int i = 0; i < 32; i++) {
        sensitive.seed_value.buffer[i] = (uint8_t) i;
        printf("%02X ", sensitive.seed_value.buffer[i]);
    }
    printf("\n");

    sensitive.sensitive_type = TPM_ALG_SYMCIPHER;
    sensitive.sensitive.size = 32;
    printf("Sensitive value: ");
    for (int i = 32; i > 0; i--) {
        sensitive.sensitive.buffer[32 - i] = (uint8_t) i;
        printf("%02X ", sensitive.sensitive.buffer[32 - i]);
    }
    printf("\n");

    TPMU_PUBLIC_ID unique;
    result = crypto_compute_symmetric_unique_sha256(&sensitive, unique.buffer, &unique.size);
    if (result == TPM_RC_SUCCESS) {
        printf("Computed unique (SHA256): ");
        for (int i = 0; i < unique.size; i++) {
            printf("%02X ", unique.buffer[i]);
        }
        printf("\n");
    }
    else {
        printf("Failed to compute unique, error code: %d\n", result);
    }

    printf("\n");
    printf("Testing crypto_compute_symmetric_unique...\n");
    TPMT_PUBLIC public_area;
    public_area.name_algo = TPM_ALG_SHA256;
    public_area.type = TPM_ALG_SYMCIPHER;
    TPMU_PUBLIC_ID unique2;
    result = crypto_compute_symmetric_unique(&public_area, &sensitive, &unique2);
    if (result == TPM_RC_SUCCESS) {
        printf("Computed unique via crypto_compute_symmetric_unique (SHA256): ");
        for (int i = 0; i < unique2.size; i++) {
            printf("%02X ", unique2.buffer[i]);
        }
        printf("\n");
    }
    else {
        printf("Failed to compute unique via crypto_compute_symmetric_unique, error code: %d\n", result);
    }

    printf("\n");
    printf("Testing crypto_generate_symmetric_key...\n");
    TPMT_SENSITIVE sensitive2;
    public_area.parameters.key_bits = 256; // 256 bits key
    result = crypto_generate_symmetric_key(&public_area, &sensitive2);
    if (result == TPM_RC_SUCCESS) {
        printf("Generated symmetric key (SHA256): ");
        for (int i = 0; i < sensitive2.sensitive.size; i++) {
            printf("%02X ", sensitive2.sensitive.buffer[i]);
        }
        printf("\n");
    }
    else {
        printf("Failed to generate symmetric key, error code: %02X\n", result);
    }

    return 0;
}