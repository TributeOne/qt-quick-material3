// SPDX-License-Identifier: BSD-3-Clause
// The gallery's request for the high refresh rate (refreshrate.h) in a gallery built with
// MATERIAL3_GALLERY_NATIVEEXTRAS: the toolkit's own request, the same method swap as
// refreshrate.mm, which then is not compiled. One swap for the process, and the toolkit
// knows the display links (its frame log and frame clock read them).
#include "refreshrate.h"

// qt-native-extras' src/core/refreshrate.h has the same file name as the gallery's header,
// which "refreshrate.h" finds first from here: its one function, declared as it is there
namespace NativeExtras {
void setHighRefreshRateEnabled(bool enabled);
}

namespace Gallery {

void requestHighRefreshRate()
{
    NativeExtras::setHighRefreshRateEnabled(true);
}

} // namespace Gallery
