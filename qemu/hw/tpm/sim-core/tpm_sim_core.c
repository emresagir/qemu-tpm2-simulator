#include "tpm_sim.h"
#include <openssl/rand.h>
#include <openssl/crypto.h>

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
    command command;
    int result = SUCCESS; // I: shouldn't `result` be a TPM_RC? a response code?
    if (parse_command_header(&cmd_buf, cmd_len, &command) != SUCCESS) { // check if the header is parsed correctly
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

    // TODO: Check if TPM was initialized and return TPM_RC_INITIALIZE if not.

    // TODO: Check auth session size and command size and return TPM_RC_SIZE if not legit.

    // TODO: Check the CommandCode and implement handlers for the functionalities.

    // TODO: Handles and Parameters.

    // TODO: If every check passed, execute the command.
    if (result == SUCCESS) {
        // dispatch to the command handler based on commandCode
        switch (command.commandCode) {
            case TPM_CC_GetRandom:
                result = tpm_cc_get_random(ctx, &command, resp_buf, resp_len);
                break;
            default: // return TPM_RC_COMMAND_CODE if command is not implemented
                printf("Command not implemented!");
                result = TPM_RC_COMMAND_CODE;
                break;
        }
    }

    response_header header = build_response_header(&command, (TPM_RC) result);
    // build_response_body(...);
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

static void secure_zero(void *p, size_t n) {
    if (p && n) OPENSSL_cleanse(p, n);
}

// using OpenSSL's RAND_bytes to generate random bytes. Should be cryptographically secure, however I don't expect it to fulfill all technical TPM requirements. This core now must be linked with OpenSSL during compilation.
int crypto_getrandom(uint16_t bytes_requested, uint8_t *out, uint16_t *bytes_generated) {
    if (!out || !bytes_generated) {
        return 1;
    }

    if (bytes_requested == 0) {
        *bytes_generated = 0;
        return 0;
    }

    uint16_t num_bytes = bytes_requested;
    if (num_bytes > TPM_PT_MAX_DIGEST) {
        num_bytes = TPM_PT_MAX_DIGEST;
    }

    if (RAND_bytes(out, (int) num_bytes) != 1) {
        secure_zero(out, num_bytes);
        *bytes_generated = 0;
        return 1;
    }

    *bytes_generated = num_bytes;
    return 0;
}

// TODO: return more specific error codes
/* I: we can also implement a more generic tpm_cc function that correctly unmarshals the input parameters (as well as marshals the response parameters) based on the command code. We can use a table indexed by command code for that. The pattern can be used to call the correct handler function (crypto_getrandom in this case) in a generic way. But we can do that later when refactoring everything. */
TPM_RC tpm_cc_getrandom(tpm_sim_ctx *ctx, command *command, uint8_t **resp_buf, size_t *resp_len) {
    if (command->cmdDataSize < 2) { // input should be a uint16_t indicating the requested number of bytes
        return TPM_RC_FAILURE;
    }

    // unmarshal the requested number of bytes
    uint16_t bytes_requested = (uint16_t) command->cmdData[0] << 8
                            | (uint16_t) command->cmdData[1];

    size_t response_size = TPM_RESPONSE_HEADER_SIZE + 2 + TPM_PT_MAX_DIGEST; // header + size(2) + random bytes(max)
    uint8_t *response_buffer = (uint8_t*) malloc(response_size);
    if (!response_buffer) {
        return TPM_RC_FAILURE;
    }

    response_buffer += TPM_RESPONSE_HEADER_SIZE; // skip response header; it will be filled later

    // generate random bytes and fill the response buffer
    uint16_t bytes_generated = 0;
    if (crypto_getrandom(bytes_requested, response_buffer + 2, &bytes_generated) != 0) {
        free(response_buffer);
        return TPM_RC_FAILURE;
    }

    // marshal the size of generated bytes
    response_buffer[0] = (bytes_generated >> 8) & 0xFF;
    response_buffer[1] = bytes_generated & 0xFF;

    *resp_buf = response_buffer;
    *resp_len = TPM_RESPONSE_HEADER_SIZE + 2 + bytes_generated;

    return TPM_RC_SUCCESS;
}