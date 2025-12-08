#ifndef TPM_SIM_H
#define TPM_SIM_H

#include "qemu/osdep.h"
#include "hw/tpm/sim-core/tpm_definitions.h"
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <openssl/evp.h>
#include <stdbool.h>

typedef struct tpm_sim_key {
    bool                in_use;
    TPM_HANDLE          handle;
    TPMI_RH_HIERARCHY   hierarchy;

    bool                persistent;
    EVP_PKEY            *pkey; // OpenSSL key structure RSA key FOR NOW   
} tpm_sim_key;

typedef struct tpm_sim_ctx tpm_sim_ctx;
typedef struct tpm_sim_key tpm_sim_key;


typedef struct tpm_sim_ctx {
    char                *storage_dir;

    bool                initialized;
    tpm_sim_key         keys[TPM_SIM_MAX_KEYS];
    TPM_HANDLE          next_handle;

    //defining startup_type
    uint16_t             startup_type;
} tpm_sim_ctx;

typedef struct response_header {
    TPMI_ST_COMMAND_TAG tag;
    uint32_t response_size;
    TPM_RC response_code;
} response_header;



/* Create/destroy simulator context */
tpm_sim_ctx *tpm_sim_create(const char *storage_dir);
void tpm_sim_destroy(tpm_sim_ctx *ctx);

/* Feed a full command buffer (complete TPM command) -> returns allocated resp buffer */
TPM_RC tpm_sim_execute(tpm_sim_ctx *ctx,
                    const uint8_t *cmd_buf, size_t cmd_len,
                    uint8_t **resp_buf, size_t *resp_len);
TPM_RC parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command);
TPM_RC parse_command_handles(uint8_t *cmd_buf, size_t cmd_len, command *command);
TPM_RC check_tag(uint16_t command_tag);
TPM_RC build_response_header(uint16_t tag, TPM_RC responseCode, uint8_t **resp_buf, size_t *resp_len);
// size_t build_response_body(command *command, TPM_RC result, uint8_t **response_buffer);
uint32_t marshal_response_header(uint8_t *buf, size_t buf_len, command *command, size_t resp_len, TPM_RC result);

TPM_RC sim_generate_primary_rsa(tpm_sim_ctx *ctx, TPMI_RH_HIERARCHY hierarchy, tpm_sim_key **out_key);

#endif /* TPM_SIM_H */
