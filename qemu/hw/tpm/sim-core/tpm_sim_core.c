#include "tpm_sim.h"
#include "tpm_definitions.h"
#include "tpm_commands.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/*
5.2 Command Header Validation
    1- The TPM shall successfully unmarshal a TPMI_ST_COMMAND_TAG and verify that it is either
    TPM_ST_SESSIONS or TPM_ST_NO_SESSIONS (TPM_RC_BAD_TAG).

    (E: Done, but need to detail it.)

    2- The TPM shall successfully unmarshal a UINT32 as the commandSize. If the TPM has an interface
    buffer that is loaded by some hardware process, the number of octets in the input buffer for the
    command reported by the hardware process shall exactly match the value in commandSize
    (TPM_RC_COMMAND_SIZE).

    (E: Done)

    3- The TPM shall successfully unmarshal a TPM_CC and verify that the command is implemented
    (TPM_RC_COMMAND_CODE).

    (E: Need to implement this later)

(FROM TPM2.0 Lib Part3:Commands)

TODO: 5.3-5.7 all needs to be analyzed and implemented if needed.
*/

OBJECT objects[256];
size_t num_objects = 0;

TPM_RC tpm_sim_execute(tpm_sim_ctx *ctx,
                    const uint8_t *cmd_buf, size_t cmd_len,
                    uint8_t **resp_buf, size_t *resp_len) {
    *resp_len = TPM_RESPONSE_HEADER_SIZE; //Default, overwrite if needed.
    command command;
    command.commandData = cmd_buf;
    TPM_RC result = TPM_RC_SUCCESS;
    if (parse_command_header(cmd_buf, cmd_len, &command) != TPM_RC_SUCCESS) { // check if the header was parsed correctly
        printf("Problem with parsing the command header!");
        result = TPM_RC_INSUFFICIENT;
    }
    else if (check_tag(command.tag) != TPM_RC_SUCCESS) { // check if the tag is correct
        printf("Bad command tag!");
        result = TPM_RC_BAD_TAG;
    }
    else if (command.commandSize != cmd_len) { // check if the command size matches the actual length
        printf("Command size mismatch!");
        result = TPM_RC_COMMAND_SIZE;
    }
    else if (parse_command_handles(cmd_buf, cmd_len, &command) != TPM_RC_SUCCESS) { // check if handles were parsed correctly
        printf("Problem with parsing the command handles!");
        result = TPM_RC_INSUFFICIENT;
    }

    // TODO: Parse sessions; check auth session size and command size and return TPM_RC_SIZE if not legit.

    // TODO: Check if TPM was initialized and return TPM_RC_INITIALIZE if not.

    // TODO: Check the CommandCode and implement handlers for the functionalities.

    // if every check passed, execute the command.
    if (result == TPM_RC_SUCCESS) {
        // dispatch to the command handler based on commandCode
        switch (command.commandCode) {
            case TPM_CC_GetRandom:
                result = tpm_cc_getrandom(&command, resp_buf, resp_len);
                break;
            case TPM_CC_CreatePrimary:
                result = tpm_cc_createprimary(&command, resp_buf, resp_len);
                break;
            //These four added for passing the boot sequence (self-test)
            case TPM_CC_SelfTest:
                // Section 10.2 TPM2_SelfTest from Part3
                // If fullTest is NO, and all functions have been tested, the TPM shall return TPM_RC_SUCCESS.
                result = TPM_RC_SUCCESS;
                break;
            case TPM_CC_GetCapability:
                result = tpm_cc_getcapability(&command, resp_buf, resp_len);
                break;
            case TPM_CC_HierarchyControl:
                result = TPM_RC_SUCCESS;
                break;
            case TPM_CC_StirRandom:
                result = TPM_RC_SUCCESS;
                break;
            case TPM_CC_HierarchyChangeAuth:
                result = TPM_RC_SUCCESS;
                break;
            case TPM_CC_StartAuthSession:
                result = tpm_cc_startauthsession(&command, resp_buf, resp_len);
                break;

            default: // return TPM_RC_COMMAND_CODE if command is not implemented
                printf("Command not implemented!");
                result = TPM_RC_COMMAND_CODE;
                break;
        }
    }

    // Allocate response buffer if not already allocated.
    if (*resp_buf == NULL) {
        *resp_buf = malloc(4096);
        if (*resp_buf == NULL) {
            printf("Allocation Failed!\n");
            return -1; // allocation failed
        }
    }

    /* Use marshal_response_header to write the canonical 10-byte header */
    uint32_t response_length_returned = marshal_response_header(*resp_buf, 4096, &command, *resp_len, (TPM_RC) result);
    if (response_length_returned != *resp_len) {
        printf("Failed to write response header\n");
        return -1;
    }
    *resp_len = response_length_returned;

    #if  DEBUG == 1
    printf("DBG: response header bytes =");
    for (size_t i = 0; i < response_length_returned; ++i) {
        printf(" %02X", (*resp_buf)[i]);
    }
    printf("\n");
    #endif

    return result;
}

// Header Parser,
TPM_RC parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command) {

    if (cmd_len < TPM_HEADER_SIZE) {
        return TPM_RC_COMMAND_SIZE;
    }

    // TODO: I: we really need to implement (un)marshalling helper functions :/
    // NEWTODO: E: Helper funcs added. Need to change this part and test it.
    // 2 bytes are tag.
    command->tag = (uint16_t) cmd_buf[0] << 8
                | (uint16_t) cmd_buf[1];

    // 4 bytes are commandSize
    command->commandSize = (uint32_t) cmd_buf[2] << 24
                        | (uint32_t) cmd_buf[3] << 16
                        | (uint32_t) cmd_buf[4] << 8
                        | (uint32_t) cmd_buf[5];

    // 4 bytes are commandCode
    command->commandCode = (uint32_t) cmd_buf[6] << 24
                        | (uint32_t) cmd_buf[7] << 16
                        | (uint32_t) cmd_buf[8] << 8
                        | (uint32_t) cmd_buf[9];

    return TPM_RC_SUCCESS;
}

// I: for now, we assume that commands have a fixed number of handles. This is not true for all commands (as some have optional handles), but it should be true for the commands we want to simulate.
TPM_RC parse_command_handles(uint8_t *cmd_buf, size_t cmd_len, command *command) {
    command_descriptor cmd_desc = command_descriptors[command->commandCode - TPM_CC_FIRST];
    if (cmd_desc.handle_num == 0) { // no handles to parse
        command->handleNum = 0;
        return TPM_RC_SUCCESS;
    }

    if (cmd_desc.handle_num > TPM_HANDLE_MAX) {
        return TPM_RC_SIZE; // there's something wrong with the descriptor
    }

    size_t idx = TPM_HEADER_SIZE;
    for (command->handleNum = 0; command->handleNum < cmd_desc.handle_num; command->handleNum++) {
        TPM_HANDLE handle = (uint32_t) cmd_buf[idx] << 24
                          | (uint32_t) cmd_buf[idx + 1] << 16
                          | (uint32_t) cmd_buf[idx + 2] << 8
                          | (uint32_t) cmd_buf[idx + 3];
        command->handles[command->handleNum] = handle;
        idx += 4;
    }

    return TPM_RC_SUCCESS;
}

/* 1- The TPM shall successfully unmarshal a TPMI_ST_COMMAND_TAG and verify that it is either
    TPM_ST_SESSIONS or TPM_ST_NO_SESSIONS (TPM_RC_BAD_TAG).
    (FROM TPM2.0 Lib Part3:Commands)
*/
TPM_RC check_tag(uint16_t command_tag) {
    if (command_tag == TPM_ST_SESSIONS || command_tag == TPM_ST_NO_SESSIONS) {
        // Do what?
        return TPM_RC_SUCCESS;
    }
    else {
        return TPM_RC_SIZE;
    }
}

/*
marshal_response_header: writes canonical 10-byte response header into buf.
Returns number of bytes written or error 0.

 Structure :
 Tag(2) + ResponseSize(4) + ResponseCode(4)

When command produces a body, compute response_size = 10 + body_len + (auth area if sessions),
call this function after you set response_size, or modify it to accept response_size as argument.
*/
uint32_t marshal_response_header(uint8_t *buf, size_t buf_len, command *command, size_t resp_len, TPM_RC result)
{
    if (buf_len < TPM_RESPONSE_HEADER_SIZE && buf_len < resp_len){
        printf("buf_length is not enough \n");
        return 0;
    }
    if(resp_len == 0){
        resp_len = TPM_RESPONSE_HEADER_SIZE;
    }

    uint16_t out_tag;
    uint32_t response_size = (uint32_t) resp_len;
    uint32_t response_code = (uint32_t) result;

    if (result == TPM_RC_SUCCESS) {
        out_tag = command->tag; /* preserve command tag for success */
    } else {
        out_tag = TPM_ST_NO_SESSIONS; /* spec: error responses use NO_SESSIONS tag */
    }

    write_be16(buf + 0, out_tag);
    write_be32(buf + 2, response_size);
    write_be32(buf + 6, response_code);

    return response_size;
}


//allocating memory for storing context(state), keys, storage dir etc.
//being called by tpm_inproc backend. (backend/tpm/tpm_inproc)
tpm_sim_ctx *tpm_sim_create(const char *storage_dir)
{
    tpm_sim_ctx *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;
    if (storage_dir) {
        ctx->storage_dir = strdup(storage_dir);
        if (!ctx->storage_dir) {
            free(ctx);
            return NULL;
        }
    } else {
        ctx->storage_dir = NULL;
    }

    return ctx;
}

void tpm_sim_destroy(tpm_sim_ctx *ctx)
{
    if (!ctx) return;
    if (ctx->storage_dir) free(ctx->storage_dir);
    /* wipe/zero any sensitive data when you later add it */
    free(ctx);
}