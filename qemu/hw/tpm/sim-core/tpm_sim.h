#ifndef TPM_SIM_H
#define TPM_SIM_H

#include "tpm_definitions.h"
#include "tpm_commands.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct tpm_sim_ctx {
        char *storage_dir;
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
int parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command);
int parse_command_handles(uint8_t *cmd_buf, size_t cmd_len, command *command);
int check_tag(uint16_t command_tag);
response_header build_response_header(command *command, TPM_RC result);
// size_t build_response_body(command *command, TPM_RC result, uint8_t **response_buffer);
uint32_t marshal_response_header(uint8_t *buf, size_t buf_len, command *command, size_t resp_len, TPM_RC result);

TPM_RC parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command);
TPM_RC parse_command_handles(uint8_t *cmd_buf, size_t cmd_len, command *command);
TPM_RC check_tag(uint16_t command_tag);
TPM_RC build_response_header(command *command, response_header *header, TPM_RC rc_input);

#endif /* TPM_SIM_H */
