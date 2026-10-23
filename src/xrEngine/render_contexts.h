#pragma once

// XR_MONOLITH_PORT: количество контекстов рендера. Раньше эти константы были
// только в Engine.h, но vis_common.h (общий для слоя рендера) тоже их
// использует и может включаться раньше Engine.h.

#define R__NUM_SUN_CASCADES         (3u) // csm/s.ligts
#define R__NUM_AUX_CONTEXTS         (1u) // rain/s.lights
#define R__NUM_PARALLEL_CONTEXTS    (R__NUM_SUN_CASCADES + R__NUM_AUX_CONTEXTS)
#define R__NUM_CONTEXTS             (R__NUM_PARALLEL_CONTEXTS + 1/* imm */)
