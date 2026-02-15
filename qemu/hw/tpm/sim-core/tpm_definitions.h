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
#define TPM_ST_CREATION     (TPMI_ST_COMMAND_TAG) 0x8021

// From Table 20 of Part 2.
#define TPM_RC_SUCCESS      (TPM_RC) 0x000
#define TPM_RC_BAD_TAG      (TPM_RC) 0x01E
#define RC_VER1             (TPM_RC) 0x100
#ifndef TPM_RC_FAILURE
#define TPM_RC_FAILURE      (TPM_RC) (RC_VER1 + 0x001)
#endif
#define TPM_RC_COMMAND_SIZE (TPM_RC) (RC_VER1 + 0x042)
#define TPM_RC_COMMAND_CODE (TPM_RC) (RC_VER1 + 0x043)
#define TPM_RC_NO_RESULT    (TPM_RC) (RC_VER1 + 0x054)
#define RC_FMT1             (TPM_RC) 0x080
#define TPM_RC_KEY_SIZE     (TPM_RC) (RC_FMT1 + 0x007)
#define TPM_RC_SIZE         (TPM_RC) (RC_FMT1 + 0x015)
#ifndef TPM_RC_INSUFFICIENT
#define TPM_RC_INSUFFICIENT (TPM_RC) (RC_FMT1 + 0x01A)
#endif

#define TPM_NUMBER_OF_CC    256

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
#define TPM_CC_ContextLoad      (TPM_CC) 0x00000161
#define TPM_CC_ContextSave      (TPM_CC) 0x00000162
#define TPM_CC_EncryptDecrypt   (TPM_CC) 0x00000164
#define TPM_CC_FlushContext     (TPM_CC) 0x00000165
#define TPM_CC_ReadPublic       (TPM_CC) 0x00000173
#define TPM_CC_StartAuthSession (TPM_CC) 0x00000176
#define TPM_CC_GetCapability    (TPM_CC) 0x0000017A
#define TPM_CC_GetRandom        (TPM_CC) 0x0000017B
#define TPM_CC_Hash             (TPM_CC) 0x0000017D
#define TPM_CC_PCR_Read         (TPM_CC) 0x0000017E
#define TPM_CC_PolicyRestart    (TPM_CC) 0x00000182
#define TPM_CC_EncryptDecrypt2  (TPM_CC) 0x00000193
#define TPM_CC_LAST             (TPM_CC) 0x0000019F
// Visible in boot-up sequence.
#define TPM_CC_HierarchyControl     (TPM_CC) 0x00000121
#define TPM_CC_StirRandom           (TPM_CC) 0x00000146
#define TPM_CC_HierarchyChangeAuth  (TPM_CC) 0x00000129

// #define TPM_PT_MAX_DIGEST 64 // E: If this is the value of the max digest its being inserted in the get capability command.
// From Section 6.13 TPM_PT of Part 2.
#define PT_GROUP                    0x00000100
#define PT_FIXED                    PT_GROUP * 1
#define TPM_PT_FAMILY_INDICATOR     PT_FIXED + 0
#define TPM_PT_LEVEL                PT_FIXED + 1
#define TPM_PT_REVISION             PT_FIXED + 2
#define TPM_PT_DAY_OF_YEAR          PT_FIXED + 3
#define TPM_PT_YEAR                 PT_FIXED + 4
#define TPM_PT_MANUFACTURER         PT_FIXED + 5
#define TPM_PT_VENDOR_STRING_1      PT_FIXED + 6
#define TPM_PT_VENDOR_STRING_2      PT_FIXED + 7
#define TPM_PT_VENDOR_STRING_3      PT_FIXED + 8
#define TPM_PT_VENDOR_STRING_4      PT_FIXED + 9
#define TPM_PT_VENDOR_TPM_TYPE      PT_FIXED + 10
#define TPM_PT_FIRMWARE_VERSION_1   PT_FIXED + 11
#define TPM_PT_FIRMWARE_VERSION_2   PT_FIXED + 12
#define TPM_PT_MAX_DIGEST           PT_FIXED + 32
#define TPM_PT_TOTAL_COMMANDS       PT_FIXED + 41

#define TPM_CAP_COMMANDS            0x00000002
#define TPM_CAP_PCRS                0x00000005
#define TPM_CAP_TPM_PROPERTIES      0x00000006
#define TPM_SU_CLEAR        (uint16_t) 0x0000
#define TPM_SU_STATE        (uint16_t) 0x0001

#define SUCCESS 1

#define TPM_RH_OWNER    (TPM_HANDLE) 0x40000001

#define TPM_HANDLE_INIT 0x81000000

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

typedef struct {
    TPMT_PUBLIC public_area;
    TPMT_SENSITIVE sensitive;
    TPM_HANDLE hierarchy;
    unsigned char occupied;
} OBJECT;

typedef struct {
    uint16_t size;
    uint8_t *name;
} TPM2B_NAME;

typedef struct {
    uint32_t pcr_select_count; // assuming 0
    TPM2B_DIGEST pcr_digest;
    uint8_t locality;
    uint16_t parent_name_alg;
    TPM2B_NAME parent_name;
    TPM2B_NAME parent_qualified_name;
    uint16_t outside_info_size; // assuming 0
} TPMS_CREATION_DATA;

typedef struct {
    uint16_t size;
    TPMS_CREATION_DATA creation_data;
} TPM2B_CREATION_DATA;

typedef struct {
    TPMI_ST_COMMAND_TAG tag;
    TPM_HANDLE hierarchy;
    TPM2B_DIGEST digest;
} TPMT_TK_CREATION;

typedef TPM2B_DIGEST TPM2B_NONCE;
typedef TPM2B_DIGEST TPM2B_AUTH;
typedef struct {
    TPM2B_NONCE nonce;
    uint8_t session_attributes;
    TPM2B_AUTH hmac;
} TPMS_AUTH_RESPONSE;

#define TPM_ALG_RSA         0x0001
#define TPM_ALG_AES         0x0006
#define TPM_ALG_KEYEDHASH   0x0008
#define TPM_ALG_NULL        0x0010
#define TPM_ALG_SHA256      0x000B
#define TPM_ALG_SYMCIPHER   0x0025
#define TPM_ALG_CFB         0x0043

#define RADIX_BITS 64

// Input structure for Create: Sensitive data provided by user (Auth + Data)
typedef struct {
    uint16_t size;
    uint8_t buffer[256]; // Simplified for simulation
} TPM2B_SENSITIVE_DATA;

typedef struct {
    TPM2B_AUTH user_auth;
    TPM2B_SENSITIVE_DATA data;
} TPMS_SENSITIVE_CREATE;

typedef struct {
    uint16_t size;
    TPMS_SENSITIVE_CREATE sensitive;
} TPM2B_SENSITIVE_CREATE;

// Generic Data blob
typedef struct {
    uint16_t size;
    uint8_t buffer[64];
} TPM2B_DATA;

// PCR Selection (Simplified)
typedef struct {
    uint32_t count;
    struct {
        uint16_t hash;
        uint8_t sizeofSelect;
        uint8_t pcrSelect[4];
    } pcr_selections[16];
} TPML_PCR_SELECTION;

// Output: The encrypted private portion of the key
typedef struct {
    uint16_t size;
    uint8_t buffer[1024]; // Holds the marshaled (and theoretically encrypted) sensitive area
} TPM2B_PRIVATE;

#endif 