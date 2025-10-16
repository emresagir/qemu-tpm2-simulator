#ifndef TPM_DEFINITIONS_H
#define TPM_DEFINITIONS_H

#include <stdint.h>

typedef uint16_t TPMI_ST_COMMAND_TAG;
typedef uint32_t TPM_CC;
typedef uint32_t TPM_RC;

// From Table 34 and 35 of Part 2.
typedef uint32_t TPM_HANDLE;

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
#define TPM_RC_NO_RESULT    (TPM_RC) (RC_VER1 + 0x054)
#define RC_FMT1             (TPM_RC) (0x080)
#define TPM_RC_KEY_SIZE     (TPM_RC) (RC_FMT1 + 0x007)
#define TPM_RC_SIZE         (TPM_RC) (RC_FMT1 + 0x015)
#define TPM_RC_INSUFFICIENT (TPM_RC) (RC_FMT1 + 0x01A)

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

#define TPM_PT_MAX_DIGEST 512

// From Section 16.3 of Part 1.
#define TPM_HANDLE_MAX 7 //But currently there is no command uses more than three.

// From Table 14 of Part 1.
#define TPM_HEADER_SIZE 10

#define SHA256_DIGEST_SIZE 32
#define SHA256_BLOCK_SIZE  64

typedef uint16_t TPMI_ALG_PUBLIC;
typedef uint16_t TPMI_ALG_HASH;
typedef uint16_t TPMI_ALG_SYM_OBJECT;

typedef uint16_t TPMU_SYM_KEY_BITS;
typedef uint16_t TPMU_SYM_MODE;

typedef uint32_t TPMA_OBJECT;

typedef struct {
    uint16_t size;
    uint8_t buffer[SHA256_DIGEST_SIZE]; // using SHA256 for now
} TPM2B_DIGEST;
typedef TPM2B_DIGEST TPM2B_AUTH;
typedef TPM2B_DIGEST TPM2B_SYM_KEY;

typedef TPM2B_DIGEST TPMU_PUBLIC_ID;
typedef TPM2B_SYM_KEY TPMU_SENSITIVE_COMPOSITE;
typedef struct {
    TPMI_ALG_SYM_OBJECT algorithm;
    TPMU_SYM_KEY_BITS key_bits;
    TPMU_SYM_MODE mode;
} TPMU_PUBLIC_PARMS; // only allowing symmetric for now

typedef struct {
    TPMI_ALG_PUBLIC type;
    TPMI_ALG_HASH name_algo;
    TPMA_OBJECT object_attr;
    TPM2B_DIGEST auth_policy;
    TPMU_PUBLIC_PARMS parameters;
    TPMU_PUBLIC_ID unique;
} TPMT_PUBLIC;
typedef struct {
    TPMI_ALG_PUBLIC sensitive_type;
    TPM2B_AUTH auth_value;
    TPM2B_DIGEST seed_value;
    TPMU_SENSITIVE_COMPOSITE sensitive;
} TPMT_SENSITIVE;

typedef struct {
    uint16_t size;
    TPMT_PUBLIC public_area;
} TPM2B_PUBLIC;

typedef struct OBJECT {
    TPMT_PUBLIC public_area;
    TPMT_SENSITIVE sensitive;
} OBJECT;

#define TPM_ALG_KEYEDHASH   0x0008
#define TPM_ALG_SHA256      0x000B
#define TPM_ALG_SYMCIPHER   0x0025

#define RADIX_BITS 64

#endif /* TPM_DEFINITIONS_H */