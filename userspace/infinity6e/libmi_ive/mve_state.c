#include <stdlib.h>

#include "mve_extra.h"

struct mve_state *mve_state_get(struct mve_handle *mve)
{
    if (!mve->state)
        mve->state = calloc(1, sizeof(struct mve_state));
    return mve->state;
}

void mve_state_release(struct mve_handle *mve)
{
    struct mve_state *state = mve->state;

    if (!state)
        return;
    free(state->scratch);
    free(state->gmm);
    free(state);
    mve->state = NULL;
}

void *mve_scratch(struct mve_handle *mve, MI_U32 size)
{
    struct mve_state *state = mve_state_get(mve);

    if (!state)
        return NULL;
    if (!state->scratch || state->scratch_size < size)
    {
        free(state->scratch);
        state->scratch      = malloc(size);
        state->scratch_size = state->scratch ? size : 0;
    }
    return state->scratch;
}
