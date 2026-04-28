#pragma once

#include "types.h"
#include "cal_param.h"
#include "cal_registry.h"
#include "cal_server.h"
#include "cal_client.h"
#include "cal_storage.h"
#include "cal_validator.h"

namespace moss {
namespace mcal {

inline const char* version() {
    return MCAL_VERSION;
}

}  // namespace mcal
}  // namespace moss

namespace mcal = moss::mcal;
