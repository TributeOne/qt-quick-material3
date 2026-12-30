// The page list, in the order of the Qt gallery's: the files
// examples/gallery/pages/<Name>Page.qml sorted by name, the title the name
// with a space before each further capital letter (examples/gallery/CMakeLists.txt).
// The page of <Name>Page.qml is lib/pages/<name>_page.dart, the name in snake case.
//
// GalleryPage.pending marks a page that has no counterpart here yet; it opens
// a placeholder. GalleryPage.absent marks a page of a component that the
// original does not have, one from another origin (docs/decisions/0025); it
// opens a placeholder too, for good. check_pages.py compares this list with the
// QML files.

import 'package:material_ui/material_ui.dart';

import 'pages/app_bar_page.dart';
import 'pages/autocomplete_page.dart';
import 'pages/badge_page.dart';
import 'pages/bottom_app_bar_page.dart';
import 'pages/bottom_sheet_page.dart';
import 'pages/buttons_page.dart';
import 'pages/card_page.dart';
import 'pages/carousel_page.dart';
import 'pages/checkbox_page.dart';
import 'pages/chips_page.dart';
import 'pages/circle_avatar_page.dart';
import 'pages/color_scheme_page.dart';
import 'pages/data_table_page.dart';
import 'pages/date_picker_page.dart';
import 'pages/density_page.dart';
import 'pages/dialog_page.dart';
import 'pages/divider_page.dart';
import 'pages/drawer_page.dart';
import 'pages/dropdown_menu_page.dart';
import 'pages/elevation_page.dart';
import 'pages/expansion_panel_page.dart';
import 'pages/expansion_tile_page.dart';
import 'pages/filter_chip_page.dart';
import 'pages/floating_action_button_page.dart';
import 'pages/icons_page.dart';
import 'pages/list_tile_page.dart';
import 'pages/loading_indicator_page.dart';
import 'pages/material_banner_page.dart';
import 'pages/material_shapes_page.dart';
import 'pages/menu_page.dart';
import 'pages/motion_page.dart';
import 'pages/multiline_text_field_page.dart';
import 'pages/navigation_bar_page.dart';
import 'pages/navigation_drawer_page.dart';
import 'pages/navigation_rail_page.dart';
import 'pages/paginated_data_table_page.dart';
import 'pages/progress_indicators_page.dart';
import 'pages/radio_page.dart';
import 'pages/refresh_indicator_page.dart';
import 'pages/reorderable_list_view_page.dart';
import 'pages/scrollbar_page.dart';
import 'pages/search_anchor_page.dart';
import 'pages/search_bar_page.dart';
import 'pages/segmented_button_page.dart';
import 'pages/selectable_text_page.dart';
import 'pages/shapes_page.dart';
import 'pages/simple_dialog_page.dart';
import 'pages/slider_page.dart';
import 'pages/snack_bar_messenger_page.dart';
import 'pages/snack_bar_page.dart';
import 'pages/standard_bottom_sheet_page.dart';
import 'pages/state_layer_page.dart';
import 'pages/stepper_page.dart';
import 'pages/tab_bar_view_page.dart';
import 'pages/tabs_page.dart';
import 'pages/text_field_page.dart';
import 'pages/theme_page.dart';
import 'pages/time_picker_page.dart';
import 'pages/tokens_page.dart';
import 'pages/tooltip_page.dart';
import 'pages/typography_page.dart';
import 'pages/wrap_page.dart';

class GalleryPage {
  const GalleryPage(this.title, this.builder) : absent = false;

  const GalleryPage.pending(this.title) : builder = null, absent = false;

  const GalleryPage.absent(this.title) : builder = null, absent = true;

  final String title;

  /// Null while the page is pending, and for a page that the original lacks.
  final WidgetBuilder? builder;

  /// The original has no such component.
  final bool absent;

  bool get pending => builder == null && !absent;
}

final List<GalleryPage> galleryPages = <GalleryPage>[
  GalleryPage('App Bar', (_) => const AppBarPage()),
  GalleryPage('Autocomplete', (_) => const AutocompletePage()),
  GalleryPage('Badge', (_) => const BadgePage()),
  GalleryPage('Bottom App Bar', (_) => const BottomAppBarPage()),
  GalleryPage('Bottom Sheet', (_) => const BottomSheetPage()),
  GalleryPage.absent('Button Group'),
  GalleryPage('Buttons', (_) => const ButtonsPage()),
  GalleryPage('Card', (_) => const CardPage()),
  GalleryPage('Carousel', (_) => const CarouselPage()),
  GalleryPage('Checkbox', (_) => const CheckboxPage()),
  GalleryPage('Chips', (_) => const ChipsPage()),
  GalleryPage('Circle Avatar', (_) => const CircleAvatarPage()),
  GalleryPage('Color Scheme', (_) => const ColorSchemePage()),
  GalleryPage('Data Table', (_) => const DataTablePage()),
  GalleryPage('Date Picker', (_) => const DatePickerPage()),
  GalleryPage('Density', (_) => const DensityPage()),
  GalleryPage('Dialog', (_) => const DialogPage()),
  GalleryPage('Divider', (_) => const DividerPage()),
  GalleryPage('Drawer', (_) => const DrawerPage()),
  GalleryPage('Dropdown Menu', (_) => const DropdownMenuPage()),
  GalleryPage('Elevation', (_) => const ElevationPage()),
  GalleryPage('Expansion Panel', (_) => const ExpansionPanelPage()),
  GalleryPage('Expansion Tile', (_) => const ExpansionTilePage()),
  GalleryPage('Filter Chip', (_) => const FilterChipPage()),
  GalleryPage.absent('Flexible Bottom App Bar'),
  GalleryPage.absent('Floating Action Button Menu'),
  GalleryPage(
    'Floating Action Button',
    (_) => const FloatingActionButtonPage(),
  ),
  GalleryPage.absent('Floating Toolbar'),
  GalleryPage('Icons', (_) => const IconsPage()),
  GalleryPage('List Tile', (_) => const ListTilePage()),
  GalleryPage('Loading Indicator', (_) => const LoadingIndicatorPage()),
  GalleryPage('Material Banner', (_) => const MaterialBannerPage()),
  GalleryPage('Material Shapes', (_) => const MaterialShapesPage()),
  GalleryPage('Menu', (_) => const MenuPage()),
  GalleryPage('Motion', (_) => const MotionPage()),
  GalleryPage('Multiline Text Field', (_) => const MultilineTextFieldPage()),
  GalleryPage('Navigation Bar', (_) => const NavigationBarPage()),
  GalleryPage('Navigation Drawer', (_) => const NavigationDrawerPage()),
  GalleryPage('Navigation Rail', (_) => const NavigationRailPage()),
  GalleryPage('Paginated Data Table', (_) => const PaginatedDataTablePage()),
  GalleryPage('Progress Indicators', (_) => const ProgressIndicatorsPage()),
  GalleryPage('Radio', (_) => const RadioPage()),
  GalleryPage('Refresh Indicator', (_) => const RefreshIndicatorPage()),
  GalleryPage('Reorderable List View', (_) => const ReorderableListViewPage()),
  GalleryPage('Scrollbar', (_) => const ScrollbarPage()),
  GalleryPage('Search Anchor', (_) => const SearchAnchorPage()),
  GalleryPage('Search Bar', (_) => const SearchBarPage()),
  GalleryPage('Segmented Button', (_) => const SegmentedButtonPage()),
  GalleryPage('Selectable Text', (_) => const SelectableTextPage()),
  GalleryPage('Shapes', (_) => const ShapesPage()),
  GalleryPage.absent('Side Sheet'),
  GalleryPage('Simple Dialog', (_) => const SimpleDialogPage()),
  GalleryPage('Slider', (_) => const SliderPage()),
  GalleryPage('Snack Bar Messenger', (_) => const SnackBarMessengerPage()),
  GalleryPage('Snack Bar', (_) => const SnackBarPage()),
  GalleryPage.absent('Split Button'),
  GalleryPage('Standard Bottom Sheet', (_) => const StandardBottomSheetPage()),
  GalleryPage('State Layer', (_) => const StateLayerPage()),
  GalleryPage('Stepper', (_) => const StepperPage()),
  GalleryPage.absent('Swipeable List Item'),
  GalleryPage('Tab Bar View', (_) => const TabBarViewPage()),
  GalleryPage('Tabs', (_) => const TabsPage()),
  GalleryPage('Text Field', (_) => const TextFieldPage()),
  GalleryPage('Theme', (_) => const ThemePage()),
  GalleryPage('Time Picker', (_) => const TimePickerPage()),
  GalleryPage('Tokens', (_) => const TokensPage()),
  GalleryPage('Tooltip', (_) => const TooltipPage()),
  GalleryPage('Typography', (_) => const TypographyPage()),
  GalleryPage.absent('Wavy Progress Indicators'),
  GalleryPage('Wrap', (_) => const WrapPage()),
];
