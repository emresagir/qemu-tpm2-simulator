#include "tpm_sim.h" 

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
                    uint8_t **resp_buf, size_t *resp_len)
{
    command command; 
    int result;

    result = parse_command_header(&cmd_buf, cmd_len, &command); 
    if(result != SUCCESS){
        printf("Problem with parsing the command header.");
    }
    
    check_tag(command.tag);
    if(result != SUCCESS){
        printf("Bad Command Tag!");
    }

    //Check command Size 
    if (command.commandSize != cmd_len) {
    printf("Command size mismatch!\n");
    // TODO: Return error.
    }

    //TODO: Check if commandCode is implemented.
    
    //TODO: Check the CommandCode and implement handlers for the functionalities.

    //TODO: Handles and Parameters.


    build_response(result);
    
}

/* 
Header Parser, 
Return -1, insufficient length for a header.
Return 1, success.
*/
int parse_command_header(uint8_t *cmd_buf, size_t cmd_len, command *command){

    if(cmd_len < TPM_HEADER_SIZE ) return -1; 

    //2 bytes are tag.
    command->tag = (uint16_t)cmd_buf[0] << 8 
                | (uint16_t)cmd_buf[1]; 

    //4 bytes are commandSize
    command->commandSize = (uint32_t)cmd_buf[2] << 24 
                        | (uint32_t)cmd_buf[3] << 16 
                        | (uint32_t)cmd_buf[4] << 8
                        | (uint32_t)cmd_buf[5];

    //4 bytes are commandCode 
    command->commandCode = (uint32_t) cmd_buf[6] << 24 
                        | (uint32_t)cmd_buf[7] << 16 
                        | (uint32_t)cmd_buf[8] << 8 
                        | (uint32_t)cmd_buf[9];

    
    return 1; 
}


/*1- The TPM shall successfully unmarshal a TPMI_ST_COMMAND_TAG and verify that it is either
    TPM_ST_SESSIONS or TPM_ST_NO_SESSIONS (TPM_RC_BAD_TAG).
    (FROM TPM2.0 Lib Part3:Commands)
*/
int check_tag(uint16_t command_tag){
    if(command_tag == TPM_ST_SESSIONS || command_tag == TPM_ST_NO_SESSIONS){
        //Do what?
        return 1;
    }
    else{
        return -1;
    }
}


int build_response(int result){


    /* All info from Section 6.6 of Part2
    Response = Tag + ResponseSize + ResponseCode
    Each return from the TPM has a 32-bit response code.
    The TPM will always set the upper 20 bits (31:12) of the
    response code to 0 00 00(16) and the low-order 12 bits (11:00) will contain the response code
    */
    if(result == 1){
        //Tag + ResponseSize + TPM_RC_SUCCESS(allzero)
        /*
        When a command succeeds, the TPM shall return TPM_RC_SUCCESS (0 0016) and will update any
        authorization-session nonce associated with the command.
        */
    }
    else{
        //TPM_ST_NO_SESSIONS + 10 + ErrorCode
        /*
        When a command fails to complete for any reason, the TPM shall return
        • a TPM_ST (UINT16) with a value of TPM_TAG_RSP_COMMAND or TPM_ST_NO_SESSIONS, followed by
        • a UINT32 (responseSize) with a value of 10, followed by
        • a UINT32 containing a response code with a value other than TPM_RC_SUCCESS.
        */
    }

}
