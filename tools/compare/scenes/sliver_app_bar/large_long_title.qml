// SPDX-License-Identifier: BSD-3-Clause

// A large bar whose title needs three lines, of which the first is cut.

import Material3

ScrolledBar {
    bar.title: "A title that is longer than one line of the bar can hold in this size"
    bar.variant: SliverAppBar.Large
}
