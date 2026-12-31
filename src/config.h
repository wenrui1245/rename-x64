// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bootstrap.h"

namespace Rename {
enum class Result { Missing, Loaded, Invalid };
Result Read(YR_BootstrapNamesV1& names, unsigned& line);
}
