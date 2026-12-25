#ifndef QUAT_INCLUDES_H
#define QUAT_INCLUDES_H
// Formerly include/unk_4b5140.h.
#include "car_body.h"
// The network header uses CarBody for a separate partial class view.
#define CarBody NetworkCarBody
#include "car_body_integration.h"
#undef CarBody
#include "car_particles.h"
#include "wheel.h"
#include "shadow_updater.h"
// Additional matrix entry points not declared on the existing matrix aliases.
#include "basis_matrix.h"
#endif
