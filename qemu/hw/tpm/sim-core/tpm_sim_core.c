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

TPM_RC tpm_sim_execute(tpm_sim_ctx *ctx,
                    const uint8_t *cmd_buf, size_t cmd_len,
                    uint8_t **resp_buf, size_t *resp_len) {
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
            default: // return TPM_RC_COMMAND_CODE if command is not implemented
                printf("Command not implemented!");
                result = TPM_RC_COMMAND_CODE;
                break;
        }
    }

    response_header header = build_response_header(&command, (TPM_RC) result);
    memcpy(*resp_buf, &header, sizeof(response_header)); // write response header

    return result;
}

// Header Parser,
TPM_RC parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command) {

    if (cmd_len < TPM_HEADER_SIZE) {
        return TPM_RC_COMMAND_SIZE;
    }

    // TODO: I: we really need to implement (un)marshalling helper functions :/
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

response_header build_response_header(command *command, TPM_RC result) {
    /* All info from Section 6.6 of Part 2
    Response = Tag + ResponseSize + ResponseCode */
    response_header response_header;
    response_header.response_size = TPM_RESPONSE_HEADER_SIZE; // Tag(2) + ResponseSize(4) + ResponseCode(4) = 10 bytes

    if (result == TPM_RC_SUCCESS) {
        response_header.tag = command->tag;
        /* TODO: implement the rest of the response size calculation based on handles, parameters, and sessions
        response_header.response_size += command->handle_num*sizeof(TPM_HANDLE);
        response_header.response_size += command->parameter_size;
        response_header.response_size += (command->tag == TPM_ST_SESSIONS) ? command->auth_size + sizeof(uint32_t) : 0; */
        response_header.response_code = TPM_RC_SUCCESS; // When a command succeeds, the TPM shall return TPM_RC_SUCCESS (0 0016) and will update any authorization-session nonce associated with the command.
    }
    else {
        response_header.tag = TPM_ST_NO_SESSIONS; // When a command fails to complete for any reason, the TPM shall return a TPM_ST (UINT16) with a value of TPM_TAG_RSP_COMMAND or TPM_ST_NO_SESSIONS
        response_header.response_code = result;
    }

    return response_header;
}

/*
size_t build_response_body(command *command, TPM_RC result, uint8_t **response_buffer) {
    if (result != TPM_RC_SUCCESS) {
        // no body for error responses
        return 0;
    }


}
*/