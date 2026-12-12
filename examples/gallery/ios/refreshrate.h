// SPDX-License-Identifier: BSD-3-Clause
#pragma once

namespace Gallery {

// Asks iOS for up to 120 Hz on a display that has it (refreshrate.mm). Call it first in
// main(), before the application object exists. iOS only.
void requestHighRefreshRate();

} // namespace Gallery
