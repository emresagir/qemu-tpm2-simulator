#ifndef TPM_COMMANDS_H
#define TPM_COMMANDS_H

#include "tpm_definitions.h"
#include <stdlib.h>
#include <stdint.h>

#define DEBUG 0

extern OBJECT objects[256];
extern size_t num_objects;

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

//For properties of getCapability.
typedef struct tagged_prop {
    uint32_t prop_ID;
    uint32_t value;
} tagged_prop;

extern command_descriptor command_descriptors[TPM_NUMBER_OF_CC];

// TPM2_* command handlers
TPM_RC tpm_cc_startup(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_getcapability(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_getrandom(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_startauthsession(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_createprimary(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_create(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_contextsave(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_contextload(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_load(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_readpublic(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_encryptdecrypt(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_flushcontext(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_pcr_read(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_policyrestart(command *command, uint8_t **resp_buf, size_t *resp_len);
TPM_RC tpm_cc_shutdown(command *command, uint8_t **resp_buf, size_t *resp_len);

// TPM2_* backend functions; TODO: maybe move to another file
TPM_RC crypto_get_random_bytes(uint16_t bytes_requested, uint8_t *out, uint16_t *out_actual);
TPM_RC crypto_create_symmetric_object(OBJECT *object);
TPM_RC crypto_generate_symmetric_key(TPMT_PUBLIC *public_area, TPMT_SENSITIVE *sensitive);
TPM_RC crypto_compute_symmetric_unique(TPMT_PUBLIC *public_area, TPMT_SENSITIVE *sensitive, TPMU_PUBLIC_ID *unique);
TPM_RC crypto_compute_symmetric_unique_sha256(TPMT_SENSITIVE *sensitive, uint8_t *output, uint16_t *output_size);

// Helpers
uint16_t read_be16(const uint8_t *p);
uint32_t read_be32(const uint8_t *p);
void write_be16(uint8_t *p, uint16_t v);
void write_be32(uint8_t *p, uint32_t v);

OBJECT* allocate_object(TPM_HANDLE *object_handle);

#endif /* TPM_COMMANDS_H */