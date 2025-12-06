#include "tpm_sim.h"
#include "tpm_definitions.h"
#include "tpm_commands.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <openssl/rsa.h> //no need 
#include <openssl/pem.h> //no need
#include <openssl/bn.h> //no need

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
    command command = {0};
    command.commandData = (uint8_t *) cmd_buf;

    TPM_RC result = TPM_RC_SUCCESS; // S: result turned to TPM_RC from int
    if (parse_command_header((uint8_t *)cmd_buf, cmd_len, &command) != SUCCESS) { // check if the header was parsed correctly
        printf("Problem with parsing the command header!");
        result = TPM_RC_INSUFFICIENT;
        goto build_error;
    }
    if (check_tag(command.tag) != SUCCESS) { // check if the tag is correct
        printf("Bad command tag!");
        result = TPM_RC_BAD_TAG;
        goto build_error;
    }
    if (command.commandSize != cmd_len) { // check if the command size matches the actual length
        printf("Command size mismatch!");
        result = TPM_RC_COMMAND_SIZE;
        goto build_error;
    }
    if (parse_command_handles((uint8_t *)cmd_buf, cmd_len, &command) != SUCCESS) { // check if handles were parsed correctly
        printf("Problem with parsing the command handles!");
        result = TPM_RC_INSUFFICIENT;
        goto build_error;
    }

    // TODO: Parse sessions; check auth session size and command size and return TPM_RC_SIZE if not legit.

    // TODO: Check if TPM was initialized and return TPM_RC_INITIALIZE if not.

    // TODO: Check the CommandCode and implement handlers for the functionalities.

    // if every check passed, execute the command.

    *resp_buf = NULL; // initialize response buffer to NULL
    *resp_len = 0;    // initialize response length to 0

    switch (command.commandCode) {
        case TPM_CC_GetRandom:
            result = tpm_cc_getrandom(&command, resp_buf, resp_len);
            break;
        case TPM_CC_Startup:
            result = tpm_cc_startup(ctx, &command, resp_buf, resp_len); //S: added for passing boot-up sequence
            break;
        case TPM_CC_CreatePrimary:
            result = tpm_cc_createprimary(&command, resp_buf, resp_len); //S: added for testing createprimary command
            break;
        case TPM_CC_Shutdown:
            result = tpm_cc_shutdown(ctx, &command, resp_buf, resp_len); //S: added for passing boot-up sequence
            break;
        //These four added for passing the boot sequence (self-test)
        case TPM_CC_SelfTest:
            result = TPM_RC_SUCCESS;
            break;
        case TPM_CC_GetCapability:
            result = TPM_RC_SUCCESS;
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
    

    build_error:
        if(result != TPM_RC_SUCCESS){ //S: for now, for errors, return just 10 bytre header
            printf("Building error response, code: 0x%X\n", result);
            if (!resp_buf) {
                *resp_buf = malloc(TPM_RESPONSE_HEADER_SIZE); 
                if (!*resp_buf) return -1;
            }
            *resp_len = TPM_RESPONSE_HEADER_SIZE;
            
            response_header header = build_response_header(&command, (TPM_RC) result);
            memcpy(*resp_buf, &header, sizeof(response_header)); // write response header
        }
        else {
            printf("Debug, execute returned\n");
            if (!*resp_buf) {
                *resp_buf = malloc(TPM_RESPONSE_HEADER_SIZE); 
                if (!*resp_buf) return -1;
                *resp_len = TPM_RESPONSE_HEADER_SIZE;
            }

            response_header header = build_response_header(&command, (TPM_RC) result);
            memcpy(*resp_buf, &header, sizeof(response_header)); // write response header

        }
    


    /*    //TEST, E: afai learned, only way to pass all the checks in the beginning, is this line.
    result = TPM_RC_SUCCESS;

    // Allocate response buffer if not already allocated.
    if (*resp_buf == NULL) {
        *resp_buf = malloc(4096); 
        if (*resp_buf == NULL) {
            printf("Allocation Failed!\n");
            return -1; // allocation failed
        }
    }
    //temp solution directly writing into the buffer.
    if (result == TPM_RC_SUCCESS) {
        *resp_len = 10;
        (*resp_buf)[0] = (command.tag >> 8) & 0xFF;
        (*resp_buf)[1] = command.tag & 0xFF;
        (*resp_buf)[2] = 0x00; (*resp_buf)[3] = 0x00; 
        (*resp_buf)[4] = 0x00; (*resp_buf)[5] = 0x0A; // size = 10
        (*resp_buf)[6] = 0x00; (*resp_buf)[7] = 0x00; 
        (*resp_buf)[8] = 0x00; (*resp_buf)[9] = 0x00; // SUCCESS
    } else {
        *resp_len = 10;
        (*resp_buf)[0] = 0x80; (*resp_buf)[1] = 0x01; // NO_SESSIONS
        (*resp_buf)[2] = 0x00; (*resp_buf)[3] = 0x00;
        (*resp_buf)[4] = 0x00; (*resp_buf)[5] = 0x0A; // size = 10
        (*resp_buf)[6] = (result >> 24) & 0xFF;
        (*resp_buf)[7] = (result >> 16) & 0xFF;
        (*resp_buf)[8] = (result >> 8) & 0xFF;
        (*resp_buf)[9] = result & 0xFF;
    }
    
    //E : Cannot commment this line even tho I am writing to the buffer above, memcpy needed for it to boot-up and see /dev/tpm0 (I dunno why)
    response_header header = build_response_header(&command, (TPM_RC) result);
    if(result != TPM_RC_COMMAND_CODE){ 
       memcpy(*resp_buf, &header, sizeof(response_header)); // write response header //This line giving seg fault
    }
    */
    return result;
}

//////////////////STATIC HELPERS////////////////////

static tpm_sim_key *sim_alloc_key_slot(tpm_sim_ctx *ctx) {
    for (int i=0; i < TPM_SIM_MAX_KEYS; i++) {
        if (!ctx->keys[i].in_use) {
            memset(&ctx->keys[i], 0, sizeof(tpm_sim_key));
            ctx->keys[i].in_use = true;
            ctx->keys[i].handle = ctx->next_handle++;
            return &ctx->keys[i];
        }
    }
    return NULL; // no free slots
}

static tpm_sim_key *sim_find_key_slot(tpm_sim_ctx *ctx, TPM_HANDLE handle) {
    for (int i=0; i < TPM_SIM_MAX_KEYS; i++) {
        if (ctx->keys[i].in_use && ctx->keys[i].handle == handle) {
            return &ctx->keys[i];
        }
    }
    return NULL; // not found
}


typedef struct {
    uint16_t size;
    uint8_t buffer[1024]; // arbitrary max size
} TPM2B_GENERIC;

static int unmarshal_TPM2B(const uint8_t *buf, size_t len, size_t *offset, TPM2B_GENERIC *out) {
    if (*offset + 2 > len) return 0;
    out->size = (uint16_t)buf[*offset] << 8 | (uint16_t)buf[*offset + 1];
    *offset += 2;

    if (*offset + out->size > len || out->size > sizeof(out->buffer)) {
        return 0;
    }
    memcpy(out->buffer, buf + *offset, out->size);
    *offset += out->size;
    return 1;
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

    ctx ->initialized = false;
    ctx ->next_handle = TPM_SIM_FIRST_HANDLE;
    return ctx;
}

void tpm_sim_destroy(tpm_sim_ctx *ctx)
{
    if (!ctx) return;
    if (ctx->storage_dir) free(ctx->storage_dir);
    /* wipe/zero any sensitive data when you later add it */

    for(int i=0; i < TPM_SIM_MAX_KEYS; i++) {
        if (ctx->keys[i].in_use && ctx->keys[i].pkey) {
            EVP_PKEY_free(ctx->keys[i].pkey);
        }
    }
    free(ctx);
}



static TPM_RC sim_generate_primary_rsa(tpm_sim_ctx *ctx, TPMI_RH_HIERARCHY hierarchy, tpm_sim_key **out_key) {
    tpm_sim_key *slot = sim_alloc_key_slot(ctx);
    if (!slot) {
        return TPM_RC_INSUFFICIENT;
    }

    // Generate RSA key using OpenSSL
    EVP_PKEY *pkey = EVP_PKEY_CTX_new();
    if (!pkey) {
        slot->in_use = false;
        return TPM_RC_FAILURE; 
    }

    RSA *rsa = RSA_new();
    BIGNUM *e = BN_new();
    if(!rsa || !e) {
        if (rsa) RSA_free(rsa);
        if (e) BN_free(e);
        EVP_PKEY_free(pkey);
        slot->in_use = false;
        return TPM_RC_FAILURE;
    }

    if (!BN_set_word(e, RSA_F4) || 
        !RSA_generate_key_ex(rsa, 2048, e, NULL) ||
        !EVP_PKEY_assign_RSA(pkey, rsa)) {
        RSA_free(rsa);
        BN_free(e);
        EVP_PKEY_free(pkey);
        slot->in_use = false;
        return TPM_RC_FAILURE;
    }

    BN_free(e); //rsa is now owned by pkey

    slot->pkey = pkey;
    slot->hierarchy = hierarchy;
    slot->persistent = true; // Primary keys are persistent by default

    if (out_key) *out_key = slot; //later save PEM to disk if ctx->storage_dir is set.
    return TPM_RC_SUCCESS;
}