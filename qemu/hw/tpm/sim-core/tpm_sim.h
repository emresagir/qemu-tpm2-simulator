#ifndef TPM_SIM_H
#define TPM_SIM_H

#include <stdint.h>
#include <stdlib.h>

typedef struct tpm_sim_ctx tpm_sim_ctx;

/* Create/destroy simulator context */
tpm_sim_ctx *tpm_sim_create(const char *storage_dir);
void tpm_sim_destroy(tpm_sim_ctx *ctx);

/* Feed a full command buffer (complete TPM command) -> returns allocated resp buffer */
int tpm_sim_execute(tpm_sim_ctx *ctx,
                    const uint8_t *cmd_buf, size_t cmd_len,
                    uint8_t **resp_buf, size_t *resp_len);
int parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command);

TPM_RC tpm_cc_getrandom(tpm_sim_ctx *ctx, command *command, uint8_t **resp_buf, size_t *resp_len);
int crypto_getrandom(uint16_t bytes_requested, uint8_t *out, uint16_t *out_actual);

typedef uint16_t TPMI_ST_COMMAND_TAG;
typedef uint32_t TPM_CC;
typedef uint32_t TPM_RC;

// From Table 34 and 35 of Part 2.
typedef uint32_t TPM_HANDLE;

typedef struct response_header {
    TPMI_ST_COMMAND_TAG tag;
    uint32_t response_size;
    TPM_RC response_code;
} response_header;

#define TPM_RESPONSE_HEADER_SIZE (sizeof(TPMI_ST_COMMAND_TAG) + sizeof(uint32_t) + sizeof(TPM_RC))

// From Table 23 of Part 2.
#define TPM_ST_NO_SESSIONS  (TPMI_ST_COMMAND_TAG) 0x8001
#define TPM_ST_SESSIONS     (TPMI_ST_COMMAND_TAG) 0x8002

// From Table 20 of Part 2.
#define TPM_RC_SUCCESS      (TPM_RC) 0x000
#define TPM_RC_BAD_TAG      (TPM_RC) 0x01E
#define RC_VER1             (TPM_RC) 0x100
#define TPM_RC_FAILURE      (TPM_RC) (RC_VER1 + 0x001)
#define TPM_RC_COMMAND_SIZE (TPM_RC) (RC_VER1 + 0x042)
#define TPM_RC_COMMAND_CODE (TPM_RC) (RC_VER1 + 0x043)
#define RC_FMT1             (TPM_RC) (0x080)
#define TPM_RC_INSUFFICIENT (TPM_RC) (RC_FMT1 + 0x01A)

// TODO: declare the TPM_CCs  things. (MAybe another header file.)
// From table 14 of Part 2.
#define TPM_CC_GetRandom    (TPM_CC) 0x0000017B

#define TPM_PT_MAX_DIGEST 64

#define SUCCESS 1

// From Section 16.3 of Part 1.
#define TPM_HANDLE_MAX 7 //But currently there is no command uses more than three.

// From Table 14 of Part 1.
#define TPM_HEADER_SIZE 10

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

#endif /* TPM_SIM_H */
