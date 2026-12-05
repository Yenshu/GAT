#include "vmic.h"

int vmic_create(VirtualMic *v)
{
    v->sink_module = v->source_module = -1;
    return VMIC_UNSUPPORTED;
}

int vmic_cleanup_stale(void)
{
    return VMIC_UNSUPPORTED;
}

int vmic_destroy(VirtualMic *v)
{
    (void)v;
    return 0;
}

void vmic_reset_env(VirtualMic *v)
{
    v->env_set = 0;
}
