// SPDX-License-Identifier: BSD-3-Clause

MultilineTextFieldPage {
    fieldText: Array.from({
        length: 20
    }, (_, i) => "Line " + (i + 1)).join("\n")
}
