# Third-party notices

This project is licensed under the BSD 3-Clause License (see `LICENSE`). The parts listed
here come from other projects and keep their own copyright. An app that ships this project
in binary form reproduces `LICENSE`, these notices and the two license texts they point
to: `third_party/material_color_utilities/LICENSE` and
`src/material3/icons/MaterialDesignIcons_LICENSE.txt`.

## Flutter (the Material library, `material_ui`)

This project is a port of the Material library of Flutter, the package `material_ui`
(https://github.com/flutter/packages/tree/main/packages/material_ui), with values that
live below it taken from the Flutter framework (https://github.com/flutter/flutter). The
versions are written down in `cmake/SourcePin.cmake`. Its defaults, measures, colors and
behavior are re-implemented in C++ and QML. The following files are derived from it and
carry a header saying so:

- `src/material3/theme/theme.h`, `src/material3/theme/theme.cpp`
- `src/material3/controls/ApplicationWindow.qml`, `src/material3/controls/Page.qml`
- `src/material3/motion/durations.h`, `src/material3/motion/easings.h`,
  `src/material3/motion/easings.cpp`, `src/material3/motion/curves.h`,
  `src/material3/motion/curves.cpp` (from the framework)
- `src/material3/motion/animationcontroller.h`, `src/material3/motion/animationcontroller.cpp`,
  `src/material3/gesture/dragfilter.h`, `src/material3/gesture/dragfilter.cpp` (from the
  framework), `src/material3/color/colormath.h`, `src/material3/color/colormath.cpp` (from
  its engine)
- `src/material3/shape/shapes.h`, `src/material3/elevation/elevations.h`,
  `src/material3/state/statelayers.h`
- `src/material3/spring/springs.h`; `src/material3/spring/springsimulation.h`,
  `src/material3/spring/springsimulation.cpp`, `src/material3/spring/springcontroller.h`,
  `src/material3/spring/springcontroller.cpp` (from the framework)
- `src/material3/icons/icondata.h`, `src/material3/icons/icondata.cpp`,
  `src/material3/icons/icontable.cpp` (generated from its `icons.dart`),
  `src/material3/icons/symboltable.cpp` (generated, some of its names),
  `src/material3/icons/Icon.qml`
- `src/material3/animatedicon/AnimatedIcon.qml`, `src/material3/animatedicon/animatedicons.h`,
  `src/material3/animatedicon/animatediconframe.h`,
  `src/material3/animatedicon/animatediconframe.cpp`,
  `src/material3/animatedicon/animatedicondata_p.h`,
  `src/material3/animatedicon/animatedicondata.cpp` (generated from its
  `animated_icons/data/play_pause.g.dart`)
- `src/material3/color/colorscheme.h`, `src/material3/color/colorscheme.cpp`,
  `src/material3/color/elevationoverlay.h`, `src/material3/color/elevationoverlay.cpp`,
  `src/material3/color/imageseedcolor.h`, `src/material3/color/imageseedcolor.cpp`,
  `tools/color_reference/bin/color_reference.dart`,
  `tools/color_reference/bin/image_seed_reference.dart`
- `src/material3/typography/textstyle.h`, `src/material3/typography/textstyle.cpp`,
  `src/material3/typography/texttheme.h`, `src/material3/typography/texttheme_p.h`,
  `src/material3/typography/texttheme.cpp`, `src/material3/typography/typography.h`,
  `src/material3/typography/typography.cpp`
- `src/material3/density/visualdensity.h`
- `src/material3/density/visualdensity.cpp`
- `src/material3/controls/Label.qml`
- `src/material3/ink/inkripple.h`, `src/material3/ink/inkripple.cpp`,
  `src/material3/ink/inkfeatures.h`, `src/material3/ink/inkfeatures.cpp`,
  `src/material3/ink/StateLayer.qml`, `src/material3/ink/ControlInk.qml`
- `src/material3/ink/TapDown.qml` (with the framework)
- `src/material3/ink/HoverSensor.qml` (with the framework)
- `src/material3/switch/switchmotion.h`, `src/material3/switch/switchmotion.cpp`,
  `src/material3/switch/switchinput.h`, `src/material3/switch/switchinput.cpp`,
  `src/material3/switch/Switch.qml`, `src/material3/switch/SwitchIndicator.qml`
- `src/material3/toggle/togglemotion.h`, `src/material3/toggle/togglemotion.cpp` (with the
  framework)
- `src/material3/listtile/listtilelabel_p.h`, `src/material3/listtile/listtilelabel.cpp`
- `src/material3/listtile/listtiletexts.h`, `src/material3/listtile/listtiletexts.cpp` (with the
  framework)
- `src/material3/listtile/CheckboxListTile.qml`, `src/material3/listtile/ListTile.qml`,
  `src/material3/listtile/ListTileBackground.qml`, `src/material3/listtile/ListTileContent.qml`,
  `src/material3/listtile/RadioListTile.qml`, `src/material3/listtile/SwitchListTile.qml`,
  `src/material3/listtile/listtilelayout.cpp`, `src/material3/listtile/listtilelayout.h`,
  `src/material3/listtile/pressblocker.cpp`, `src/material3/listtile/pressblocker.h`
- `src/material3/radio/radiolook.h`, `src/material3/radio/radiolook.cpp`,
  `src/material3/radio/RadioButton.qml`, `src/material3/radio/RadioIndicator.qml`,
  `src/material3/radio/radiochoice.h`, `src/material3/radio/radiochoice.cpp` (the last two from
  the framework)
- `src/material3/slider/slidermotion.h`, `src/material3/slider/slidermotion.cpp`,
  `src/material3/slider/sliderinput.h`, `src/material3/slider/sliderinput.cpp`,
  `src/material3/slider/Slider.qml`, `src/material3/slider/SliderThumb.qml`,
  `src/material3/slider/SliderTrack.qml`, `src/material3/slider/SliderValueIndicator.qml`,
  `src/material3/slider/slidermotionbase.h`, `src/material3/slider/slidermotionbase.cpp`,
  `src/material3/slider/rangeslidermotion.h`, `src/material3/slider/rangeslidermotion.cpp`,
  `src/material3/slider/rangesliderinput.h`, `src/material3/slider/rangesliderinput.cpp`,
  `src/material3/slider/SliderTrackBase.qml`, `src/material3/slider/SliderOverlay.qml`,
  `src/material3/slider/SliderValueIndicatorBase.qml`,
  `src/material3/slider/RangeSlider.qml`, `src/material3/slider/RangeSliderThumb.qml`,
  `src/material3/slider/RangeSliderTrack.qml`,
  `src/material3/slider/RangeSliderValueIndicator.qml`,
  `src/material3/slider/RangeSliderValueIndicators.qml`
- `src/material3/appbar/AppBar.qml`, `src/material3/appbar/BackButton.qml`,
  `src/material3/appbar/CloseButton.qml`, `src/material3/appbar/SliverAppBar.qml`,
  `src/material3/appbar/FlexibleSpaceBar.qml`,
  `src/material3/appbar/FlexibleSpaceBarSettings.qml`,
  `src/material3/appbar/sliverpersistentheader.h`,
  `src/material3/appbar/sliverpersistentheader.cpp` (the last two with the framework)
- `src/material3/menu/MenuAnchor.qml`, `src/material3/menu/MenuBar.qml`,
  `src/material3/menu/MenuBarItem.qml`, `src/material3/menu/MenuPanelContent.qml`,
  `src/material3/menu/MenuPanelInk.qml`, `src/material3/menu/menupanel.h`,
  `src/material3/menu/menupanel.cpp`
- `src/material3/bottomappbar/BottomAppBar.qml`
- `src/material3/navigationbar/NavigationBar.qml`,
  `src/material3/navigationbar/NavigationDestination.qml`,
  `src/material3/navigationbar/NavigationIcon.qml`,
  `src/material3/navigationbar/navigationmotion.h`,
  `src/material3/navigationbar/navigationmotion.cpp` (with the framework)
- `src/material3/navigationrail/NavigationRail.qml`,
  `src/material3/navigationrail/NavigationRailDestination.qml`,
  `src/material3/navigationrail/navigationraildestinations.h`,
  `src/material3/navigationrail/navigationraildestinations.cpp`
- `src/material3/drawer/Drawer.qml`, `src/material3/drawer/DrawerDrag.qml`,
  `src/material3/drawer/drawermotion.h`, `src/material3/drawer/drawermotion.cpp` (with the
  framework)
- `src/material3/navigationdrawer/NavigationDrawer.qml`,
  `src/material3/navigationdrawer/NavigationDrawerDestination.qml`
- `src/material3/sidesheet/SideSheet.qml` (the slops of its drag, from the framework) and
  `src/material3/sidesheet/sidesheetmotion.h` (the space between the actions, from
  `dialog.dart`); the rest of them comes from material-components-android, below
- `src/material3/buttons/ElevatedButton.qml`,
  `src/material3/buttons/FloatingActionButton.qml`
- `src/material3/buttons/buttonsizevariant.h`, `src/material3/buttons/buttonshapevariant.h`,
  `src/material3/buttons/iconbuttonwidthvariant.h`,
  `src/material3/buttons/expressivelabelbutton.h`,
  `src/material3/buttons/expressiveiconbutton.h`, `src/material3/buttons/ButtonToggle.qml`,
  `src/material3/buttons/buttonshapemotion.h`, `src/material3/buttons/buttonshapemotion.cpp`
  (the last two with the framework)
- `src/material3/buttons/ButtonContainer.qml`, `src/material3/buttons/ButtonContent.qml`,
  `src/material3/buttons/ButtonGeometry.qml`, `src/material3/buttons/ButtonInk.qml`,
  `src/material3/buttons/FilledButton.qml`, `src/material3/buttons/IconButton.qml`,
  `src/material3/buttons/OutlinedButton.qml`, `src/material3/buttons/TextButton.qml`
- `src/material3/badge/Badge.qml`
- `src/material3/card/Card.qml`
- `src/material3/carousel/CarouselView.qml`, `src/material3/carousel/CarouselItemPicture.qml`,
  `src/material3/carousel/CarouselItemButton.qml`, `src/material3/carousel/carouselgeometry.h`,
  `src/material3/carousel/carouselgeometry.cpp`, `src/material3/carousel/carouselflow.h`,
  `src/material3/carousel/carouselflow.cpp` (with the framework)
- `src/material3/circleavatar/CircleAvatar.qml` (with the framework),
  `src/material3/circleavatar/CircleAvatarImages.qml` (from the framework)
- `src/material3/chip/RawChip.qml`, `src/material3/chip/ChipDefaults.qml`,
  `src/material3/chip/Chip.qml`, `src/material3/chip/ActionChip.qml`,
  `src/material3/chip/ChoiceChip.qml`, `src/material3/chip/InputChip.qml`,
  `src/material3/chip/PassiveChip.qml`
- `src/material3/chip/FilterChip.qml`, `src/material3/chip/ChipContainer.qml`,
  `src/material3/chip/ChipInk.qml`, `src/material3/chip/ChipContent.qml`,
  `src/material3/chip/chiplayout.h`, `src/material3/chip/chiplayout.cpp`,
  `src/material3/chip/chipmotion.h`, `src/material3/chip/chipmotion.cpp` (the last two with
  the framework), `src/material3/chip/ChipDeleteButton.qml` (with the framework),
  `src/material3/chip/ChipDeleteInk.qml`
- `src/material3/datatable/DataTable.qml`, `src/material3/datatable/DataColumn.qml`,
  `src/material3/datatable/DataRow.qml`, `src/material3/datatable/DataCell.qml`,
  `src/material3/datatable/DataTableButton.qml`, `src/material3/datatable/DataTableInk.qml`,
  `src/material3/datatable/DataTableCheckBox.qml`,
  `src/material3/datatable/DataTableDivider.qml`, `src/material3/datatable/SortArrow.qml`,
  `src/material3/datatable/datatablelayout.h`, `src/material3/datatable/datatablelayout.cpp`,
  `src/material3/datatable/datatablepart.h`, `src/material3/datatable/datatablepart.cpp`,
  `src/material3/datatable/datacolumnframe.h`, `src/material3/datatable/datacolumnframe.cpp`,
  `src/material3/datatable/datarowframe.h`, `src/material3/datatable/datarowframe.cpp`,
  `src/material3/datatable/datacellframe.h`, `src/material3/datatable/datacellframe.cpp`,
  `src/material3/datatable/tablelabel.h`, `src/material3/datatable/tablelabel.cpp`,
  `src/material3/datatable/statecolors.h`, `src/material3/datatable/PaginatedDataTable.qml`,
  `src/material3/datatable/PaginatedTableHeader.qml`,
  `src/material3/datatable/PaginatedTableFooter.qml`,
  `src/material3/datatable/RowsPerPageButton.qml`,
  `src/material3/datatable/datatablepages.h`, `src/material3/datatable/datatablepages.cpp`
  (datacolumnframe.cpp with the framework)
- `src/material3/datatable/tablecolumnwidth.h`, `src/material3/datatable/tablecolumnwidth.cpp`,
  `src/material3/datatable/tableborder.h`, `src/material3/datatable/TableBorderLines.qml` (from
  the framework)
- `src/material3/dialog/SimpleDialog.qml`, `src/material3/dialog/SimpleDialogOption.qml`
- `src/material3/dialog/simpledialogrows.h`, `src/material3/dialog/simpledialogrows.cpp` (from
  the framework)
- `src/material3/dialog/dialogsizemotion.h`, `src/material3/dialog/dialogsizemotion.cpp` (with
  the framework)
- `src/material3/dialog/AlertDialog.qml`, `src/material3/dialog/DialogButtonBox.qml`,
  `src/material3/dialog/dialogorder.cpp`, `src/material3/dialog/dialogorder.h`
- `src/material3/dialog/Dialog.qml`, `src/material3/dialog/DialogBarrier.qml`,
  `src/material3/dialog/DialogHeader.qml`, `src/material3/dialog/dialogbuttonboxlayout.h` (with
  the framework)
- `src/material3/snackbar/SnackBarMessenger.qml`
- `src/material3/snackbar/SnackBar.qml` (with Compose Material 3, see below)
- `src/material3/snackbar/SnackBarMargin.qml`
- `src/material3/snackbar/snackbarmotion.cpp`, `src/material3/snackbar/snackbarmotion.h` (with
  the framework)
- `src/material3/materialbanner/MaterialBanner.qml`
- `src/material3/wrap/overflowrow.h`, `src/material3/wrap/overflowrow.cpp` (from the framework)
- `src/material3/wrap/Wrap.qml`, `src/material3/wrap/wraplayout.h`,
  `src/material3/wrap/wraplayout.cpp` (from the framework)
- `src/material3/expansionpanel/ExpansionPanelList.qml`,
  `src/material3/expansionpanel/ExpansionPanel.qml`,
  `src/material3/expansionpanel/ExpansionPanelHeader.qml`,
  `src/material3/expansionpanel/ExpandIcon.qml`,
  `src/material3/expansionpanel/expansionpanelslayout.h`,
  `src/material3/expansionpanel/expansionpanelslayout.cpp`,
  `src/material3/expansionpanel/expansionpanelframe.h`,
  `src/material3/expansionpanel/expansionpanelframe.cpp`
- `src/material3/expansionpanel/expansionpanelmotion.h`,
  `src/material3/expansionpanel/expansionpanelmotion.cpp`,
  `src/material3/expansionpanel/mergeablematerial.h`,
  `src/material3/expansionpanel/mergeablematerial.cpp` (with the framework)
- `src/material3/expansionpanel/implicitway.h` (from the framework)
- `src/material3/expansiontile/ExpansionTile.qml`,
  `src/material3/expansiontile/expansionframe.h`,
  `src/material3/expansiontile/expansionframe.cpp` (with the framework)
- `src/material3/stepper/Stepper.qml`, `src/material3/stepper/StepButton.qml`,
  `src/material3/stepper/StepControls.qml`, `src/material3/stepper/StepHeader.qml`,
  `src/material3/stepper/StepIcon.qml`, `src/material3/stepper/StepTab.qml`,
  `src/material3/stepper/StepTabInk.qml`, `src/material3/stepper/StepTexts.qml`,
  `src/material3/stepper/step.h`, `src/material3/stepper/step.cpp`,
  `src/material3/stepper/stepbody.h`, `src/material3/stepper/stepbody.cpp`,
  `src/material3/stepper/steplook.h`, `src/material3/stepper/steplook.cpp`,
  `src/material3/stepper/stepperframe.h`, `src/material3/stepper/stepperframe.cpp` (stepbody,
  steplook and stepperframe with the framework)
- `src/material3/stepper/stepmotion.h`, `src/material3/stepper/stepmotion.cpp` (from the framework)
- `src/material3/reorderablelistview/ReorderableListView.qml` (with the framework),
  `src/material3/reorderablelistview/ReorderableListHandle.qml`,
  `src/material3/reorderablelistview/ReorderableListProxy.qml`,
  `src/material3/reorderablelistview/reordermotion.h`,
  `src/material3/reorderablelistview/reordermotion.cpp` (the last two with the framework)
- `src/material3/reorderablelistview/reorderarea.h`,
  `src/material3/reorderablelistview/reorderarea.cpp`,
  `src/material3/reorderablelistview/reordermath.h`,
  `src/material3/reorderablelistview/reordermath.cpp`,
  `src/material3/reorderablelistview/reorderabledragstartlistener.h`,
  `src/material3/reorderablelistview/reorderabledragstartlistener.cpp` (from the framework)
- `src/material3/datepicker/CalendarDatePicker.qml`, `src/material3/datepicker/YearPicker.qml`,
  `src/material3/datepicker/DatePickerDay.qml`, `src/material3/datepicker/DatePickerInk.qml`,
  `src/material3/datepicker/DatePickerModeButton.qml`,
  `src/material3/datepicker/DatePickerMonth.qml`,
  `src/material3/datepicker/DatePickerWeekday.qml`,
  `src/material3/datepicker/DatePickerYear.qml`, `src/material3/datepicker/calendardays.h`,
  `src/material3/datepicker/calendardates.h`, `src/material3/datepicker/calendardates.cpp`,
  `src/material3/datepicker/datepickercell.h`, `src/material3/datepicker/datepickercell.cpp`,
  `src/material3/datepicker/datepickerslot.h`, `src/material3/datepicker/datepickerslot.cpp`,
  `src/material3/datepicker/datepickerpages.h`, `src/material3/datepicker/datepickerpages.cpp`
  (datepickerpages with the framework)
- `src/material3/datepicker/DatePickerDialog.qml` (with the framework),
  `src/material3/datepicker/InputDatePickerFormField.qml`,
  `src/material3/datepicker/calendarformat.h`, `src/material3/datepicker/calendarformat.cpp`
- `src/material3/timepicker/TimePicker.qml`, `src/material3/timepicker/TimePickerBox.qml`,
  `src/material3/timepicker/TimePickerDial.qml`, `src/material3/timepicker/TimePickerNumber.qml`,
  `src/material3/timepicker/TimePickerPeriod.qml`,
  `src/material3/timepicker/TimePickerPeriodButton.qml`, `src/material3/timepicker/timedial.h`,
  `src/material3/timepicker/timedial.cpp`, `src/material3/timepicker/timeformat.h`,
  `src/material3/timepicker/timeformat.cpp`, `src/material3/timepicker/timeofday.h`,
  `src/material3/timepicker/timeofday.cpp`, `src/material3/timepicker/timepickermodel.h`,
  `src/material3/timepicker/timepickermodel.cpp` (timedial and timeformat with the framework)
- `src/material3/textfield/SelectableText.qml`
- `src/material3/searchbar/SearchAnchor.qml`, `src/material3/searchbar/searchviewmotion.h`,
  `src/material3/searchbar/searchviewmotion.cpp` (with the framework),
  `src/material3/searchbar/SearchViewContent.qml`
- `src/material3/searchbar/SearchBar.qml` (with the framework)
- `src/material3/searchbar/SearchBarConstraints.qml`
- `src/material3/autocomplete/Autocomplete.qml` (with the framework),
  `src/material3/autocomplete/AutocompleteOptions.qml`,
  `src/material3/autocomplete/AutocompleteOption.qml`
- `src/material3/autocomplete/AutocompletePopup.qml` (from the framework)
- `src/material3/dropdownmenu/DropdownMenu.qml`,
  `src/material3/dropdownmenu/DropdownMenuEntry.qml`,
  `src/material3/dropdownmenu/DropdownMenuItem.qml`,
  `src/material3/dropdownmenu/DropdownMenuParts.qml`
- `src/material3/textfield/MultilineTextField.qml` (with the framework),
  `src/material3/textfield/TextFieldContainer.qml`
- `src/material3/textfield/TextSelectionHandles.qml`,
  `src/material3/textfield/TextSelectionHandle.qml`,
  `src/material3/textfield/TextSelectionToolbar.qml`,
  `src/material3/textfield/DesktopTextSelectionToolbar.qml` (with the framework),
  `src/material3/textfield/TextSelectionToolbarButton.qml`
- `src/material3/textfield/clipboardstatus.h`, `src/material3/textfield/clipboardstatus.cpp`
  (from the framework)
- `src/material3/textfield/TextMagnifier.qml`, `src/material3/textfield/magnifier.frag` (with
  the framework and its engine)
- `src/material3/textfield/mouseselection.h`, `src/material3/textfield/mouseselection.cpp` (from
  the framework)
- `src/material3/textfield/longpressdrag.h`, `src/material3/textfield/longpressdrag.cpp` (from
  the framework)
- `src/material3/textfield/TextField.qml`, `src/material3/textfield/TextFieldCursor.qml` (with
  the framework)
- `src/material3/textfield/TextFieldDecoration.qml` (with Compose Material 3, see below)
- `src/material3/textfield/pressoutside.cpp`, `src/material3/textfield/pressoutside.h` (from the
  framework)
- `src/material3/tabs/tabmotion.h`, `src/material3/tabs/tabmotion.cpp`,
  `src/material3/tabs/tabstrip.h`, `src/material3/tabs/tabstrip.cpp`,
  `src/material3/tabs/TabBar.qml`, `src/material3/tabs/TabButton.qml`,
  `src/material3/tabs/tabpages.h`, `src/material3/tabs/tabpages.cpp`,
  `src/material3/tabs/TabBarView.qml`
- `src/material3/refreshindicator/refreshcircle.h`,
  `src/material3/refreshindicator/refreshcircle.cpp`,
  `src/material3/refreshindicator/refreshpull.h`,
  `src/material3/refreshindicator/refreshpull.cpp`,
  `src/material3/refreshindicator/RefreshIndicator.qml`,
  `src/material3/refreshindicator/RefreshProgressIndicator.qml`
- `src/material3/shadow/physicalshadow.h`, `src/material3/shadow/physicalshadow.cpp`,
  `src/material3/shadow/ElevationShadow.qml` (with numbers of the framework's engine, which
  is part of the Flutter repository)
- `src/material3/viewinsets/viewinsets.h`, `src/material3/viewinsets/viewinsets.cpp` (from
  the framework and its engine)
- `src/material3/reveal/reveal.h`, `src/material3/reveal/reveal.cpp`,
  `src/material3/reveal/caretreveal.h`, `src/material3/reveal/caretreveal.cpp`,
  `src/material3/reveal/flickablescroll_p.h`, `src/material3/reveal/flickablescroll.cpp`,
  `src/material3/reveal/flickablevelocity_p.h` (from the framework)

- `src/material3/scrollbar/scrollbargeometry.h`,
  `src/material3/scrollbar/scrollbargeometry.cpp`, `src/material3/scrollbar/scrollbarlook.h`,
  `src/material3/scrollbar/scrollbarlook.cpp`, `src/material3/scrollbar/scrollbarinput.h`,
  `src/material3/scrollbar/scrollbarinput.cpp`, `src/material3/scrollbar/ScrollBar.qml`,
  `src/material3/scrollbar/ScrollIndicator.qml`
  (from the framework, with numbers of `material_ui` and of `cupertino_ui`, see below)
- `src/material3/swipeablelistitem/swipearea.h`,
  `src/material3/swipeablelistitem/swipearea.cpp` (the press of `DragFilter`, from the
  framework, with the Android library, see below)
- `src/material3/bottomsheet/StandardBottomSheet.qml`,
  `src/material3/bottomsheet/BottomSheetSurface.qml`
- `src/material3/bottomsheet/BottomSheet.qml`,
  `src/material3/bottomsheet/bottomsheetmotion.cpp`,
  `src/material3/bottomsheet/bottomsheetmotion.h` (with the framework and Compose Material 3,
  see below)
- `src/material3/draggablescrollablesheet/DraggableScrollableSheet.qml`,
  `src/material3/draggablescrollablesheet/draggablesheetextent.h`,
  `src/material3/draggablescrollablesheet/draggablesheetextent.cpp` (the
  `DraggableScrollableSheet` of the framework's widgets library, docs/decisions/0031),
  `src/material3/gesture/VerticalDrag.qml` (from the framework),
  `src/material3/gesture/fingerway.h`, `src/material3/gesture/fingerway.cpp`,
  `src/material3/gesture/scrollfling.h`, `src/material3/gesture/scrollfling.cpp`,
  `src/material3/gesture/latedrag.h`, `src/material3/gesture/latedrag.cpp`,
  `src/material3/gesture/touchpadpan.h`, `src/material3/gesture/touchpadpan.cpp` (from the
  framework and its macOS embedder, "Copyright 2013 The Flutter Authors")
- `src/material3/polygon/cubicbezier.h`, `src/material3/polygon/cubicbezier.cpp`,
  `src/material3/polygon/shapepoint_p.h` (with the arithmetic of the engine's `Offset`),
  `src/material3/polygon/roundedpolygon.h`, `src/material3/polygon/roundedpolygon.cpp`,
  `src/material3/polygon/morph.h`, `src/material3/polygon/morph.cpp` (with the Dart SDK, see
  below), `src/material3/polygon/materialshapes.h`, `src/material3/polygon/materialshapes.cpp`
  (with two operations of the package `vector_math` of the same repository,
  https://github.com/flutter/packages/tree/main/packages/vector_math, "Copyright 2013 The
  Flutter Authors", under the same license), `src/material3/polygon/materialshapeborder.h`,
  `src/material3/polygon/materialshapeborder.cpp`, `src/material3/polygon/MaterialShape.qml`,
  `src/material3/loadingindicator/loadingindicatormotion.h`,
  `src/material3/loadingindicator/loadingindicatormotion.cpp`,
  `src/material3/loadingindicator/LoadingIndicator.qml`,
  `tools/polygon_reference/test/polygon_reference_test.dart` (the lines of
  `LoadingIndicator._rotate`). Three of the files of `material_ui` these come from say that
  they are themselves ports, see "AndroidX graphics-shapes and Compose Material 3, through the
  Material library of Flutter" below
- `src/material3/divider/Divider.qml`, `src/material3/divider/VerticalDivider.qml` (with the
  framework)
- `src/material3/itemdelegate/ItemDelegate.qml`
- `src/material3/menu/Menu.qml`, `src/material3/menu/menumotion.cpp`,
  `src/material3/menu/menumotion.h` (with the framework and Compose Material 3, see below)
- `src/material3/menu/MenuEntries.qml`, `src/material3/menu/PopupMenuButton.qml`
- `src/material3/menu/MenuItem.qml`, `src/material3/menu/MenuSeparator.qml` (with Compose
  Material 3, see below)
- `src/material3/outline/Outline.qml`, `src/material3/outline/outline.frag`,
  `src/material3/outline/outlinecoverage.cpp`, `src/material3/outline/outlinecoverage.h` (with
  the framework and Skia, see below)
- `src/material3/progress/CircularProgressIndicator.qml`,
  `src/material3/progress/LinearProgressIndicator.qml`,
  `src/material3/progress/ProgressSpan.qml`
- `src/material3/progress/progressmotion.cpp`, `src/material3/progress/progressmotion.h` (with
  the framework)
- `src/material3/segmentedbutton/ButtonSegment.qml`,
  `src/material3/segmentedbutton/SegmentedButton.qml`
- `src/material3/segmentedbutton/SegmentedButtonSegment.qml` (with Compose Material 3, see
  below)
- `src/material3/tooltip/AttachedTooltip.qml`, `src/material3/tooltip/TooltipWatchers.qml`,
  `src/material3/tooltip/tooltipmotion.cpp`, `src/material3/tooltip/tooltipmotion.h` (with the
  framework)
- `src/material3/tooltip/Tooltip.qml` (with the framework and Compose Material 3, see below)
- `src/material3/tooltip/tooltipcoordinator.cpp`, `src/material3/tooltip/tooltipcoordinator.h`
  (from the framework)
- `src/material3/checkbox/checkmarkoutline.h` (with the defaults of a stroke from the
  framework's engine)
- `src/material3/checkbox/CheckBox.qml` (with the framework)
- `src/material3/checkbox/CheckBoxIndicator.qml` (with the framework and Compose Material 3, see
  below)

`material_ui` is distributed under the following license. The Flutter framework is
distributed under the same terms, with the copyright line "Copyright 2014 The Flutter
Authors. All rights reserved."

```
Copyright 2013 The Flutter Authors

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of Google Inc. nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## Flutter (the Cupertino library, `cupertino_ui`)

The scroll bar on iOS has the measures, the colors and the times of the
`CupertinoScrollbar` of the package `cupertino_ui`
(https://github.com/flutter/packages/tree/main/packages/cupertino_ui), which the Material
library shows there. The version is written down in `cmake/SourcePin.cmake`. The files derived
from it are those of `src/material3/scrollbar/` listed above, and on iOS the selection's parts
(decision 0024): `src/material3/textfield/CupertinoTextMagnifier.qml`,
`src/material3/textfield/CupertinoTextSelectionToolbar.qml`,
`src/material3/textfield/CupertinoTextSelectionToolbarButton.qml`,
`src/material3/textfield/cupertinoshape.frag`, on macOS
`src/material3/textfield/CupertinoDesktopTextSelectionToolbar.qml` and
`src/material3/textfield/CupertinoDesktopTextSelectionToolbarButton.qml`, and the handle of iOS in
`src/material3/textfield/TextSelectionHandle.qml` and its choice in
`src/material3/textfield/TextSelectionHandles.qml`. Its license, read in the `LICENSE` of
version 1.1.8, is BSD-3-Clause. The package is distributed under
the license of `material_ui` above, word for word, with the same copyright line, "Copyright
2013 The Flutter Authors".

## AndroidX graphics-shapes and Compose Material 3, through the Material library of Flutter

The shapes of Material 3 Expressive and the loading indicator are ported from `material_ui`
(above). Nothing was taken from the AndroidX sources for this port: no file of this project
was written from them. But three files of `material_ui` say of themselves that they are ports
to Dart of AndroidX code, so what is derived from them here is derived from that code too:

- `lib/src/shapes/shapes.dart`, the file that names the library of the shapes: "This code is a
  Dart port of the AndroidX graphics-shapes library",
  https://cs.android.com/androidx/platform/frameworks/support/+/androidx-main:graphics/graphics-shapes/.
  The other files of `lib/src/shapes/` say nothing of their origin; they are the parts of that
  library. Derived from them here: `src/material3/polygon/cubicbezier.*`, `shapepoint_p.h`,
  `roundedpolygon.*` and `morph.*`.
- `lib/src/material_shapes.dart`: "This code is a Dart port of the Compose Material 3 shape
  catalog", `MaterialShapes.kt` of androidx.compose.material3. Derived from it here:
  `src/material3/polygon/materialshapes.*`.
- `lib/src/loading_indicator.dart`: "This code is a Dart port of the Compose Material 3
  loading indicator", `LoadingIndicator.kt` of androidx.compose.material3. Derived from it
  here: the files of `src/material3/loadingindicator/`.

`lib/src/material_shape_border.dart` says no such thing. All of these files of `material_ui`
carry the one copyright line "Copyright 2013 The Flutter Authors" and its license, the one
above, and no notice of the code they are ports of.

The copyright lines of that code, read in the AndroidX repository's mirror
(https://github.com/androidx/androidx, of
https://android.googlesource.com/platform/frameworks/support) at the commit 81a15b38f0c7, in
the files the Dart files correspond to:

- graphics-shapes, below
  `graphics/graphics-shapes/src/commonMain/kotlin/androidx/graphics/shapes/`:
  - "Copyright 2022 The Android Open Source Project": `Cubic.kt`, `CornerRounding.kt`,
    `RoundedPolygon.kt`, `Morph.kt`, `Shapes.kt`, `Utils.kt`
  - "Copyright 2023 The Android Open Source Project": `Point.kt`, `Features.kt`,
    `FeatureMapping.kt`, `FloatMapping.kt`, `PolygonMeasure.kt`
- Compose Material 3, below
  `compose/material3/material3/src/commonMain/kotlin/androidx/compose/material3/`:
  "Copyright 2024 The Android Open Source Project": `MaterialShapes.kt`, `LoadingIndicator.kt`

Both are distributed under the Apache License, Version 2.0, whose text is below under
"Material's Android library (`material-components-android`)". The repository has no NOTICE
file at that commit, neither at its root, where its `LICENSE.txt` lies, nor in
`graphics/graphics-shapes` or `compose/material3`; the archives the two libraries are
published as were not looked at for this. (Compose Material 3 is also an origin of its own for
other parts, at a pinned version: see "Material's library for Jetpack Compose" below.)

## Dart SDK (the order of a sorted list, random numbers)

A morph maps the corners of two shapes in the order of their distances, which the original
gets from the sort of a Dart list. Corners of shapes that repeat can have the same distance,
and the order of equal entries is that sort's, so `src/material3/polygon/morph.cpp` has a
port of it: the class `Sort` of the Dart SDK (https://github.com/dart-lang/sdk,
`sdk/lib/internal/sort.dart`, at the version of the Dart SDK that the pinned Flutter SDK
brings, 3.13.7), "Copyright (c) 2011, the Dart project authors". The file carries a header
saying so.

The colors of an image are found with a few pixels that the original picks by chance, always the
same ones, so `src/material3/color/colorquantizer.h` and `src/material3/color/colorquantizer.cpp`
have a port of the numbers behind it: the class `_Random` of the same SDK
(`sdk/lib/_internal/vm/lib/math_patch.dart`), "Copyright (c) 2012, the Dart project authors". Both
files carry a header saying so. (They are derived from material-color-utilities as well, see below.)

The Dart SDK is distributed under the following license:

```
Copyright 2012, the Dart project authors.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of Google LLC nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## Material Design icons (the icon fonts)

The icons are drawn with four font files of Material Design icons
(https://github.com/google/material-design-icons), one per style: regular, outlined, round
and sharp. What is known about the files:

- They come from that repository at commit `10ecc14790612ca8fd164e3f4ffe9c16fc50d5b7`,
  from its directory `font/`, and are unchanged:
  - `src/material3/icons/MaterialIcons-Regular.ttf`
  - `src/material3/icons/MaterialIconsOutlined-Regular.otf`
  - `src/material3/icons/MaterialIconsRound-Regular.otf`
  - `src/material3/icons/MaterialIconsSharp-Regular.otf`
  - the list of the glyph names and code points of each font, from the same directory:
    `src/material3/icons/MaterialIcons-Regular.codepoints`,
    `MaterialIconsOutlined-Regular.codepoints`, `MaterialIconsRound-Regular.codepoints` and
    `MaterialIconsSharp-Regular.codepoints`
- The commit and the SHA-256 checksum of every file are written down in
  `cmake/SourcePin.cmake`, and the build stops when a file is another one.
- The repository states the Apache License 2.0 for the icons published there (its files
  `LICENSE` and `README.md`, section "License", at that commit). Its file `LICENSE`, the
  text of the Apache License, Version 2.0, is reproduced unchanged in
  `src/material3/icons/MaterialDesignIcons_LICENSE.txt`.
- The copyright entries of the fonts' own name tables read "Copyright 2018 Google, Inc. All
  Rights Reserved." (the regular font) and "Copyright 2019 Google LLC. All Rights
  Reserved." (the other three).

Derived from the lists: the code points in `src/material3/icons/icontable.cpp`, the
generated table of icon names. The names in that table are Flutter's (see above).

### Material Symbols Rounded

The second set of icons comes from the same repository at the same commit, from its directory
`variablefont/`, under the same Apache License 2.0:

- `src/material3/icons/MaterialSymbolsRounded.codepoints`, unchanged but for its file name
- `src/material3/icons/MaterialSymbolsRounded-Outline.ttf` and
  `src/material3/icons/MaterialSymbolsRounded-Filled.ttf`, changed: each is one instance of the
  variable font (fill 0 and 1, weight 400, grade 0, optical size 24) whose overlapping contours
  are united, without the ligatures, with lines one em high and with a name of its own
  (`tools/icons/make_symbol_fonts.py`). Their name tables read "Copyright 2026 Google LLC.  All
  Rights Reserved."

Derived from the list: `src/material3/icons/symboltable.cpp`, the generated table of the names.
Where a name in it is not one of the list, it is Flutter's (see above).

The fonts are compiled into the library as resources; an app that ships this project
reproduces `src/material3/icons/MaterialDesignIcons_LICENSE.txt` with these notices.

## material-color-utilities (the color library)

`third_party/material_color_utilities/` is a copy of the C++ implementation of Google's
material-color-utilities (https://github.com/material-foundation/material-color-utilities),
Copyright 2022 and 2023 Google LLC, at the commit written down in `cmake/SourcePin.cmake`. It
computes a color scheme from a seed color and is compiled into the library.

It is distributed under the Apache License, Version 2.0. The license text is upstream's
file, unchanged, in `third_party/material_color_utilities/LICENSE`; an app that ships this
project reproduces that file with these notices.

The copy holds a part of upstream's `cpp/` directory, without the tests. One file was
changed: `cpp/utils/utils.cc` no longer uses the Abseil library (`HexFromArgb()` uses
`snprintf()` instead of `absl::StrCat`), and says so at the place of the change. The other
copied files are unchanged. `third_party/material_color_utilities/CMakeLists.txt` is not
upstream's but part of this project. `third_party/README.md` lists what was copied.

The colors of an image and the choice of the seed among them are not copied but rewritten in C++
from the Dart implementation of the same project, the package `material_color_utilities`
(https://pub.dev/packages/material_color_utilities) at the version in `cmake/SourcePin.cmake`,
"Copyright 2021 Google LLC", under the same license. The following files are derived from it and
carry a header saying so:

- `src/material3/color/colorquantizer.h`, `src/material3/color/colorquantizer.cpp` (with the Dart
  SDK, see above), from `lib/quantize/`
- `src/material3/color/colorscore.h`, `src/material3/color/colorscore.cpp`, from
  `lib/score/score.dart` and, for the hue and the chroma, `lib/hct/` and `lib/utils/`

## Skia (the shadow of an elevated surface, the stroke of an outline, text lines)

No file of Skia is copied. Constants and calculations are re-implemented, with the file
and line of each in the code.

The Flutter engine draws the shadow of an elevated surface with Skia
(https://skia.googlesource.com/skia), at the revision written down in
`cmake/SourcePin.cmake` (`MATERIAL3_PIN_SKIA_REVISION`). The formulas of that shadow for a directional light (the
geometry of the ambient and the spot shadow, the tonal color, the polynomial of the soft
edge) are re-implemented in `src/material3/shadow/physicalshadow.h`,
`src/material3/shadow/physicalshadow.cpp` and `src/material3/shadow/elevationshadow.frag`,
which carry a header saying so. The files they are taken from are Copyright 2017 and
2018 Google LLC. Skia is distributed under the following license:

```
Copyright (c) 2011 Google Inc. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

  * Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.

  * Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in
    the documentation and/or other materials provided with the
    distribution.

  * Neither the name of the copyright holder nor the names of its
    contributors may be used to endorse or promote products derived
    from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

The same revision of Skia strokes the outline of the original's outlined buttons and
text fields. How its stroker puts quadratic pieces along the offset curves of a rounded
corner and how its scan converter covers them with chords (`src/core/SkStroke.cpp`,
`src/core/SkAnalyticEdge.cpp` and `SkAnalyticEdge.h`, `src/core/SkDraw.cpp`, Copyright
2006 and 2008 The Android Open Source Project) is re-implemented in
`src/material3/outline/outlinecoverage.h`, `src/material3/outline/outlinecoverage.cpp`
and `src/material3/outline/outline.frag`, which carry a header saying so.

The same revision of Skia lays out the text of the original. Its rules for the height of
a line and the place of the glyphs in it (`modules/skparagraph/src/Run.h` and `Run.cpp`,
Copyright 2019 Google LLC) are re-implemented in `src/material3/typography/textleading.h`
and `src/material3/typography/textleading.cpp`, which carry a header saying so.

## Material's Android library (`material-components-android`)

A component of Material 3 that the Material library of Flutter does not have is ported from
Material's library for Android views, material-components-android
(https://github.com/material-components/material-components-android), at the version written
down in `cmake/SourcePin.cmake`
([decision 0025](docs/decisions/0025-parts-the-source-lacks.md)). Its thresholds, sizes, colors,
shapes and motion are re-implemented in C++ and QML. The following files are derived from it and carry
a header saying so, with the copyright lines of the library's files they come from:

- `src/material3/swipeablelistitem/swipemotion.h`,
  `src/material3/swipeablelistitem/swipemotion.cpp`,
  `src/material3/swipeablelistitem/swipearea.h`,
  `src/material3/swipeablelistitem/swipearea.cpp`,
  `src/material3/swipeablelistitem/SwipeableListItem.qml`,
  `src/material3/swipeablelistitem/ListItemRevealLayout.qml`: the swipeable list item, from
  the files below `lib/java/com/google/android/material/`
  - "Copyright 2025 The Android Open Source Project": `listitem/ListItemLayout.java`,
    `listitem/ListItemRevealLayout.java`, `listitem/ListItemCardView.java`,
    `listitem/SwipeableListItem.java`, `listitem/RevealableListItem.java`,
    `listitem/res/values/dimens.xml`,
    `listitem/res/color/m3_list_item_background_color_selector.xml`
  - "Copyright (C) 2026 The Android Open Source Project": `listitem/res/values/tokens.xml`
  - "Copyright (C) 2025 The Android Open Source Project": `listitem/res/values/styles.xml`
  - "Copyright 2017 The Android Open Source Project": `button/res/values/styles.xml`,
    `button/res/values/dimens.xml`
  - "Copyright (C) 2015 The Android Open Source Project": `animation/AnimationUtils.java`
- `src/material3/sidesheet/SideSheet.qml`, `src/material3/sidesheet/sidesheetmotion.h`,
  `src/material3/sidesheet/sidesheetmotion.cpp`: the side sheet, from the files below
  `lib/java/com/google/android/material/`
  - "Copyright (C) 2022 The Android Open Source Project": `sidesheet/SideSheetBehavior.java`,
    `sidesheet/SideSheetDialog.java`, `sidesheet/SheetDialog.java`,
    `sidesheet/RightSheetDelegate.java`, `sidesheet/SheetUtils.java`,
    `sidesheet/res/values/tokens.xml`, `sidesheet/res/values/dimens.xml`,
    `sidesheet/res/values/styles.xml`, `sidesheet/res/values/themes_base.xml`,
    `sidesheet/res/anim/m3_side_sheet_enter_from_right.xml`,
    `sidesheet/res/anim/m3_side_sheet_exit_to_right.xml`, `motion/res/values/tokens.xml`,
    `dialog/res/values/tokens.xml`, `dialog/res/values/themes_overlay.xml`
  - "Copyright (C) 2023 The Android Open Source Project":
    `sidesheet/res/anim/m3_side_sheet_enter_from_left.xml`,
    `sidesheet/res/anim/m3_side_sheet_exit_to_left.xml`

The gallery's `examples/gallery/pages/SwipeableListItemPage.qml` takes sample values, no
code, from the library's catalog, which its comment names.

The library has no NOTICE file. It is distributed under the Apache License, Version 2.0. Its
`LICENSE` follows unchanged, the same text as https://www.apache.org/licenses/LICENSE-2.0.txt
(SHA-256 cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30); the two sections
below share it:

```

                                 Apache License
                           Version 2.0, January 2004
                        http://www.apache.org/licenses/

   TERMS AND CONDITIONS FOR USE, REPRODUCTION, AND DISTRIBUTION

   1. Definitions.

      "License" shall mean the terms and conditions for use, reproduction,
      and distribution as defined by Sections 1 through 9 of this document.

      "Licensor" shall mean the copyright owner or entity authorized by
      the copyright owner that is granting the License.

      "Legal Entity" shall mean the union of the acting entity and all
      other entities that control, are controlled by, or are under common
      control with that entity. For the purposes of this definition,
      "control" means (i) the power, direct or indirect, to cause the
      direction or management of such entity, whether by contract or
      otherwise, or (ii) ownership of fifty percent (50%) or more of the
      outstanding shares, or (iii) beneficial ownership of such entity.

      "You" (or "Your") shall mean an individual or Legal Entity
      exercising permissions granted by this License.

      "Source" form shall mean the preferred form for making modifications,
      including but not limited to software source code, documentation
      source, and configuration files.

      "Object" form shall mean any form resulting from mechanical
      transformation or translation of a Source form, including but
      not limited to compiled object code, generated documentation,
      and conversions to other media types.

      "Work" shall mean the work of authorship, whether in Source or
      Object form, made available under the License, as indicated by a
      copyright notice that is included in or attached to the work
      (an example is provided in the Appendix below).

      "Derivative Works" shall mean any work, whether in Source or Object
      form, that is based on (or derived from) the Work and for which the
      editorial revisions, annotations, elaborations, or other modifications
      represent, as a whole, an original work of authorship. For the purposes
      of this License, Derivative Works shall not include works that remain
      separable from, or merely link (or bind by name) to the interfaces of,
      the Work and Derivative Works thereof.

      "Contribution" shall mean any work of authorship, including
      the original version of the Work and any modifications or additions
      to that Work or Derivative Works thereof, that is intentionally
      submitted to Licensor for inclusion in the Work by the copyright owner
      or by an individual or Legal Entity authorized to submit on behalf of
      the copyright owner. For the purposes of this definition, "submitted"
      means any form of electronic, verbal, or written communication sent
      to the Licensor or its representatives, including but not limited to
      communication on electronic mailing lists, source code control systems,
      and issue tracking systems that are managed by, or on behalf of, the
      Licensor for the purpose of discussing and improving the Work, but
      excluding communication that is conspicuously marked or otherwise
      designated in writing by the copyright owner as "Not a Contribution."

      "Contributor" shall mean Licensor and any individual or Legal Entity
      on behalf of whom a Contribution has been received by Licensor and
      subsequently incorporated within the Work.

   2. Grant of Copyright License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      copyright license to reproduce, prepare Derivative Works of,
      publicly display, publicly perform, sublicense, and distribute the
      Work and such Derivative Works in Source or Object form.

   3. Grant of Patent License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      (except as stated in this section) patent license to make, have made,
      use, offer to sell, sell, import, and otherwise transfer the Work,
      where such license applies only to those patent claims licensable
      by such Contributor that are necessarily infringed by their
      Contribution(s) alone or by combination of their Contribution(s)
      with the Work to which such Contribution(s) was submitted. If You
      institute patent litigation against any entity (including a
      cross-claim or counterclaim in a lawsuit) alleging that the Work
      or a Contribution incorporated within the Work constitutes direct
      or contributory patent infringement, then any patent licenses
      granted to You under this License for that Work shall terminate
      as of the date such litigation is filed.

   4. Redistribution. You may reproduce and distribute copies of the
      Work or Derivative Works thereof in any medium, with or without
      modifications, and in Source or Object form, provided that You
      meet the following conditions:

      (a) You must give any other recipients of the Work or
          Derivative Works a copy of this License; and

      (b) You must cause any modified files to carry prominent notices
          stating that You changed the files; and

      (c) You must retain, in the Source form of any Derivative Works
          that You distribute, all copyright, patent, trademark, and
          attribution notices from the Source form of the Work,
          excluding those notices that do not pertain to any part of
          the Derivative Works; and

      (d) If the Work includes a "NOTICE" text file as part of its
          distribution, then any Derivative Works that You distribute must
          include a readable copy of the attribution notices contained
          within such NOTICE file, excluding those notices that do not
          pertain to any part of the Derivative Works, in at least one
          of the following places: within a NOTICE text file distributed
          as part of the Derivative Works; within the Source form or
          documentation, if provided along with the Derivative Works; or,
          within a display generated by the Derivative Works, if and
          wherever such third-party notices normally appear. The contents
          of the NOTICE file are for informational purposes only and
          do not modify the License. You may add Your own attribution
          notices within Derivative Works that You distribute, alongside
          or as an addendum to the NOTICE text from the Work, provided
          that such additional attribution notices cannot be construed
          as modifying the License.

      You may add Your own copyright statement to Your modifications and
      may provide additional or different license terms and conditions
      for use, reproduction, or distribution of Your modifications, or
      for any such Derivative Works as a whole, provided Your use,
      reproduction, and distribution of the Work otherwise complies with
      the conditions stated in this License.

   5. Submission of Contributions. Unless You explicitly state otherwise,
      any Contribution intentionally submitted for inclusion in the Work
      by You to the Licensor shall be under the terms and conditions of
      this License, without any additional terms or conditions.
      Notwithstanding the above, nothing herein shall supersede or modify
      the terms of any separate license agreement you may have executed
      with Licensor regarding such Contributions.

   6. Trademarks. This License does not grant permission to use the trade
      names, trademarks, service marks, or product names of the Licensor,
      except as required for reasonable and customary use in describing the
      origin of the Work and reproducing the content of the NOTICE file.

   7. Disclaimer of Warranty. Unless required by applicable law or
      agreed to in writing, Licensor provides the Work (and each
      Contributor provides its Contributions) on an "AS IS" BASIS,
      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
      implied, including, without limitation, any warranties or conditions
      of TITLE, NON-INFRINGEMENT, MERCHANTABILITY, or FITNESS FOR A
      PARTICULAR PURPOSE. You are solely responsible for determining the
      appropriateness of using or redistributing the Work and assume any
      risks associated with Your exercise of permissions under this License.

   8. Limitation of Liability. In no event and under no legal theory,
      whether in tort (including negligence), contract, or otherwise,
      unless required by applicable law (such as deliberate and grossly
      negligent acts) or agreed to in writing, shall any Contributor be
      liable to You for damages, including any direct, indirect, special,
      incidental, or consequential damages of any character arising as a
      result of this License or out of the use or inability to use the
      Work (including but not limited to damages for loss of goodwill,
      work stoppage, computer failure or malfunction, or any and all
      other commercial damages or losses), even if such Contributor
      has been advised of the possibility of such damages.

   9. Accepting Warranty or Additional Liability. While redistributing
      the Work or Derivative Works thereof, You may choose to offer,
      and charge a fee for, acceptance of support, warranty, indemnity,
      or other liability obligations and/or rights consistent with this
      License. However, in accepting such obligations, You may act only
      on Your own behalf and on Your sole responsibility, not on behalf
      of any other Contributor, and only if You agree to indemnify,
      defend, and hold each Contributor harmless for any liability
      incurred by, or claims asserted against, such Contributor by reason
      of your accepting any such warranty or additional liability.

   END OF TERMS AND CONDITIONS

   APPENDIX: How to apply the Apache License to your work.

      To apply the Apache License to your work, attach the following
      boilerplate notice, with the fields enclosed by brackets "[]"
      replaced with your own identifying information. (Don't include
      the brackets!)  The text should be enclosed in the appropriate
      comment syntax for the file format. We also recommend that a
      file or class name and description of purpose be included on the
      same "printed page" as the copyright notice for easier
      identification within third-party archives.

   Copyright [yyyy] [name of copyright owner]

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
```

## AndroidX customview

The swipeable list item and the side sheet of the library above drag and settle with the class `ViewDragHelper` of
AndroidX customview (androidx.customview:customview, from Google's Maven repository,
https://maven.google.com), at the version the library pins, written down in
`cmake/SourcePin.cmake`. Its slide and its release velocity are re-implemented in
`src/material3/swipeablelistitem/swipemotion.h`,
`src/material3/swipeablelistitem/swipemotion.cpp`,
`src/material3/swipeablelistitem/swipearea.h`,
`src/material3/swipeablelistitem/swipearea.cpp` and
`src/material3/swipeablelistitem/SwipeableListItem.qml`, and the side sheet's drag, slides and
settling in `src/material3/sidesheet/SideSheet.qml`,
`src/material3/sidesheet/sidesheetmotion.h` and `src/material3/sidesheet/sidesheetmotion.cpp`,
and the release velocity of both in `src/material3/gesture/pointervelocity.h` and
`src/material3/gesture/pointervelocity.cpp`, which carry a header saying so.
`androidx/customview/widget/ViewDragHelper.java`: "Copyright 2018 The Android Open Source
Project". Distributed under the Apache License, Version 2.0 (the text above). AndroidX
customview has no NOTICE file: its sources jar carries only the Apache License 2.0.

## Material's library for Jetpack Compose (Compose Material 3)

A part of Material 3 Expressive that the Material library of Flutter does not have is ported
from Material's library for Jetpack Compose, Compose Material 3
(androidx.compose.material3:material3, from Google's Maven repository,
https://maven.google.com), at the version written down in `cmake/SourcePin.cmake`
([decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md)). So far that
is which spring of a motion scheme moves which part of a component, what such a part moves
between and where it is kept in range, and a component that the Material library of Flutter
does not have at all, the button group, the split button and the wavy progress indicators,
re-implemented in C++ and QML; the numbers of the springs are those of the Material library
of Flutter. The following files are derived from it
and carry a header saying so, with the copyright lines of the library's files they come from,
below `commonMain/androidx/compose/material3/` of its sources jar:

- `src/material3/switch/switchmotion.h`, `src/material3/switch/switchmotion.cpp`: the thumb of
  a switch, from `Switch.kt`, "Copyright 2022 The Android Open Source Project"
- `src/material3/chip/chipmotion.h`, `src/material3/chip/chipmotion.cpp`: the slots of a
  chip, from `Chip.kt`, "Copyright 2022 The Android Open Source Project"
- `src/material3/navigationbar/navigationmotion.h`,
  `src/material3/navigationbar/navigationmotion.cpp`,
  `src/material3/navigationbar/NavigationDestination.qml`: a destination of a navigation bar,
  from `NavigationBar.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/navigationbar/navigationmotion.h`,
  `src/material3/navigationbar/navigationmotion.cpp`,
  `src/material3/navigationrail/NavigationRailDestination.qml`: a destination of a navigation
  rail, from `NavigationRail.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/drawer/Drawer.qml`, `src/material3/drawer/drawermotion.h`,
  `src/material3/drawer/drawermotion.cpp`: the springs of a drawer and its surface beyond
  open, from `NavigationDrawer.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/bottomsheet/BottomSheet.qml`: the modal bottom sheet and its scrim, from
  `BottomSheet.kt` and `Scrim.kt`, "Copyright 2026 The Android Open Source Project",
  `ModalBottomSheet.kt`, "Copyright 2024 The Android Open Source Project", and
  `SheetDefaults.kt`, "Copyright 2023 The Android Open Source Project"
- `src/material3/bottomsheet/bottomsheetmotion.h`,
  `src/material3/bottomsheet/bottomsheetmotion.cpp`: the velocity a drag hands the sheet's
  spring, from `BottomSheet.kt`, "Copyright 2026 The Android Open Source Project", and
  `SheetDefaults.kt`, "Copyright 2023 The Android Open Source Project"
- `src/material3/toggle/togglemotion.h`, `src/material3/toggle/togglemotion.cpp`: the mark
  and the colors of a check box and the dot and the color of a radio button, from
  `Checkbox.kt` and `RadioButton.kt`, both "Copyright 2021 The Android Open Source Project"
- `src/material3/checkbox/CheckBoxIndicator.qml`: what of a check box its springs move, from
  `Checkbox.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/radio/radiolook.h`, `src/material3/radio/radiolook.cpp`: what of a radio
  button its springs move, from `RadioButton.kt`, "Copyright 2021 The Android Open Source
  Project"
- `src/material3/tabs/tabstrip.h`, `src/material3/tabs/tabstrip.cpp`: the indicator, the
  colors and the scrolling of a tab bar, from `TabRow.kt` and `Tab.kt`, both "Copyright 2022
  The Android Open Source Project"
- `src/material3/menu/Menu.qml`, `src/material3/menu/MenuItem.qml`,
  `src/material3/menu/MenuSeparator.qml`, `src/material3/menu/MenuGroupEdge.qml`,
  `src/material3/menu/MenuGroupTitle.qml`: the form of a
  menu of Material 3 Expressive, and its opening and closing, from `Menu.kt`, "Copyright 2022
  The Android Open Source Project", and `MenuDefaults.kt`, "Copyright 2025 The Android Open
  Source Project"
- `src/material3/menu/MenuItemContainer.qml`, `src/material3/menu/MenuItemContent.qml`,
  `src/material3/menu/MenuGroupSurface.qml`: its entries and the surfaces of its groups, from
  those two files and from `tokens/SegmentedMenuTokens.kt`, `tokens/StandardMenuTokens.kt` and
  `tokens/VibrantMenuTokens.kt`, all "Copyright 2025 The Android Open Source Project",
  `tokens/MenuTokens.kt`, "Copyright 2022 The Android Open Source Project", and
  `tokens/ShapeTokens.kt` and `tokens/ElevationTokens.kt`, both "Copyright 2021 The Android
  Open Source Project"
- `src/material3/menu/menugroup.h`, `src/material3/menu/menugroup.cpp`,
  `src/material3/menu/menushapemotion.h`, `src/material3/menu/menushapemotion.cpp`,
  `src/material3/menu/menumotion.h`, `src/material3/menu/menumotion.cpp`: a group of entries,
  what moves in an entry and a group, and the width and the pivot of the menu, from `Menu.kt`,
  "Copyright 2022 The Android Open Source Project"
- `src/material3/snackbar/SnackBar.qml`: the entrance and the exit of a snack bar, from
  `SnackbarHost.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/tooltip/Tooltip.qml`: the fade of a tooltip, from `Tooltip.kt`, "Copyright
  2023 The Android Open Source Project"
- `src/material3/textfield/TextFieldDecoration.qml`: the label, the border, the hint and the
  prefix of a text field, from `internal/TextFieldImpl.kt` and `TextField.kt`, both
  "Copyright 2022 The Android Open Source Project"
- `src/material3/searchbar/SearchAnchor.qml`, `src/material3/searchbar/SearchViewContent.qml`:
  the search view of that level, from `SearchBar.kt`, "Copyright 2022 The Android Open Source
  Project"
- `src/material3/searchbar/SearchBar.qml`: the hint of a search bar, from
  `internal/TextFieldImpl.kt`, "Copyright 2022 The Android Open Source Project"
- `src/material3/segmentedbutton/SegmentedButtonSegment.qml`: the label and the icons of a
  segment, from `SegmentedButton.kt`, "Copyright 2023 The Android Open Source Project"
- `src/material3/listtile/listtiletexts.h`, `src/material3/listtile/listtiletexts.cpp`: the
  fade of a list tile's text colors, from `ListItem.kt`, "Copyright 2022 The Android
  Open Source Project"

- `src/material3/reorderablelistview/ReorderableListProxy.qml`,
  `src/material3/reorderablelistview/reordermotion.h`,
  `src/material3/reorderablelistview/reordermotion.cpp`,
  `src/material3/reorderablelistview/ReorderableListHandle.qml`: the container of a dragged list
  item and the color of its handle, from `ListItem.kt` and `tokens/ListTokens.kt`, both
  "Copyright 2022 The Android Open Source Project", `ListItemDefaults.kt` and
  `tokens/ReorderListTokens.kt`, both "Copyright 2025 The Android Open Source Project", and
  `tokens/ElevationTokens.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/datepicker/datepickercell.h`, `src/material3/datepicker/datepickercell.cpp`,
  `src/material3/datepicker/datepickerpages.h`, `src/material3/datepicker/datepickerpages.cpp`:
  the fade of the colors of a day and a year of a date picker and the spring by which a month
  comes to rest, from `DatePicker.kt`, "Copyright 2022 The Android Open Source Project"
- `src/material3/datepicker/datepickerslide.h`, `src/material3/datepicker/datepickerslide.cpp`,
  `src/material3/datepicker/DatePickerDialog.qml`, `src/material3/dialog/dialogsizemotion.h`,
  `src/material3/dialog/dialogsizemotion.cpp`: how the calendar and the field of a date picker
  change places and its size follows, from `DatePicker.kt`, "Copyright 2022 The Android Open
  Source Project"
- `src/material3/timepicker/TimePicker.qml`, `src/material3/timepicker/TimePickerDial.qml`,
  `src/material3/timepicker/TimePickerNumber.qml`, `src/material3/timepicker/TimePickerPeriod.qml`,
  `src/material3/timepicker/TimePickerPeriodButton.qml`, `src/material3/timepicker/timedial.h`,
  `src/material3/timepicker/timedial.cpp`: the form and the motion of a time picker of that level,
  from `TimePicker.kt`, "Copyright 2023 The Android Open Source Project", and the corners of AM and
  PM, from `ToggleButton.kt`, "Copyright 2024 The Android Open Source Project"
- `src/material3/buttongroup/buttongroupmeasure.h`,
  `src/material3/buttongroup/buttongroupmeasure.cpp`: the measure policy of the button group
  and the pressed animation of its children, from `ButtonGroup.kt`, "Copyright 2024 The
  Android Open Source Project"
- `src/material3/buttongroup/buttongrouplayout.h`,
  `src/material3/buttongroup/buttongrouplayout.cpp`: the button group, the scope of its
  children and the shapes of a connected group, from `ButtonGroup.kt` and `ToggleButton.kt`,
  both "Copyright 2024 The Android Open Source Project", and
  `tokens/ConnectedButtonGroupSmallTokens.kt`, "Copyright 2025 The Android Open Source
  Project"
- `src/material3/buttongroup/MaterialButtonGroup.qml`: the defaults of the button group and
  its overflow indicator, from `ButtonGroup.kt` and `tokens/ButtonGroupSmallTokens.kt`, both
  "Copyright 2024 The Android Open Source Project", and
  `tokens/ConnectedButtonGroupSmallTokens.kt`, "Copyright 2025 The Android Open Source
  Project"
- `src/material3/splitbutton/SplitButton.qml`: the layout of the split button, from
  `SplitButton.kt`, "Copyright 2024 The Android Open Source Project"
- `src/material3/splitbutton/SplitButtonPart.qml`: the leading and the trailing button of the
  split button, from `SplitButton.kt`, "Copyright 2024 The Android Open Source Project", and
  the colors, the elevations and the outline of its buttons, from `Button.kt` and the tokens
  it reads (`tokens/FilledButtonTokens.kt`, `tokens/FilledTonalButtonTokens.kt`,
  `tokens/ElevatedButtonTokens.kt`, `tokens/OutlinedButtonTokens.kt`,
  `tokens/ElevationTokens.kt`), "Copyright 2021 The Android Open Source Project"
- `src/material3/splitbutton/splitbuttondefaults.h`: the numbers of a split button per size,
  from `SplitButton.kt`, "Copyright 2024 The Android Open Source Project", its tokens
  (`tokens/SplitButtonXSmallTokens.kt`, `tokens/SplitButtonSmallTokens.kt`,
  `tokens/SplitButtonMediumTokens.kt`, `tokens/SplitButtonLargeTokens.kt`,
  `tokens/SplitButtonXLargeTokens.kt`), "Copyright 2025 The Android Open Source Project",
  and `Button.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/splitbutton/splitbuttonshape.h`,
  `src/material3/splitbutton/splitbuttonshape.cpp`: the shapes of the two buttons, from
  `SplitButton.kt`, and the optical offset of their content, from
  `HorizontalCenterOptically.kt` and `internal/AnimatedShape.kt`, all "Copyright 2024 The
  Android Open Source Project"
- `src/material3/buttons/cornershapemotion.h`, `src/material3/buttons/cornershapemotion.cpp`:
  a shape of four corners on its way from one to the next, from `internal/AnimatedShape.kt`,
  "Copyright 2024 The Android Open Source Project"
- `src/material3/wavyprogress/wavyprogressgeometry.h`,
  `src/material3/wavyprogress/wavyprogressgeometry.cpp`: what the wavy progress indicators
  draw, from `internal/LinearWavyProgressModifiers.kt` and
  `internal/CircularWavyProgressModifiers.kt`, both "Copyright 2025 The Android Open Source
  Project", and `internal/ShapeUtil.kt`, "Copyright 2024 The Android Open Source Project"
- `src/material3/wavyprogress/wavyprogressmotion.h`,
  `src/material3/wavyprogress/wavyprogressmotion.cpp`: what moves in the wavy progress
  indicators, from `WavyProgressIndicator.kt`, "Copyright 2024 The Android Open Source
  Project", `ProgressIndicator.kt` and `tokens/MotionTokens.kt`, both "Copyright 2022 The
  Android Open Source Project", and `internal/LinearWavyProgressModifiers.kt` and
  `internal/CircularWavyProgressModifiers.kt`, both "Copyright 2025 The Android Open Source
  Project"
- `src/material3/wavyprogress/LinearWavyProgressIndicator.qml`,
  `src/material3/wavyprogress/CircularWavyProgressIndicator.qml`: the wavy progress
  indicators and their defaults, from `WavyProgressIndicator.kt`,
  `tokens/LinearProgressIndicatorTokens.kt`, `tokens/CircularProgressIndicatorTokens.kt` and
  `tokens/ProgressIndicatorTokens.kt`, all "Copyright 2024 The Android Open Source Project",
  and `internal/LinearWavyProgressModifiers.kt` and
  `internal/CircularWavyProgressModifiers.kt`, both "Copyright 2025 The Android Open Source
  Project"
- `src/material3/fabmenu/FloatingActionButtonMenu.qml`: the menu of a floating action
  button, from `FloatingActionButtonMenu.kt`, "Copyright 2024 The Android Open Source
  Project"
- `src/material3/fabmenu/fabmenulayout.h`, `src/material3/fabmenu/fabmenulayout.cpp`: the
  layout of that menu and what its items move, from `FloatingActionButtonMenu.kt` and
  `tokens/FabMenuBaselineTokens.kt`, both "Copyright 2024 The Android Open Source Project"
- `src/material3/fabmenu/fabmenustagger.h`, `src/material3/fabmenu/fabmenustagger.cpp`: the
  animation by which the items of that menu come one after the other, from
  `FloatingActionButtonMenu.kt`, "Copyright 2024 The Android Open Source Project"
- `src/material3/fabmenu/FloatingActionButtonMenuItem.qml`: an item of that menu, from
  `FloatingActionButtonMenu.kt` and `tokens/FabMenuBaselineTokens.kt`, both "Copyright 2024
  The Android Open Source Project", and `Surface.kt` and `Icon.kt`, both "Copyright 2021 The
  Android Open Source Project"
- `src/material3/fabmenu/ToggleFloatingActionButton.qml`: the toggle floating action button
  with its defaults, from `FloatingActionButtonMenu.kt`, `tokens/FabBaselineTokens.kt`,
  `tokens/FabMediumTokens.kt`, `tokens/FabLargeTokens.kt`, `tokens/FabMenuBaselineTokens.kt`
  and `tokens/FabPrimaryContainerTokens.kt`, all "Copyright 2024 The Android Open Source
  Project", and `tokens/ElevationTokens.kt`, "Copyright 2021 The Android Open Source Project"
- `src/material3/fabmenu/togglefabmotion.h`, `src/material3/fabmenu/togglefabmotion.cpp`: the
  checked progress of the toggle floating action button, from `FloatingActionButtonMenu.kt`,
  "Copyright 2024 The Android Open Source Project"
- `src/material3/floatingtoolbar/HorizontalFloatingToolbar.qml`,
  `src/material3/floatingtoolbar/VerticalFloatingToolbar.qml`: the floating toolbars and
  their colors, from `FloatingToolbar.kt` and `tokens/FloatingToolbarTokens.kt`, both
  "Copyright 2024 The Android Open Source Project", and `ColorScheme.kt`, "Copyright 2021 The
  Android Open Source Project"
- `src/material3/floatingtoolbar/floatingtoolbarlayout.h`,
  `src/material3/floatingtoolbar/floatingtoolbarlayout.cpp`: the layouts of those toolbars
  and what moves in them, from `FloatingToolbar.kt`, `tokens/FloatingToolbarTokens.kt`,
  `tokens/FabBaselineTokens.kt` and `tokens/FabMediumTokens.kt`, all "Copyright 2024 The
  Android Open Source Project", and `tokens/ElevationTokens.kt`, "Copyright 2021 The Android
  Open Source Project"
- `src/material3/floatingtoolbar/floatingtoolbarverticalnestedscroll.h`,
  `src/material3/floatingtoolbar/floatingtoolbarverticalnestedscroll.cpp`: what asks such a
  toolbar to collapse and to expand as a list scrolls, from `FloatingToolbar.kt`, "Copyright
  2024 The Android Open Source Project"
- `src/material3/floatingtoolbar/FloatingToolbarContainer.qml`: the container of those
  toolbars, from `FloatingToolbar.kt` and `tokens/FloatingToolbarTokens.kt`, both "Copyright
  2024 The Android Open Source Project"
- `src/material3/floatingtoolbar/FloatingToolbarFloatingActionButton.qml`: the floating
  action button beside such a toolbar, from `FloatingToolbar.kt` and
  `tokens/FabBaselineTokens.kt`, both "Copyright 2024 The Android Open Source Project", and
  `FloatingActionButton.kt`, `tokens/ElevationTokens.kt`, `Icon.kt` and `ColorScheme.kt`,
  all "Copyright 2021 The Android Open Source Project"
- `src/material3/flexiblebottomappbar/FlexibleBottomAppBar.qml`: the docked toolbar and its
  defaults, from `AppBar.kt` and `ColorScheme.kt`, both "Copyright 2021 The Android Open
  Source Project", `tokens/DockedToolbarTokens.kt`, "Copyright 2025 The Android Open Source
  Project", `tokens/BottomAppBarTokens.kt`, "Copyright 2022 The Android Open Source Project",
  and `tokens/AppBarTokens.kt`, "Copyright 2024 The Android Open Source Project"
- `src/material3/flexiblebottomappbar/flexiblebottomappbarrow.h`,
  `src/material3/flexiblebottomappbar/flexiblebottomappbarrow.cpp`: the row of that toolbar
  with its two arrangements, from `AppBar.kt`, "Copyright 2021 The Android Open Source
  Project", and `tokens/DockedToolbarTokens.kt`, "Copyright 2025 The Android Open Source
  Project"
- `src/material3/floatingtoolbar/floatingtoolbarslot.h`,
  `src/material3/floatingtoolbar/floatingtoolbarslot.cpp`: the row or the column of a
  content of those toolbars, from `FloatingToolbar.kt`, "Copyright 2024 The Android Open
  Source Project"

What the shapes of that library's buttons inherit from Compose Foundation, at the version
the library requires, written down in `cmake/SourcePin.cmake`: the corner sizes of a rounded
rectangle, what lies between two of them and how its corners fit into a box, re-implemented
in `src/material3/buttons/cornershapemotion.h` and
`src/material3/buttons/cornershapemotion.cpp`.
`commonMain/androidx/compose/foundation/shape/CornerSize.kt`,
`commonMain/androidx/compose/foundation/shape/RoundedCornerShape.kt` and
`commonMain/androidx/compose/foundation/shape/CornerBasedShape.kt`: "Copyright 2020 The
Android Open Source Project".

What the bottom sheet of that library inherits from Compose Foundation
(androidx.compose.foundation:foundation, from the same repository), at the version the library
requires, written down in `cmake/SourcePin.cmake`: what the anchors of a sheet do with a drag,
with a sheet that is let go on its anchor and with a fling, re-implemented in
`src/material3/bottomsheet/BottomSheet.qml`, `src/material3/bottomsheet/bottomsheetmotion.h`
and `src/material3/bottomsheet/bottomsheetmotion.cpp`, and where the settling of a sheet that
was let go ends, re-implemented in `src/material3/bottomsheet/BottomSheet.qml`.
`commonMain/androidx/compose/foundation/gestures/AnchoredDraggable.kt` and
`commonMain/androidx/compose/foundation/gestures/snapping/SnapFlingBehavior.kt`: "Copyright
2022 The Android Open Source Project".

What the drags of that library inherit from Compose UI (androidx.compose.ui:ui, from the same
repository), at the version the library requires, written down in `cmake/SourcePin.cmake`: its
velocity tracker for a pointer, the strategy Lsq2, re-implemented in
`src/material3/gesture/composevelocity.h` and `src/material3/gesture/composevelocity.cpp`.
`commonMain/androidx/compose/ui/input/pointer/util/VelocityTracker.kt`: "Copyright 2019 The
Android Open Source Project";
`commonMain/androidx/compose/ui/input/pointer/util/PlatformVelocityTracker.kt`: "Copyright
2025 The Android Open Source Project".

What the tab row of that library inherits from Compose Foundation, at the same version: what
a scroll by an animation begins with and where its scroll state keeps it in range,
re-implemented in `src/material3/reveal/flickablescroll_p.h` and
`src/material3/reveal/flickablescroll.cpp`. `commonMain/androidx/compose/foundation/Scroll.kt`:
"Copyright 2019 The Android Open Source Project";
`commonMain/androidx/compose/foundation/gestures/ScrollExtensions.kt`: "Copyright 2021 The
Android Open Source Project".

What the chips of that library inherit from Compose Animation
(androidx.compose.animation:animation, from the same repository), at the version that Compose
Foundation requires (Compose Material 3 does not require it itself), written down in
`cmake/SourcePin.cmake`: how its `AnimatedVisibility` keeps a size on its way in range,
re-implemented in `src/material3/chip/chipmotion.h` and `src/material3/chip/chipmotion.cpp`.
`commonMain/androidx/compose/animation/EnterExitTransition.kt`: "Copyright 2020 The Android
Open Source Project".

What the floating toolbars of that library inherit from Compose Animation, at the same
version: what its `AnimatedVisibility` does with a content that comes and goes, the springs
of its ways, where the content stands in its box and when it is composed no longer,
re-implemented in `src/material3/floatingtoolbar/floatingtoolbarlayout.h` and
`src/material3/floatingtoolbar/floatingtoolbarlayout.cpp`.
`commonMain/androidx/compose/animation/AnimatedVisibility.kt` and
`commonMain/androidx/compose/animation/EnterExitTransition.kt`: "Copyright 2020 The Android
Open Source Project".

What the date picker of that library inherits from Compose Animation, at the same version: which
content its `AnimatedContent` puts on top and what it does with a change that turns back on its
way, re-implemented in `src/material3/datepicker/DatePickerDialog.qml`,
`src/material3/datepicker/datepickerslide.h` and `src/material3/datepicker/datepickerslide.cpp`.
`commonMain/androidx/compose/animation/AnimatedContent.kt`: "Copyright 2021 The Android Open
Source Project"; `commonMain/androidx/compose/animation/AnimatedVisibility.kt` and
`commonMain/androidx/compose/animation/EnterExitTransition.kt`: "Copyright 2020 The Android
Open Source Project".

What the wavy progress indicators of that library inherit from Compose Animation Core
(androidx.compose.animation:animation-core, from the same repository), of the same release as
Compose Animation, written down in `cmake/SourcePin.cmake`: what a tween, keyframes, an
animation that repeats and a cubic easing are at a time, re-implemented in
`src/material3/wavyprogress/wavyprogressmotion.h` and
`src/material3/wavyprogress/wavyprogressmotion.cpp`.
`commonMain/androidx/compose/animation/core/FloatAnimationSpec.kt`,
`commonMain/androidx/compose/animation/core/VectorizedAnimationSpec.kt` and
`commonMain/androidx/compose/animation/core/Easing.kt`: "Copyright 2019 The Android Open
Source Project"; `commonMain/androidx/compose/animation/core/AnimationSpec.kt`: "Copyright
2020 The Android Open Source Project".

What the button group and the shapes of the buttons of that library inherit from Compose
Animation Core, at the same version: what is left of the velocity of an animation that is
cancelled, re-implemented in `src/material3/buttons/cornershapemotion.h`,
`src/material3/buttons/cornershapemotion.cpp`,
`src/material3/buttongroup/buttongroupmeasure.h` and
`src/material3/buttongroup/buttongroupmeasure.cpp`.
`commonMain/androidx/compose/animation/core/Animatable.kt`: "Copyright 2019 The Android Open
Source Project".

What the menu of a floating action button of that library inherits from Compose Animation
Core, at the same version: what an animation of whole numbers by a spring with a visibility
threshold is, the estimate of a spring's duration, the end of an animation at that duration,
the whole numbers and where a new end begins, re-implemented in
`src/material3/fabmenu/fabmenustagger.h` and `src/material3/fabmenu/fabmenustagger.cpp`.
`commonMain/androidx/compose/animation/core/SpringEstimation.kt`,
`commonMain/androidx/compose/animation/core/Animation.kt` and
`commonMain/androidx/compose/animation/core/VectorConverters.kt`: "Copyright 2020 The Android
Open Source Project"; `commonMain/androidx/compose/animation/core/FloatAnimationSpec.kt` and
`commonMain/androidx/compose/animation/core/Animatable.kt`: "Copyright 2019 The Android Open
Source Project".

All of them are distributed under the Apache License, Version 2.0 (the text above). None has a
NOTICE file: the sources jar and the Android archive of each carry only the Apache License
2.0, as `META-INF/androidx/compose/<library>/<library>/LICENSE.txt`.

## Android framework (`frameworks/base`)

What the library inherits from the Android framework
(https://android.googlesource.com/platform/frameworks/base), read at the commit
1cdfff555f4a21f71ccc978290e2e212e2f8b168: the touch slop and the fling velocities of its
`ViewConfiguration`, whose numbers are cited in
`src/material3/swipeablelistitem/swipemotion.h`,
`src/material3/swipeablelistitem/swipemotion.cpp`,
`src/material3/swipeablelistitem/swipearea.h` and
`src/material3/swipeablelistitem/swipearea.cpp`, and its fling velocities and touch slop in
`src/material3/sidesheet/sidesheetmotion.h`, `src/material3/sidesheet/sidesheetmotion.cpp`
and `src/material3/sidesheet/SideSheet.qml`, and its fling velocities in
`src/material3/gesture/pointervelocity.h` and `src/material3/gesture/pointervelocity.cpp`, and
the rounding of its `OverScroller` in
`src/material3/swipeablelistitem/SwipeableListItem.qml`, and the delayed press of its views in
a scrolling container (`View`, `ViewGroup`, `FrameLayout`) in
`src/material3/swipeablelistitem/swipearea.h` and
`src/material3/swipeablelistitem/swipearea.cpp`; these files carry a header saying so. The
release velocity's `VelocityTracker.java`, read at the tag android-16.0.0_r1, is cited in
`src/material3/swipeablelistitem/swipemotion.h` and
`src/material3/swipeablelistitem/swipemotion.cpp`.
`core/java/android/view/ViewConfiguration.java`, `core/java/android/view/View.java`,
`core/java/android/view/ViewGroup.java`, `core/java/android/widget/FrameLayout.java` and
`core/java/android/view/VelocityTracker.java`: "Copyright (C) 2006 The Android Open Source
Project"; `core/res/res/values/config.xml`, where the side sheet's files read the same
defaults: "Copyright 2009, The Android Open Source Project";
`core/java/android/widget/OverScroller.java`: "Copyright (C) 2010 The Android Open Source
Project". Distributed under the Apache License, Version 2.0 (the text above).

The framework has a NOTICE file (section 4(d) of the Apache License 2.0). Its first section,
for the Android-specific code, reads:

```
   =========================================================================
   ==  NOTICE file corresponding to the section 4 d of                    ==
   ==  the Apache License, Version 2.0,                                   ==
   ==  in this case for the Android-specific code.                        ==
   =========================================================================

Android Code
Copyright 2005-2008 The Android Open Source Project

This product includes software developed as part of
The Android Open Source Project (http://source.android.com).
```

The file's other sections concern third-party code in the Android tree, from which this
project takes nothing.

## Android framework (`frameworks/native`)

The velocity at the release of the swipeable list item and of the side sheet is that of
Android's `VelocityTracker` (https://android.googlesource.com/platform/frameworks/native), read
at the tag android-16.0.0_r1: its default strategy for a position, the least-squares fit of
degree 2, with its history, horizon and stopped time, re-implemented in
`src/material3/gesture/pointervelocity.h` and `src/material3/gesture/pointervelocity.cpp`
(`PointerVelocity`), which carry a header saying so. `libs/input/VelocityTracker.cpp` and
`include/input/VelocityTracker.h`: "Copyright (C) 2012 The Android Open Source Project".
Distributed under the Apache License, Version 2.0 (the text above).

## Roboto (fonts of the image comparison, not part of the library)

`tools/golden/fonts/Roboto-Regular.ttf` and `tools/golden/fonts/Roboto-Medium.ttf` are the
unchanged files of the Flutter SDK 3.47.9, from its `material_fonts` artifact. The license
text that the SDK ships beside them, `Roboto_LICENSE.txt`, is the text of the Apache
License, Version 2.0, and lies unchanged beside them as
`tools/golden/fonts/Roboto_LICENSE.txt`. The copyright entry of the fonts' name tables
reads "Copyright 2011 Google Inc. All Rights Reserved.", their license entry "Licensed
under the Apache License, Version 2.0".

The two files are used only by the image comparison: the reference images are set in them
(`tools/golden/README.md`, "Font"). They are not compiled into the library, and the
library ships no text font.

## Gradle wrapper (starts the comparison with Compose Material 3, not part of the library)

`tools/compose_reference/gradlew` and `tools/compose_reference/gradle/wrapper/gradle-wrapper.jar`
are the unchanged files that Gradle 9.6.0 writes with its task `wrapper`
(https://gradle.org); `gradle/wrapper/gradle-wrapper.properties` beside the jar names the
distribution they download and its SHA-256. The script carries the notice "Copyright © 2015
the original authors." and the license identifier `Apache-2.0`. The SHA-256 of the jar is
`497c8c2a7e5031f6aa847f88104aa80a93532ec32ee17bdb8d1d2f67a194a9c7`, the one Gradle publishes
for the wrapper of this version. Both are distributed under the Apache License, Version 2.0,
whose text is reproduced in this file under "Material's Android library
(`material-components-android`)".

The two files only start the tool `tools/compose_reference`
([decision 0033](docs/decisions/0033-compose-parts-against-the-running-original.md)). They
are not compiled into the library, and nothing in its build or its tests needs them.

## Qt

This project builds against Qt 6 (https://www.qt.io), which is not included in this
repository. Qt is available under commercial licenses and under open-source licenses
(LGPLv3, GPLv2/GPLv3 depending on the module); see https://www.qt.io/licensing/ and the
license files of your Qt installation.
