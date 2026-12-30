// The single list of scenes. A new component adds its file under scenes/ and
// one line here.

import 'scene.dart';
import 'scenes/alert_dialog.dart';
import 'scenes/animated_icon.dart';
import 'scenes/app_bar.dart';
import 'scenes/autocomplete.dart';
import 'scenes/badge.dart';
import 'scenes/bottom_app_bar.dart';
import 'scenes/bottom_sheet.dart';
import 'scenes/card.dart';
import 'scenes/carousel.dart';
import 'scenes/checkbox.dart';
import 'scenes/chips.dart';
import 'scenes/circle_avatar.dart';
import 'scenes/color_roles.dart';
import 'scenes/data_table.dart';
import 'scenes/date_picker.dart';
import 'scenes/divider.dart';
import 'scenes/drawer.dart';
import 'scenes/dropdown_menu.dart';
import 'scenes/elevated_button.dart';
import 'scenes/elevation.dart';
import 'scenes/expansion_panel.dart';
import 'scenes/expansion_tile.dart';
import 'scenes/filled_button.dart';
import 'scenes/filter_chip.dart';
import 'scenes/flexible_space_bar.dart';
import 'scenes/floating_action_button.dart';
import 'scenes/icon.dart';
import 'scenes/icon_button.dart';
import 'scenes/ink.dart';
import 'scenes/list_tile.dart';
import 'scenes/loading_indicator.dart';
import 'scenes/material_banner.dart';
import 'scenes/menu_anchor.dart';
import 'scenes/multiline_text_field.dart';
import 'scenes/navigation_bar.dart';
import 'scenes/navigation_drawer.dart';
import 'scenes/navigation_rail.dart';
import 'scenes/outlined_button.dart';
import 'scenes/paginated_data_table.dart';
import 'scenes/popup_menu.dart';
import 'scenes/progress.dart';
import 'scenes/radio.dart';
import 'scenes/range_slider.dart';
import 'scenes/refresh_indicator.dart';
import 'scenes/reorderable_list_view.dart';
import 'scenes/scrollbar.dart';
import 'scenes/search_anchor.dart';
import 'scenes/search_bar.dart';
import 'scenes/segmented_button.dart';
import 'scenes/selectable_text.dart';
import 'scenes/shapes.dart';
import 'scenes/simple_dialog.dart';
import 'scenes/slider.dart';
import 'scenes/sliver_app_bar.dart';
import 'scenes/snack_bar.dart';
import 'scenes/standard_bottom_sheet.dart';
import 'scenes/stepper.dart';
import 'scenes/switch.dart';
import 'scenes/tabs.dart';
import 'scenes/text_button.dart';
import 'scenes/text_field.dart';
import 'scenes/text_selection.dart';
import 'scenes/time_picker.dart';
import 'scenes/tooltip.dart';
import 'scenes/type_scale.dart';
import 'scenes/wrap.dart';

final List<Scene> allScenes = <Scene>[
  ...colorRoleScenes,
  ...typeScaleScenes,
  ...shapeScenes,
  ...elevationScenes,
  ...inkScenes,
  ...iconScenes,
  ...animatedIconScenes,
  ...textButtonScenes,
  ...filledButtonScenes,
  ...outlinedButtonScenes,
  ...elevatedButtonScenes,
  ...iconButtonScenes,
  ...floatingActionButtonScenes,
  ...segmentedButtonScenes,
  ...filterChipScenes,
  ...chipScenes,
  ...actionChipScenes,
  ...choiceChipScenes,
  ...inputChipScenes,
  ...listTileScenes,
  ...reorderableListViewScenes,
  ...expansionPanelScenes,
  ...expansionTileScenes,
  ...stepperScenes,
  ...datePickerScenes,
  ...timePickerScenes,
  ...checkboxScenes,
  ...radioScenes,
  ...switchScenes,
  ...sliderScenes,
  ...rangeSliderScenes,
  ...tabsScenes,
  ...cardScenes,
  ...badgeScenes,
  ...circleAvatarScenes,
  ...carouselScenes,
  ...dataTableScenes,
  ...paginatedDataTableScenes,
  ...dividerScenes,
  ...scrollbarScenes,
  ...textFieldScenes,
  ...multilineTextFieldScenes,
  ...selectableTextScenes,
  ...searchAnchorScenes,
  ...searchBarScenes,
  ...autocompleteScenes,
  ...dropdownMenuScenes,
  ...alertDialogScenes,
  ...simpleDialogScenes,
  ...bottomSheetScenes,
  ...standardBottomSheetScenes,
  ...popupMenuScenes,
  ...menuAnchorScenes,
  ...snackBarScenes,
  ...materialBannerScenes,
  ...appBarScenes,
  ...sliverAppBarScenes,
  ...flexibleSpaceBarScenes,
  ...bottomAppBarScenes,
  ...drawerScenes,
  ...navigationDrawerScenes,
  ...navigationBarScenes,
  ...navigationRailScenes,
  ...tooltipScenes,
  ...progressScenes,
  ...loadingIndicatorScenes,
  ...refreshIndicatorScenes,
  ...wrapScenes,
  ...textSelectionScenes,
  desktopToolbarScene,
];
