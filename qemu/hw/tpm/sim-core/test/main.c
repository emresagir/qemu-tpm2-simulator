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

    build_getrandom_cmd(cmd_buf, &cmd_len, 16);

    int rc = tpm_sim_execute(&ctx, cmd_buf, cmd_len, &resp_buf, &resp_len);

    printf("tpm_sim_execute returned: %d\n", rc);
    printf("Response length: %zu\n", resp_len);
    if (resp_buf && resp_len > 0) {
        printf("Response bytes: ");
        for (size_t i = 0; i < resp_len; ++i) {
            printf("%02X ", resp_buf[i]);
        }
        printf("\n");
        free(resp_buf);
    } else {
        printf("No response buffer.\n");
    }

    return 0;
}