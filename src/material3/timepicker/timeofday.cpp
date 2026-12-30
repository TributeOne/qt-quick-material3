// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see timeofday.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "timeofday.h"

#include <cmath>

namespace Material3 {

int TimeOfDay::whole(qreal number, int end)
{
    // false for NaN too
    return number >= 0.0 && number < end && std::floor(number) == number ? int(number) : -1;
}

} // namespace Material3
