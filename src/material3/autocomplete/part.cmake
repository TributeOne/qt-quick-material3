# SPDX-License-Identifier: BSD-3-Clause
# The autocomplete: the extra type Autocomplete, a text field that offers options for its text.
# Helpers, not for apps: AutocompletePopup, their place over the page; AutocompleteOptions, the
# list in it; AutocompleteOption, a row of the list; KeptFocus, by which the field keeps the focus.
material3_add_part(
    QML_FILES
        Autocomplete.qml
        AutocompleteOption.qml
        AutocompleteOptions.qml
        AutocompletePopup.qml
    SOURCES keptfocus.h keptfocus.cpp
)
