#include "light.h"

static_assert(sizeof(QVR::scene::DirectionalLightGPU) % 16 == 0);
static_assert(sizeof(QVR::scene::PointLightGPU) % 16 == 0);