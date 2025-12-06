#ifndef TPM_DEFINITIONS_H
#define TPM_DEFINITIONS_H

#include "qemu/osdep.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef uint16_t TPMI_ST_COMMAND_TAG;
typedef uint32_t TPM_CC;
typedef uint32_t TPM_RC;

// From Table 34 and 35 of Part 2.
typedef uint32_t TPM_HANDLE;

// From Table 36 of Part 2.
typedef uint32_t TPMI_RH_HIERARCHY;

//From Table 36 of Part 2.
#define TPM_RH_OWNER        ((TPMI_RH_HIERARCHY) 0x40000001)
#define TPM_RH_NULL         ((TPMI_RH_HIERARCHY) 0x40000007)

//Simple simulator limits
#define TPM_SIM_MAX_KEYS 16
#define TPM_SIM_FIRST_HANDLE ((TPM_HANDLE) 0x81000001)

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
#define TPM_RC_VALUE        (TPM_RC) (RC_FMT1 + 0x002)  // 0x082  (VALUE error)
#define TPM_RC_HIERARCHY    (TPM_RC) (RC_FMT1 + 0x00A)  // 0x08A  ( HIERARCHY error)


#define TPM_NUMBER_OF_CC    130

// TODO: declare the rest of TPM_CCs
// From table 14 of Part 2.
#define TPM_CC_FIRST            (TPM_CC) 0x0000011F
#define TPM_CC_CreatePrimary    (TPM_CC) 0x00000131
#define TPM_CC_SelfTest         (TPM_CC) 0x00000143
#define TPM_CC_Startup          (TPM_CC) 0x00000144
#define TPM_CC_Shutdown         (TPM_CC) 0x00000145
#define TPM_CC_Create           (TPM_CC) 0x00000153
#define TPM_CC_HMAC             (TPM_CC) 0x00000155
#define TPM_CC_Load             (TPM_CC) 0x00000157
#define TPM_CC_FlushContext     (TPM_CC) 0x00000165
#define TPM_CC_GetCapability    (TPM_CC) 0x0000017A
#define TPM_CC_GetRandom        (TPM_CC) 0x0000017B
#define TPM_CC_Hash             (TPM_CC) 0x0000017D
#define TPM_CC_EncryptDecrypt2  (TPM_CC) 0x00000193
#define TPM_CC_LAST             (TPM_CC) 0x0000019F
// Visible in boot-up sequence.
#define TPM_CC_GetCapability        (TPM_CC) 0x0000017A
#define TPM_CC_HierarchyControl     (TPM_CC) 0x00000121
#define TPM_CC_StirRandom           (TPM_CC) 0x00000146
#define TPM_CC_HierarchyChangeAuth  (TPM_CC) 0x00000129

#define TPM_PT_MAX_DIGEST 64

#define SUCCESS 1

// From Section 16.3 of Part 1.
#define TPM_HANDLE_MAX 7 //But currently there is no command uses more than three.

// From Table 14 of Part 1.
#define TPM_HEADER_SIZE 10

typedef struct TPM2B_GENERIC {
    uint16_t size;
    uint8_t  buffer[2048];   
} TPM2B_GENERIC;

// unmarshal_TPM2B 
int unmarshal_TPM2B(const uint8_t *buf, size_t len, size_t *offset, TPM2B_GENERIC *out);

typedef struct command command;
typedef struct response_header response_header;

#endif /* TPM_DEFINITIONS_H */