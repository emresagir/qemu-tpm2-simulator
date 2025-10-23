/* backends/tpm/tpm_inproc.c
 *
 * Minimal in-process TPM backend for QEMU.
 * 
 * For quick testing: use -tpmdev type=emulator,id=mytpm -device tpm-tis,tpmdev=mytpm
 *
 * 
 */

#include "qemu/osdep.h"
#include "qemu/error-report.h"
#include "qemu/module.h"
#include "sysemu/tpm_backend.h"
#include "tpm_int.h"
#include "qom/object.h"

#include "../hw/tpm/sim-core/tpm_sim.h" 

#include <stdlib.h>
#include <string.h>

#define TYPE_TPM_INPROC "tpm-inproc"
OBJECT_DECLARE_SIMPLE_TYPE(TPMInprocState, TPM_INPROC);

/* Minimal backend state */
typedef struct TPMInprocState {
    TPMBackend parent;
    tpm_sim_ctx *sim;
    char *storage_dir; //For storing keys etc.
} TPMInprocState;

/* create backend */
static TPMBackend *tpm_inproc_create(QemuOpts *opts)
{
    printf("Debug, tpm_inproc_create\n");
    Object *obj = object_new(TYPE_TPM_INPROC);
    TPMInprocState *s = TPM_INPROC(obj);
    const char *p;

    p = qemu_opt_get(opts, "path"); 
    if (p) {
        s->storage_dir = g_strdup(p);
    } else {
        s->storage_dir = NULL;
    }

    s->sim = tpm_sim_create(s->storage_dir); //allocating memory for storage_dir, and returning context.
    //Test
    if (!s->sim) {
        error_report("tpm_inproc: failed to create simulator context");
        object_unref(obj);
        return NULL;
    }

    return TPM_BACKEND(obj);
}

/* finalize instance: destroy sim and free resources */
static void tpm_inproc_inst_finalize(Object *obj)
{
    printf("Debug, tpm_inproc_inst_finalize\n");
    TPMInprocState *s = TPM_INPROC(obj);
    if (s->sim) {
        tpm_sim_destroy(s->sim);
        s->sim = NULL;
    }
    g_free(s->storage_dir);
}


static void tpm_inproc_handle_request(TPMBackend *tb, TPMBackendCmd *cmd, Error **errp)
{
    printf("Debug, handle_request\n");
    TPMInprocState *s = TPM_INPROC(tb);
    uint8_t *resp = NULL;
    size_t resp_len = 0;
    int r;

    if (!s->sim) {
        error_setg(errp, "tpm_inproc: simulator not initialized");
        tpm_util_write_fatal_error_response(cmd->out, cmd->out_len);
        return;
    }

    /* DEBUGGG !!!!!!!!!*/
    printf("Debug, calling tpm_sim_execute\n");
    /* Call the simulator core */

    if (cmd->in && cmd->in_len >= 10) {
    uint16_t tag = (cmd->in[0] << 8) | cmd->in[1];
    uint32_t cmdSize = (cmd->in[2] << 24) | (cmd->in[3] << 16) |
                       (cmd->in[4] << 8) | cmd->in[5];
    uint32_t commandCode = (cmd->in[6] << 24) | (cmd->in[7] << 16) |
                           (cmd->in[8] << 8) | cmd->in[9];
    fprintf(stderr, "\n tpm_inproc: incoming cmd tag=0x%04x size=%u code=0x%08x\n",
            tag, cmdSize, commandCode);
    }
    /* DEBUGGG !!!!!!!!!*/
    
    r = tpm_sim_execute(s->sim, cmd->in, cmd->in_len, &resp, &resp_len);
    printf("Debug, execute returned\n");

    if (r != TPM_RC_SUCCESS || resp == NULL) { // r check might need to be changed to TPM_RC_SUCCESS
        error_setg(errp, "tpm_inproc: tpm_sim_execute failed (rc=%d)", r);
        tpm_util_write_fatal_error_response(cmd->out, cmd->out_len);
        return;
    }

    /* Copy response into the QEMU-provided output buffer (cmd->out_len should match resp_len) */
    if (cmd->out && cmd->out_len >= resp_len) {
        memcpy(cmd->out, resp, resp_len);
    } else {
        /* Defensive: copy what fits and report */
        if (cmd->out && cmd->out_len > 0) {
            memcpy(cmd->out, resp, cmd->out_len);
        }
        error_setg(errp, "tpm_inproc: response too large for provided buffer (resp=%zu out=%u)",
                   resp_len, cmd->out_len);
    }

    /* free buffer allocated by core */
    free(resp);
}

/* minimal stubs for other callbacks */
static void tpm_inproc_reset(TPMBackend *tb) { (void)tb; }
static void tpm_inproc_cancel_cmd(TPMBackend *tb) { (void)tb; }
static size_t tpm_inproc_get_buffer_size(TPMBackend *tb) { (void)tb; return 4096; }
static TPMVersion tpm_inproc_get_tpm_version(TPMBackend *tb) { (void)tb; return TPM_VERSION_2_0; }
static int tpm_inproc_startup_tpm(TPMBackend *tb, size_t bufsz) { (void)tb; (void)bufsz; return 0; }
static TpmTypeOptions *tpm_inproc_get_tpm_options(TPMBackend *tb)
{
    TpmTypeOptions *opts = g_new0(TpmTypeOptions, 1);
    opts->type = TPM_TYPE_INPROC; //Inproc type added in tpm.json
    return opts;
}


static const QemuOptDesc tpm_inproc_cmdline_opts[] = {
    TPM_STANDARD_CMDLINE_OPTS,

    { 
        .name = "id", 
        .type = QEMU_OPT_STRING, 
        .help = "TPM backend id",
    },
    { 
        .name = "path", 
        .type = QEMU_OPT_STRING, 
        .help = "Storage directory",
    },
    {
        .name = "chardev", //Added for testing command chain over socket connection. (Not sure if its working didnt configure any other part for chardev option)
        .type = QEMU_OPT_STRING,
        .help = "ID of a chardev (socket) to use for TPM transport",
    },
    { /* end of list */ }
};

static void tpm_inproc_class_init(ObjectClass *klass, void *data)
{
    TPMBackendClass *tbc = TPM_BACKEND_CLASS(klass);

    tbc->type = TPM_TYPE_INPROC;
    tbc->opts = tpm_inproc_cmdline_opts;
    tbc->desc = "Minimal in-process TPM backend";
    tbc->create = tpm_inproc_create;
    tbc->startup_tpm = tpm_inproc_startup_tpm;
    tbc->reset = tpm_inproc_reset;
    tbc->cancel_cmd = tpm_inproc_cancel_cmd;
    tbc->get_tpm_established_flag = NULL;
    tbc->reset_tpm_established_flag = NULL;
    tbc->get_tpm_version = tpm_inproc_get_tpm_version;
    tbc->get_buffer_size = tpm_inproc_get_buffer_size;
    tbc->get_tpm_options = tpm_inproc_get_tpm_options;
    tbc->handle_request = tpm_inproc_handle_request;
}

static void tpm_inproc_inst_init(Object *obj)
{
    TPMInprocState *s = TPM_INPROC(obj);
    s->sim = NULL;
    s->storage_dir = NULL;
}

static const TypeInfo tpm_inproc_info = {
    .name = TYPE_TPM_INPROC,
    .parent = TYPE_TPM_BACKEND,
    .instance_size = sizeof(TPMInprocState),
    .class_init = tpm_inproc_class_init,
    .instance_init = tpm_inproc_inst_init,
    .instance_finalize = tpm_inproc_inst_finalize,
};

static void tpm_inproc_register(void)
{
    type_register_static(&tpm_inproc_info);
}

type_init(tpm_inproc_register)
