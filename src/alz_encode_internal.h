/* Internal interface: Public ALZ encoding orchestration, workspace reuse, token emission, and feature policy.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_ENCODE_INTERNAL_H
#define UHA_ALZ_ENCODE_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"

long long alz_parse_debug_position(void);
int alz_selector_debug_enabled(void);
int alz_promoted_feature_enabled(const char *name);

#endif
