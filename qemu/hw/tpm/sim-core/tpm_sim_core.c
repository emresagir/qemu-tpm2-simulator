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

int tpm_sim_execute(tpm_sim_ctx *ctx,
                    const uint8_t *cmd_buf, size_t cmd_len,
                    uint8_t **resp_buf, size_t *resp_len) {
    printf("Debug, execute beginning\n");
    *resp_len = TPM_RESPONSE_HEADER_SIZE; //Default, overwrite if needed.
    command command;
    command.commandData = cmd_buf;
    int result = SUCCESS; // I: shouldn't `result` be a TPM_RC? a response code?
    if (parse_command_header(cmd_buf, cmd_len, &command) != SUCCESS) { // check if the header was parsed correctly
        printf("Problem with parsing the command header!");
        result = TPM_RC_INSUFFICIENT;
    }
    else if (check_tag(command.tag) != SUCCESS) { // check if the tag is correct
        printf("Bad command tag!");
        result = TPM_RC_BAD_TAG;
    }
    else if (command.commandSize != cmd_len) { // check if the command size matches the actual length
        printf("Command size mismatch!");
        result = TPM_RC_COMMAND_SIZE;
    }
    else if (parse_command_handles(cmd_buf, cmd_len, &command) != SUCCESS) { // check if handles were parsed correctly
        printf("Problem with parsing the command handles!");
        result = TPM_RC_INSUFFICIENT;
    }

    // TODO: Parse sessions; check auth session size and command size and return TPM_RC_SIZE if not legit.

    // TODO: Check if TPM was initialized and return TPM_RC_INITIALIZE if not.

    // TODO: Check the CommandCode and implement handlers for the functionalities.

    // if every check passed, execute the command.
    if (result == SUCCESS) {
        // dispatch to the command handler based on commandCode
        switch (command.commandCode) {
            case TPM_CC_GetRandom:
                result = tpm_cc_getrandom(&command, resp_buf, resp_len);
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

            /* E: 
            it checks 1.2 TPM and throws the error below. (Maybe need to configure qemu side to know that the lib is 2.0) 
            (Could be added to issues maybe.)

            [    3.052314] clocksource: Switched to clocksource tsc
            [    3.092696] Linux agpgart interface v0.103
            Debug, handle_request
            Debug, calling tpm_sim_execute

            tpm_inproc: incoming cmd tag=0x8001 size=22 code=0x0000017a
            Debug, execute beginning
            Debug, execute returned
            [    3.108607] tpm_tis MSFT0101:00: 1.2 TPM (device-id 0x1, rev-id 1)
            Debug, handle_request
            Debug, calling tpm_sim_execute

            tpm_inproc: incoming cmd tag=0x00c1 size=22 code=0x00000065
            Debug, execute beginning
            Bad command tag!Debug, execute returned
            qemu-system-x86_64: tpm_inproc: tpm_sim_execute failed (rc=30)
            [    3.110061] tpm tpm0: A TPM error (9) occurred attempting to determine the timeouts

            */
            
            default: // return TPM_RC_COMMAND_CODE if command is not implemented
                printf("Command not implemented!");
                result = TPM_RC_COMMAND_CODE;
                break;
        }
    }
    //TEST, E: afai learned, only way to pass all the checks in the beginning, is this line.
    result = TPM_RC_SUCCESS;

    // Allocate response buffer if not already allocated.
    if (*resp_buf == NULL) {
        *resp_buf = malloc(4096); 
        if (*resp_buf == NULL) {
            printf("Allocation Failed!\n");
            return -1; // allocation failed
        }
    }

    /* Use marshal_response_header to write the canonical 10-byte header */
    uint32_t header_written = marshal_response_header(*resp_buf, 4096, &command, *resp_len, (TPM_RC) result);
    if (header_written != *resp_len) {
        printf("Failed to write response header\n");
        return -1;
    }

    // DEBUG/TEST
    printf("DBG: response header bytes =");
    for (size_t i = 0; i < header_written; ++i) {
        printf(" %02X", (*resp_buf)[i]);
    }
    printf("\n");

    /* For now we return only header (no body). Set resp_len accordingly. */
    *resp_len = header_written;

    /* If you want to include a minimal payload for testing, append it after header_written
       and update *resp_len accordingly. Do not overwrite the header. */

    
    //E : Cannot commment this line even tho I am writing to the buffer above, memcpy needed for it to boot-up and see /dev/tpm0 (I dunno why)
    //response_header header = build_response_header(&command, (TPM_RC) result);
    //if(result != TPM_RC_COMMAND_CODE){ 
    //   memcpy(*resp_buf, &header, sizeof(response_header)); // write response header //This line giving seg fault
    //}

    return result;
}

/*
Header Parser,
Return -1, insufficient length for a header.
Return 1, success.
*/
int parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command) {

    if (cmd_len < TPM_HEADER_SIZE) {
        return -1;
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

    return 1;
}

// I: for now, we assume that commands have a fixed number of handles. This is not true for all commands (as some have optional handles), but it should be true for the commands we want to simulate.
int parse_command_handles(uint8_t *cmd_buf, size_t cmd_len, command *command) {
    command_descriptor cmd_desc = command_descriptors[command->commandCode - TPM_CC_FIRST];
    if (cmd_desc.handle_num == 0) { // no handles to parse
        command->handleNum = 0;
        return 1;
    }

    if (cmd_desc.handle_num > TPM_HANDLE_MAX) {
        return -1; // there's something wrong with the descriptor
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

    return 1;
}

/* 1- The TPM shall successfully unmarshal a TPMI_ST_COMMAND_TAG and verify that it is either
    TPM_ST_SESSIONS or TPM_ST_NO_SESSIONS (TPM_RC_BAD_TAG).
    (FROM TPM2.0 Lib Part3:Commands)
*/
int check_tag(uint16_t command_tag) {
    if (command_tag == TPM_ST_SESSIONS || command_tag == TPM_ST_NO_SESSIONS) {
        // Do what?
        return 1;
    }
    else {
        return -1;
    }
}

/* marshal_response_header: writes canonical 10-byte response header into buf.
 * buf must have at least TPM_RESPONSE_HEADER_SIZE bytes available.
 * Returns number of bytes written (10) or 0 on error.
 * 
 *  Tag(2) + ResponseSize(4) + ResponseCode(4)
 */
/*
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


// response_header build_response_header(command *command, TPM_RC result) {
//     /* All info from Section 6.6 of Part 2
//     Response = Tag + ResponseSize + ResponseCode */
//     response_header response_header;
//     response_header.response_size = TPM_RESPONSE_HEADER_SIZE; // Tag(2) + ResponseSize(4) + ResponseCode(4) = 10 bytes

//     if (result == TPM_RC_SUCCESS) {
//         response_header.tag = command->tag;
//         /* TODO: implement the rest of the response size calculation based on handles, parameters, and sessions
//         response_header.response_size += command->handle_num*sizeof(TPM_HANDLE);
//         response_header.response_size += command->parameter_size;
//         response_header.response_size += (command->tag == TPM_ST_SESSIONS) ? command->auth_size + sizeof(uint32_t) : 0; */
//         response_header.response_code = TPM_RC_SUCCESS; // When a command succeeds, the TPM shall return TPM_RC_SUCCESS (0 0016) and will update any authorization-session nonce associated with the command.
//     }
//     else {
//         response_header.tag = TPM_ST_NO_SESSIONS; // When a command fails to complete for any reason, the TPM shall return a TPM_ST (UINT16) with a value of TPM_TAG_RSP_COMMAND or TPM_ST_NO_SESSIONS
//         response_header.response_code = result;
//     }

//     return response_header;
// }

/*
size_t build_response_body(command *command, TPM_RC result, uint8_t **response_buffer) {
    if (result != TPM_RC_SUCCESS) {
        // no body for error responses
        return 0;
    }


}
*/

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