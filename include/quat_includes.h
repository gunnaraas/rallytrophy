#ifndef QUAT_INCLUDES_H
#define QUAT_INCLUDES_H
#include "car_body.h"
// car_body_integration.h is included with the name CarBody replaced.
#define CarBody NetworkCarBody
#include "car_body_integration.h"
#undef CarBody
#include "car_particles.h"
#include "wheel.h"
#include "reflection_updater.h"
// Additional matrix entry points not declared on the existing matrix aliases.
#include "basis_matrix.h"
#endif
