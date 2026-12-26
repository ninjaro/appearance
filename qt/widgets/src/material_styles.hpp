#ifndef SHARED_UI_MATERIAL_STYLES_HPP
#define SHARED_UI_MATERIAL_STYLES_HPP

namespace shared_ui::qt::detail {
constexpr auto felt_window = R"STYLE(
QMainWindow, QDialog { background: $ink$; color: $text$; }
QMainWindow > QWidget { background: $ink$; }
QWidget { font-family: "$ui$"; }
QMenuBar { background: $deep$; color: $text$; border: none; padding: 2px 8px; }
QMenuBar::item { background: transparent; padding: 4px 10px; border-radius: 4px; }
QMenuBar::item:selected { background: $deep$; color: $gold_light$; }
QMenu { background: $deep$; color: $text$; border: 1px solid $line$; padding: 4px; }
QMenu::item { padding: 6px 24px 6px 14px; border-radius: 4px; }
QMenu::item:selected { background: $inset$; color: $gold_light$; }
QMenu::item:disabled { color: $muted_dim$; }
QMenu::separator { height: 1px; background: $line$; margin: 4px 8px; }
QToolBar { background: $deep$; border: none; border-bottom: 1px solid $gold_line_soft$; padding: 7px; spacing: 2px; }
QToolBar::separator { background: transparent; width: 0px; }
QToolBar::handle { image: none; width: 0px; height: 0px; }
QToolBar QToolButton { color: $text$; background: transparent; border: 1px solid transparent; border-radius: 6px; padding: 6px 12px; font-size: 13px; }
QToolBar QToolButton:hover { background: $inset$; }
QToolBar QToolButton:pressed { background: $inset$; }
QToolBar QToolButton:focus { border: 1px dashed $gold$; }
QToolBar QToolButton:disabled { color: $disabled_ink$; }
QToolBar QToolButton::menu-indicator, QToolBar QToolButton::menu-button { image: none; width: 0px; border: none; }
QToolBar QToolButton[appearance_role="primary"] { background: $gold$; color: $deep$; border-color: $gold$; font-weight: 600; padding: 6px 14px; }
QToolBar QToolButton[appearance_role="primary"]:hover { background: $gold_light$; border-color: $gold_light$; }
QToolBar QToolButton[appearance_role="primary"]:focus { border: 1px dashed $deep$; }
QToolBar QToolButton[appearance_role="primary"]:disabled { background: transparent; color: $disabled_ink$; border-color: $line$; }
QToolBar QToolButton[appearance_role="quiet-command"] { color: $quiet_ink$; }
QLabel[appearance_role="wordmark"] { color: $gold$; font-family: "$mono$"; font-size: 11px; letter-spacing: 2px; padding: 0px 12px 0px 0px; background: transparent; }
QLabel[appearance_role="brand-icon"] { background: transparent; padding: 0px 8px 0px 5px; }
QStatusBar { background: $ink$; color: $text$; border-top: 1px solid $line$; }
QStatusBar QLabel { color: $text$; }
QToolTip { background: $deep$; color: $text$; border: 1px solid $gold_line$; padding: 4px 6px; }
QFrame[appearance_role="instrument-panel"] QLabel { color: $text$; }
QDialog QLabel { color: $text$; background: transparent; }
QDialog QGroupBox { color: $muted$; border: 1px solid $line$; border-radius: 8px; margin-top: 16px; padding: 12px 10px 10px 10px; }
QDialog QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0px 4px; color: $gold$; }
QDialog QCheckBox, QDialog QRadioButton { color: $text$; spacing: 8px; }
QCheckBox::indicator, QRadioButton::indicator { width: 14px; height: 14px; border: 1px solid $muted$; background: $deep$; }
QCheckBox::indicator { border-radius: 3px; }
QRadioButton::indicator { border-radius: 8px; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked { background: $gold$; border-color: $gold$; }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border-color: $muted_dim$; background: transparent; }
QCheckBox:focus, QRadioButton:focus { color: $gold_light$; }
QDialog QPushButton { background: $deep$; color: $text$; border: 1px solid $line_strong$; border-radius: 6px; padding: 6px 14px; }
QDialog QPushButton:hover { border-color: $gold$; }
QDialog QPushButton:focus { border: 1px dashed $gold$; }
QDialog QPushButton:checked { background: $inset$; border-color: $gold$; color: $gold_light$; }
QDialog QPushButton:default { background: $gold$; color: $ink$; border-color: $gold$; font-weight: 600; }
QDialog QPushButton:disabled { background: transparent; color: $muted_dim$; border-color: $line$; }
QDialog QToolButton { background: transparent; color: $text$; border: 1px solid $line_strong$; border-radius: 6px; padding: 4px 8px; }
QDialog QToolButton:hover, QDialog QToolButton:focus { border-color: $gold$; }
QDialog QComboBox, QDialog QAbstractSpinBox, QDialog QLineEdit, QDialog QPlainTextEdit, QDialog QTextEdit { background: $deep$; color: $text$; border: 1px solid $line_strong$; border-radius: 5px; padding: 4px 8px; selection-background-color: $gold$; selection-color: $ink$; }
QDialog QComboBox:focus, QDialog QAbstractSpinBox:focus, QDialog QLineEdit:focus { border-color: $gold$; }
QDialog QComboBox:disabled, QDialog QAbstractSpinBox:disabled, QDialog QLineEdit:disabled { color: $muted_dim$; border-color: $line$; }
QComboBox QAbstractItemView { background: $deep$; color: $text$; border: 1px solid $line$; selection-background-color: $inset$; selection-color: $gold_light$; outline: none; }
QDialog QListView, QDialog QListWidget, QDialog QTableView, QDialog QTableWidget, QDialog QTreeView, QDialog QTextBrowser { background: $deep$; color: $text$; border: 1px solid $line$; border-radius: 6px; alternate-background-color: $ink$; gridline-color: $line$; selection-background-color: $inset$; selection-color: $gold_light$; outline: none; }
QDialog QListView::item, QDialog QListWidget::item { padding: 5px 8px; }
QDialog QListView::item:selected, QDialog QListWidget::item:selected { background: $inset$; color: $gold_light$; border-left: 2px solid $gold$; }
QHeaderView::section { background: $ink$; color: $muted$; border: none; border-bottom: 1px solid $line$; border-right: 1px solid $line$; padding: 5px 8px; font-family: "$mono$"; font-size: 11px; }
QTableCornerButton::section { background: $ink$; border: none; }
QDialog QTabWidget::pane { border: 1px solid $line$; border-radius: 8px; top: -1px; background: $ink$; }
QDialog QTabBar::tab { background: transparent; color: $muted$; padding: 7px 16px; margin-right: 2px; border: 1px solid transparent; border-top-left-radius: 6px; border-top-right-radius: 6px; }
QDialog QTabBar::tab:selected { color: $gold$; background: $ink$; border-color: $line$; border-bottom-color: $ink$; }
QDialog QTabBar::tab:hover { color: $gold_light$; }
QDialog QScrollArea { background: transparent; border: none; }
QDialog QScrollArea > QWidget > QWidget { background: transparent; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:vertical, QScrollBar::handle:horizontal { background: $line_strong$; border-radius: 3px; min-height: 24px; min-width: 24px; }
QScrollBar::handle:hover { background: $gold_line$; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QDialog QSplitter::handle { background: $line$; }
QDialog QSlider::groove:horizontal { height: 4px; background: $line$; border-radius: 2px; }
QDialog QSlider::sub-page:horizontal { background: $gold$; border-radius: 2px; }
QDialog QSlider::handle:horizontal { background: $gold$; width: 12px; height: 12px; margin: -4px 0px; border-radius: 6px; }
QDialog QProgressBar { background: $deep$; border: 1px solid $line$; border-radius: 3px; }
QDialog QProgressBar::chunk { background: $gold$; }
QDialog QDialogButtonBox { button-layout: 0; }
QListView[appearance_role="navigation"] { background: $deep$; border: none; border-right: 1px solid $line$; border-radius: 0px; padding: 4px 0px; }
QListView[appearance_role="navigation"]::item { padding: 7px 14px; border: none; color: $text$; }
QListView[appearance_role="navigation"]::item:selected { background: $accent_selection$; color: $gold$; border-left: 3px solid $gold$; font-weight: 600; }
QTextBrowser[appearance_role="document"] { background: #0e1611; border: none; border-radius: 0px; padding: 14px 18px; }
QLineEdit[appearance_role="search"] { background: $ink$; border: 1px solid $gold_line$; border-radius: 6px; padding: 6px 10px; }
QLabel[appearance_role="caption"] { color: $dim$; font-family: "$mono$"; font-size: 10px; letter-spacing: 2px; }
QLabel[appearance_role="note"] { color: $dim$; font-size: 11.5px; }
)STYLE";

constexpr auto felt_hud = R"STYLE(
QFrame[appearance_role="instrument-panel"] { background: $deep$; border: none; border-top: 1px solid $gold_line_soft$; border-radius: 0px; }
QFrame[appearance_role="instrument-panel"] QLabel { color: $text$; font-family: "$mono$"; font-size: 12px; background: transparent; }
QFrame[appearance_role="instrument-panel"] QLabel[appearance_role="muted-value"] { color: $muted$; }
QFrame[appearance_role="instrument-panel"] QLabel[appearance_role="clock"] { color: $gold$; font-size: 17px; border-left: 1px solid $accent_divider$; padding-left: 10px; }
QFrame[appearance_role="instrument-panel"] QSlider::groove:horizontal { height: 4px; background: $line$; border-radius: 2px; }
QFrame[appearance_role="instrument-panel"] QSlider::sub-page:horizontal { background: $gold$; border-radius: 2px; }
QFrame[appearance_role="instrument-panel"] QSlider::handle:horizontal { background: $gold$; width: 10px; height: 14px; margin: -5px 0px; border-radius: 3px; }
QFrame[appearance_role="instrument-panel"] QSlider::handle:horizontal:focus { background: $gold_light$; }
QFrame[appearance_role="instrument-panel"] QProgressBar { background: $ink$; border: 1px solid $line$; border-radius: 3px; max-height: 6px; }
QFrame[appearance_role="instrument-panel"] QProgressBar::chunk { background: $gold$; }
)STYLE";

constexpr auto felt_overlay = R"STYLE(
QWidget { font-family: "$ui$"; }
QLabel { color: $text$; background: transparent; }
QCheckBox { color: $text$; spacing: 7px; background: transparent; }
QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid $muted$; border-radius: 3px; background: $deep$; }
QCheckBox::indicator:checked { background: $gold$; border-color: $gold$; }
QCheckBox::indicator:disabled { border-color: $muted_dim$; background: transparent; }
QComboBox, QSpinBox, QLineEdit { color: $text$; background: $ink$; border: 1px solid $line_strong$; border-radius: 5px; padding: 3px 6px; selection-background-color: $gold$; selection-color: $ink$; }
QComboBox:focus, QSpinBox:focus, QLineEdit:focus { border-color: $gold$; }
QComboBox QAbstractItemView { background: $deep$; color: $text$; selection-background-color: $inset$; selection-color: $gold_light$; }
QPushButton, QToolButton { background: $deep$; color: $text$; border: 1px solid $line_strong$; border-radius: 6px; padding: 4px 10px; }
QPushButton:hover, QToolButton:hover { border-color: $gold$; }
QPushButton:focus, QToolButton:focus { border: 1px dashed $gold$; }
QPushButton:checked, QToolButton:checked { background: $paper$; color: $paper_ink$; border-color: $paper$; }
QPushButton:disabled, QToolButton:disabled { color: $muted_dim$; border-color: $line$; background: transparent; }
QFrame[appearance_role="panel"], QFrame[appearance_role="panel"] { background: $deep_glass$; border: 1px solid $gold_line$; border-radius: 10px; }
QFrame[appearance_role="transparent"] { background: transparent; border: none; }
QFrame[appearance_role="transparent"] { background: transparent; border: none; }
QFrame { background: transparent; }
QLabel[appearance_role="caption"] { color: $accent_caption$; font-family: "$mono$"; font-size: 10px; letter-spacing: 2px; }
QSpinBox[appearance_role="figure"], QLineEdit[appearance_role="figure"] { background: transparent; color: $paper$; border: none; border-bottom: 2px solid $gold$; border-radius: 0px; font-family: "$mono$"; font-size: 54px; font-weight: 500; padding: 0px 0px 6px 0px; selection-background-color: $gold$; selection-color: $deep$; }
QSpinBox[appearance_role="figure"] { min-width: 120px; }
QSpinBox[appearance_role="figure"]:focus, QLineEdit[appearance_role="figure"]:focus { border-bottom-color: $gold_light$; }
QPushButton[appearance_role="primary"], QPushButton[appearance_role="primary"] { background: $gold$; color: $deep$; border: 1px solid $gold$; border-radius: 6px; font-size: 14px; font-weight: 600; padding: 9px 20px; }
QPushButton[appearance_role="primary"]:hover, QPushButton[appearance_role="primary"]:hover { background: $gold_light$; }
QPushButton[appearance_role="primary"]:focus, QPushButton[appearance_role="primary"]:focus { border: 1px dashed $deep$; }
QPushButton[appearance_role="primary"]:disabled { background: transparent; color: $muted_dim$; border-color: $line$; }
QPushButton[appearance_role="secondary"] { background: transparent; color: $text$; border: 1px solid $secondary_edge$; border-radius: 6px; font-size: 14px; padding: 9px 16px; }
QPushButton[appearance_role="secondary"]:hover { border-color: $gold$; }
QLabel[appearance_role="note"] { color: $muted$; font-size: 12px; }
QLabel[appearance_role="caption"] { color: $accent_stamp$; font-family: "$mono$"; font-size: 10px; letter-spacing: 2px; }
QLabel[appearance_role="negative-band"] { background: $negative_glass$; border-radius: 6px; padding: 7px 10px 6px 10px; min-width: 180px; }
)STYLE";

constexpr auto felt_paper = R"STYLE(
QWidget[appearance_role="paper-panel"] { background: $paper$; border: none; border-radius: 8px; padding: 14px 16px; }
QWidget[appearance_role="paper-panel"] QLabel { font-size: 14px; }
QDialog { background: $paper$; color: $paper_ink$; }
QWidget { color: $paper_ink$; font-family: "$ui$"; }
QLabel { color: $paper_ink$; background: transparent; font-size: 13.5px; }
QLabel[appearance_role="heading"] { font-size: 18px; font-weight: 600; padding: 2px 0px 12px 0px; border-bottom: 1px solid #dcd7c8; margin-bottom: 4px; }
QCheckBox { color: $paper_ink$; spacing: 10px; font-size: 13.5px; }
QCheckBox::indicator { width: 16px; height: 16px; border: 1.5px solid #8f9a91; border-radius: 4px; background: #ffffff; }
QCheckBox::indicator:checked { background: $table$; border-color: $table$; image: url("$check$"); }
QCheckBox:focus { color: $table$; }
QAbstractSpinBox, QLineEdit, QComboBox { background: #ffffff; color: $paper_ink$; border: 1px solid #cfc9b8; border-radius: 6px; padding: 6px 10px; font-size: 13.5px; selection-background-color: $table$; selection-color: $paper$; }
QAbstractSpinBox:focus, QLineEdit:focus, QComboBox:focus { border-color: $table$; }
QComboBox QAbstractItemView { background: #ffffff; color: $paper_ink$; selection-background-color: $card_recess$; selection-color: $paper_ink$; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 22px; border: none; background: transparent; }
QComboBox::down-arrow { image: url("$chevron$"); width: 10px; height: 6px; }
QFrame[appearance_role="segmented"] { background: $card_recess$; border: none; border-radius: 7px; }
QFrame[appearance_role="segmented"] QPushButton { background: transparent; color: #5d675f; border: none; border-radius: 5px; padding: 7px 6px; font-size: 13px; }
QFrame[appearance_role="segmented"] QPushButton:checked { background: #ffffff; color: $paper_ink$; font-weight: 600; }
QFrame[appearance_role="segmented"] QPushButton:focus { border: 1px dashed $table$; }
QPushButton { background: transparent; color: $paper_ink$; border: 1px solid #cfc9b8; border-radius: 6px; padding: 8px 14px; font-size: 13.5px; }
QPushButton:hover { border-color: $table$; }
QPushButton:focus { border: 1px dashed $table$; }
QPushButton:default, QPushButton[appearance_role="primary"] { background: $table$; color: $paper$; border: 1px solid $table$; font-weight: 600; padding: 10px 14px; }
QPushButton:disabled { color: #a8afa9; border-color: $card_recess$; }
QFrame[appearance_role="section-header"] { background: transparent; border: none; border-bottom: 1px solid #ddd8ca; }
QLabel[appearance_role="caption"] { font-family: "$mono$"; font-size: 10px; letter-spacing: 2px; color: #6b7a6f; }
QToolButton[appearance_role="close"] { background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 0px; }
QToolButton[appearance_role="close"]:focus { border: 1px dashed $table$; }
QFrame[appearance_role="rule"] { background: #ddd8ca; border: none; }
QCheckBox[appearance_role="switch"] { spacing: 0px; }
QCheckBox[appearance_role="switch"]::indicator { width: 38px; height: 22px; border: 1px solid transparent; border-radius: 11px; background: #cfc9ba; image: url("$knob_off$"); }
QCheckBox[appearance_role="switch"]::indicator:checked { background: $table$; image: url("$knob_on$"); }
QCheckBox[appearance_role="switch"]::indicator:disabled { background: #e4dfd2; }
QCheckBox[appearance_role="switch"]::indicator:focus { border: 1px dashed $paper_ink$; }
QAbstractSpinBox[appearance_role="stepper"] { padding: 0px; min-height: 30px; max-height: 30px; font-family: "$mono$"; font-size: 15px; }
QAbstractSpinBox[appearance_role="stepper"]::down-button { subcontrol-origin: padding; subcontrol-position: left; width: 30px; height: 30px; border: none; border-right: 1px solid #cfc9ba; }
QAbstractSpinBox[appearance_role="stepper"]::up-button { subcontrol-origin: padding; subcontrol-position: right; width: 30px; height: 30px; border: none; border-left: 1px solid #cfc9ba; }
QAbstractSpinBox[appearance_role="stepper"]::down-arrow { image: url("$minus$"); width: 12px; height: 12px; }
QAbstractSpinBox[appearance_role="stepper"]::up-arrow { image: url("$plus$"); width: 12px; height: 12px; }
QAbstractSpinBox[appearance_role="stepper"]::down-arrow:disabled, QAbstractSpinBox[appearance_role="stepper"]::up-arrow:disabled { image: none; }
QPushButton[appearance_role="info"] { background: transparent; color: #42513f; border: 1px solid #cfc9ba; border-radius: 6px; padding: 0px; font-family: "Noto Serif", Georgia, serif; font-size: 14px; font-weight: 700; }
QPushButton[appearance_role="info"]:focus { border: 1px dashed $table$; }
)STYLE";

// The forms a phone host keeps native (Yodau's stream, line and log forms,
// dialogs, menus) inside a Felt, Slate or Graphite kit scope: kit surfaces,
// hairlines, 44-48 px targets and accent states. Kit components paint
// themselves and subclass none of these types, so the rules never reach them.
// Sizes leave text to the application font, which follows the text scale.
constexpr auto touch_forms = R"STYLE(
.QLabel { color: $text$; background: transparent; }
QGroupBox { background: $surface$; color: $text$; border: 1px solid $line$; border-radius: 16px; margin-top: 30px; padding: 12px 12px 12px 12px; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 4px; top: 2px; padding: 0px; color: $label$; background: transparent; }
QGroupBox QGroupBox { background: transparent; border: none; border-top: 1px solid $line$; border-radius: 0px; margin-top: 30px; padding: 8px 0px 0px 0px; }
QGroupBox QGroupBox::title { left: 0px; top: 8px; }
QTabWidget::pane { border: none; background: transparent; top: 0px; }
QTabBar { background: transparent; qproperty-drawBase: 0; }
QTabBar::tab { background: transparent; color: $text$; border: 1px solid $line$; border-radius: 20px; min-height: 40px; padding: 0px 16px; margin: 0px 8px 12px 0px; }
QTabBar::tab:selected { background: $accent_soft$; color: $accent$; border-color: $accent$; }
QTabBar::tab:disabled { color: $disabled$; }
QLineEdit, QComboBox, QAbstractSpinBox { background: $raised$; color: $text$; border: 1px solid $line$; border-radius: 12px; padding: 0px 14px; selection-background-color: $accent$; selection-color: $on_accent$; }
QLineEdit:focus, QComboBox:focus, QAbstractSpinBox:focus { border-color: $accent$; }
QLineEdit:disabled, QComboBox:disabled, QAbstractSpinBox:disabled { color: $disabled$; background: $surface$; }
QComboBox::drop-down { border: none; width: 40px; }
QComboBox::down-arrow { image: url("$chevron_down$"); width: 16px; height: 16px; }
QComboBox QAbstractItemView { background: $raised$; color: $text$; border: 1px solid $line$; selection-background-color: $accent_soft$; selection-color: $text$; outline: none; padding: 4px; }
QComboBox QAbstractItemView::item { min-height: 48px; padding: 0px 12px; }
QPlainTextEdit, QTextEdit { background: $surface$; color: $text$; border: 1px solid $line$; border-radius: 12px; padding: 8px; selection-background-color: $accent$; selection-color: $on_accent$; }
QCheckBox, QRadioButton { color: $text$; background: transparent; spacing: 12px; }
QCheckBox::indicator, QRadioButton::indicator { width: 24px; height: 24px; border: 2px solid $muted$; background: transparent; }
QCheckBox::indicator { border-radius: 7px; }
QRadioButton::indicator { border-radius: 14px; }
QCheckBox::indicator:checked { background: $accent$; border-color: $accent$; image: url("$check_on_accent$"); }
QRadioButton::indicator:checked { border-color: $accent$; background: qradialgradient(cx: 0.5, cy: 0.5, radius: 0.5, fx: 0.5, fy: 0.5, stop: 0 $accent$, stop: 0.36 $accent$, stop: 0.44 transparent, stop: 1 transparent); }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border-color: $line$; }
QCheckBox:disabled, QRadioButton:disabled { color: $disabled$; }
QPushButton { background: transparent; color: $text$; border: 1px solid $line$; border-radius: 14px; padding: 0px 18px; font-weight: 600; }
QPushButton:pressed, QPushButton:checked { background: $raised$; }
QPushButton:default, QPushButton[appearance_role="primary"] { background: $accent$; color: $on_accent$; border-color: $accent$; }
QPushButton:disabled { color: $disabled$; border-color: $line$; background: transparent; }
QHeaderView { background: transparent; }
QHeaderView::section { background: transparent; color: $label$; border: none; border-bottom: 1px solid $line$; padding: 8px 10px; }
QTableCornerButton::section { background: transparent; border: none; }
QTableView, QListView, QTreeView { background: $surface$; alternate-background-color: $raised$; color: $text$; gridline-color: $line$; border: 1px solid $line$; border-radius: 12px; selection-background-color: $accent_soft$; selection-color: $text$; outline: none; }
QScrollBar:vertical { background: transparent; width: 6px; margin: 2px; }
QScrollBar:horizontal { background: transparent; height: 6px; margin: 2px; }
QScrollBar::handle:vertical, QScrollBar::handle:horizontal { background: $line_strong$; border-radius: 2px; min-height: 32px; min-width: 32px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QMenu { background: $raised$; color: $text$; border: 1px solid $line$; border-radius: 14px; padding: 6px; }
QMenu::item { min-height: 44px; padding: 0px 20px; border-radius: 10px; }
QMenu::item:selected { background: $accent_soft$; }
QMenu::item:disabled { color: $disabled$; }
QMenu::separator { height: 1px; background: $line$; margin: 6px 8px; }
QSlider::groove:horizontal { height: 6px; background: $line$; border-radius: 3px; }
QSlider::sub-page:horizontal { background: $accent$; border-radius: 3px; }
QSlider::handle:horizontal { background: $text$; width: 24px; height: 24px; margin: -9px 0px; border-radius: 12px; }
QProgressBar { background: $raised$; border: none; border-radius: 4px; color: $text$; text-align: center; }
QProgressBar::chunk { background: $accent$; border-radius: 4px; }
)STYLE";

constexpr auto slate_window = R"STYLE(
QMainWindow, QDialog { background: $canvas$; color: $text$; }
QWidget { font-family: "$ui$"; font-size: 12px; }
QMainWindow::separator { background: $separator$; width: 1px; height: 1px; }
QMainWindow::separator:hover { background: $focus$; }
QMenuBar { background: $toolbar$; color: $text$; border-bottom: 1px solid $separator$; padding: 1px 4px; }
QMenuBar::item { padding: 4px 8px; background: transparent; }
QMenuBar::item:selected { background: $raised$; }
QMenu { background: $control$; color: $text$; border: 1px solid $line$; padding: 4px; }
QMenu::item { padding: 5px 24px 5px 24px; border-radius: 2px; }
QMenu::item:selected { background: $focus$; color: $on_primary$; }
QMenu::item:disabled { color: $disabled_text$; }
QMenu::separator { height: 1px; background: $line$; margin: 4px 6px; }
QToolBar { background: $toolbar$; border: none; border-bottom: 1px solid $separator$; padding: 6px 8px; spacing: 6px; }
QToolBar::handle { image: none; width: 0px; }
QToolBar QToolButton { background: $toolbar$; color: $muted$; border: 1px solid $raised$; border-radius: 2px; padding: 4px 10px; }
QToolBar QToolButton:hover { border-color: $focus$; }
QToolBar QToolButton:checked { background: $raised$; color: $text$; border-color: $line$; }
QDockWidget { color: $text$; }
QDockWidget::title { background: $control$; padding: 6px 8px; text-align: left; }
QDockWidget::close-button, QDockWidget::float-button { subcontrol-position: top right; background: transparent; border: none; padding: 0px; }
QDockWidget::float-button { right: 20px; }
QDockWidget > QWidget { background: $control$; }
QStatusBar { background: $toolbar$; color: $muted$; border-top: 1px solid $separator$; }
QLabel { color: $text$; background: transparent; }
QGroupBox { background: transparent; color: $text$; border: 1px solid $line$; border-radius: 3px; margin-top: 9px; padding: 12px 8px 8px 8px; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top center; padding: 0px 6px; color: $text$; background: $control$; }
QPushButton { background: $raised$; color: $text$; border: 1px solid $line$; border-radius: 2px; padding: 5px 10px; }
QPushButton:hover { border-color: $focus$; }
QPushButton:focus { border-color: $focus$; }
QPushButton:pressed, QPushButton:checked { background: $focus$; color: $on_primary$; border-color: $focus$; }
QPushButton:disabled { background: $control$; color: $disabled_text$; border-color: $raised$; }
QToolButton { background: transparent; color: $text$; border: 1px solid transparent; border-radius: 2px; padding: 3px; }
QToolButton:hover { border-color: $line$; }
QToolButton:checked { background: $focus$; color: $on_primary$; }
QLineEdit, QComboBox, QAbstractSpinBox, QPlainTextEdit, QTextEdit { background: $surface$; color: $text$; border: 1px solid $line$; border-radius: 2px; padding: 4px 8px; selection-background-color: $focus$; selection-color: $on_primary$; }
QLineEdit:focus, QComboBox:focus, QAbstractSpinBox:focus { border-color: $focus$; }
QLineEdit:disabled, QComboBox:disabled, QAbstractSpinBox:disabled { color: $disabled_text$; border-color: $raised$; }
QComboBox::drop-down { border: none; width: 18px; }
QComboBox QAbstractItemView { background: $control$; color: $text$; border: 1px solid $line$; selection-background-color: $focus$; selection-color: $on_primary$; outline: none; }
QPlainTextEdit, QTextEdit, QTextBrowser { background: $surface$; border-color: $line$; font-family: "$mono$"; font-size: 12px; }
QCheckBox, QRadioButton { color: $text$; background: transparent; spacing: 7px; padding-right: 6px; }
QCheckBox::indicator { width: 12px; height: 12px; border: 1px solid $line$; background: $surface$; border-radius: 2px; }
QRadioButton::indicator { width: 11px; height: 11px; border: 1px solid $line$; background: $surface$; border-radius: 6px; }
QCheckBox::indicator:checked { background: $focus$; border-color: $focus$; }
QRadioButton::indicator:checked { border-color: $focus$; background: qradialgradient(cx: 0.5, cy: 0.5, radius: 0.5, fx: 0.5, fy: 0.5, stop: 0 $focus$, stop: 0.48 $focus$, stop: 0.52 $surface$, stop: 1 $surface$); }
QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: $focus$; }
QCheckBox:focus, QRadioButton:focus { color: $focus$; }
QTabWidget::pane { border: none; border-top: 1px solid $line$; background: transparent; top: -1px; }
QTabBar::tab { background: transparent; color: $muted$; padding: 6px 16px; border: 1px solid transparent; border-bottom: none; border-top-left-radius: 2px; border-top-right-radius: 2px; }
QTabBar::tab:selected { background: $raised$; color: $text$; border-color: $line$; }
QTabBar::tab:hover { color: $text$; }
QHeaderView::section { background: $control$; color: $muted$; border: none; border-bottom: 1px solid $line$; padding: 5px 8px; }
QTableCornerButton::section { background: $control$; border: none; }
QTableView, QListView, QTreeView { background: $surface$; alternate-background-color: $canvas$; color: $text$; gridline-color: $raised$; border: 1px solid $line$; selection-background-color: $selection$; selection-color: $text$; outline: none; }
QScrollArea { background: transparent; border: none; }
QDockWidget QScrollArea > QWidget, QDockWidget QScrollArea > QWidget > QWidget { background: $control$; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0px; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0px; }
QScrollBar::handle:vertical, QScrollBar::handle:horizontal { background: $line$; border-radius: 2px; min-height: 24px; min-width: 24px; }
QScrollBar::handle:hover { background: $focus$; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QSlider::groove:horizontal { height: 4px; background: $line$; border-radius: 2px; }
QSlider::sub-page:horizontal { background: $focus$; border-radius: 2px; }
QSlider::handle:horizontal { background: $text$; border: 2px solid $focus$; width: 10px; height: 10px; margin: -5px 0px; border-radius: 7px; }
QProgressBar { background: $surface$; border: 1px solid $line$; border-radius: 2px; color: $text$; text-align: center; }
QProgressBar::chunk { background: $success_fill$; }
QSplitter::handle { background: $separator$; }
QToolTip { background: $control$; color: $text$; border: 1px solid $focus$; padding: 4px; }
QScrollArea[appearance_role="canvas"] > QWidget, QScrollArea[appearance_role="canvas"] > QWidget > QWidget { background: $canvas$; }
QWidget[appearance_role="viewport"] { background: $surface$; color: $text$; border: 1px solid $line$; }
)STYLE";
} // namespace shared_ui::qt::detail
#endif
