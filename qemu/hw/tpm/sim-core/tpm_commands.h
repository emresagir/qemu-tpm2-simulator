#ifndef TPM_COMMANDS_H
#define TPM_COMMANDS_H

#include "tpm_definitions.h"
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include "qemu/osdep.h"
#include "hw/tpm/sim-core/tpm_sim.h" 
#include "hw/tpm/sim-core/tpm_definitions.h"

typedef struct tpm_sim_ctx tpm_sim_ctx;

typedef struct command {
    TPMI_ST_COMMAND_TAG tag;
    uint32_t commandSize;
    TPM_CC  commandCode;
    uint8_t* commandData;

    uint32_t handleNum;;
    TPM_HANDLE handles[TPM_HANDLE_MAX];
    // E: There is this one on the libtpm which I dont see it in the document
    // UINT32     sessionNum;               // the number of sessions found
} command;

typedef struct command_descriptor {
    uint8_t handle_num;
    // uint8_t in_param_num;
    // uint8_t out_param_num;
} command_descriptor;

extern command_descriptor command_descriptors[TPM_NUMBER_OF_CC];

// TPM2_* command handlers
TPM_RC tpm_cc_getrandom(command *command, uint8_t **resp_buf, size_t *resp_len);


TPM_RC tpm_cc_startup (tpm_sim_ctx *ctx, command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_shutdown (tpm_sim_ctx *ctx, command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_createprimary (tpm_sim_ctx *ctx, command *command, uint8_t **resp_buf, size_t *resp_len);

// TPM2_* backend functions; TODO: maybe move to another file
int crypto_getrandom(uint16_t bytes_requested, uint8_t *out, uint16_t *out_actual);

#endif /* TPM_COMMANDS_H */