#ifndef TPM_COMMANDS_H
#define TPM_COMMANDS_H

#include "tpm_definitions.h"
#include <stdlib.h>
#include <stdint.h>

typedef struct command {
    TPMI_ST_COMMAND_TAG tag;
    uint32_t commandSize;
    TPM_CC  commandCode;

    TPM_HANDLE handles[TPM_HANDLE_MAX];
    // E: There is this one on the libtpm which I dont see it in the document
    // UINT32     sessionNum;               // the number of sessions found

    uint32_t cmdDataSize;
    uint8_t* cmdData;
} command;

// TPM2_* command handlers
TPM_RC tpm_cc_getrandom(command *command, uint8_t **resp_buf, size_t *resp_len);

// TPM2_* backend functions; TODO: maybe move to another file
int crypto_getrandom(uint16_t bytes_requested, uint8_t *out, uint16_t *out_actual);

#endif /* TPM_COMMANDS_H */