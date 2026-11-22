Shared UI
=========

Shared UI (the ``appearance`` workspace project) is the Qt Widgets presentation
library behind Appearance: reusable components, the materials they are drawn
in, and a standalone Studio that exercises them without any host application.
It provides Qt Widgets components, an Appearance Editor and a separate Studio.
Chess uses the shared Widgets controls in its application shell while retaining
its QML gameplay scene; this library is not a QML theme engine.
No component owns game rules, stream processing or workspace layout.

All presentation implementation lives under ``app/``: ``app/widgets`` owns
``qt:qt`` and its tests, ``app/graphics`` owns optional ``graphics:qt`` and its
tests, and ``app/studio`` owns ``studio:app``. These are independent artifacts,
not a nonvisual core. ``app/demo`` owns ``demo:demo``, the small runnable
``mvp``: it demonstrates settings rows, validation and accessibility through the
public Widgets API. ``mvp --check`` exercises that API without a visible window.
Public include paths and library target identities are unchanged.
The basic Widgets visitor/SDK does not require Rasterflow; Graphics requires its
declared Core Widgets and Rasterflow closure. Studio and tests are developer
selections and do not enter the ordinary library install or application payload.

Hosts own what components mean, when they are available and what a user's
choice does to application state. Shared UI owns only how supported
components are presented.

Adaptive surfaces measure without changing child minimum sizes. Compact Android
controls retain a 48 by 48 logical-pixel target; when their home is smaller, the
same trigger moves to the nearest containing ancestor. Use the attachment's
``trigger()`` accessor rather than assuming its QWidget parent. Closing an active
compact dialog restores its owning window; closing a background dialog does not
activate that window. Compound settings rows leave aggregate minimum sizes to
Qt's layout while applying touch minima to the individual controls.

Contents
--------

``shared_ui/qt/story_controls.hpp``
    Warm page, rounded action and picture/caption choice controls adapted from
    the existing Chess presentation. Hosts provide pixels, text, selection and
    commands. There is no game, asset registry or image cache in these controls.

``shared_ui/qt/flow_layout.hpp``
    The wrapping layout formerly private to Studio, now consumed by Studio and
    Chess. Geometry, right-to-left ordering and item/widget cleanup stay shared.

``shared_ui/qt/material.hpp``
    ``platform_profile`` (desktop Qt, desktop KDE, Android) and ``material``
    (System, Felt, Slate). ``materials_for`` lists what a profile offers —
    Slate is desktop-only — and ``resolve_material`` degrades a saved choice a
    profile does not offer to System. ``tokens_for`` returns the colours, faces
    and radius a material gives components: System reads them from the
    supplied ``QPalette`` and the platform fonts and installs no style sheet;
    Felt and Slate use the values of the Kcuckoounter and Yodau kits.
    ``type_scale`` is 1.25 on Android. ``register_material_fonts`` registers the
    bundled faces from provider data or an explicit directory, and ``contrast_ratio``/``flatten`` back the
    Studio's contrast checks.

``shared_ui/qt/presentation.hpp``
    ``apply_presentation(widget, presentation, surface)`` applies an explicit
    material, platform profile and optional host context to one widget subtree.
    Surfaces are window, paper, overlay and instruments; they do not select a
    host screen or layout. One ``presentation_scope`` is reused per root.
    Repeated changes replace decoration; they do not accumulate stylesheets.
    Scope roots are containers, including ``status_strip``, ``answer_panel`` and ``editor_panel``.
    Owned painted components (action groups, readouts, settings sections and
    micro-controls) and the Appearance Editor use their ``set_presentation``
    API and are rejected as scope roots.
    Their private widgets, including late-created children, remain opaque to
    ancestor styling. Nested scopes remain independent, including Native previews inside a kit
    window. Destruction of a root retires its scope; explicitly deleting a scope
    restores its previous local stylesheet, palette and font, and returns owned
    components to the enclosing presentation (Native when there is none).
    Creating a second scope for the same root is rejected.

    ``presentation_for`` and ``material_for`` read the nearest scope. An explicit
    material argument to ``material_for`` supports decorative variants inside a
    Native window. ``set_presentation_role`` assigns reusable roles (primary,
    caption, heading, segmented, canvas, viewport, panel) without changing object
    names, actions, focus or host state. Roles and late-created children are
    refreshed after layout; shared components keep control of their internals.
    Signed-step buttons and numeric figures have dedicated decoration helpers;
    the host supplies their sign, emphasis and available extent.

    Felt's window, panel, inset, paper and status colours and Slate's window,
    toolbar, dock and input hierarchy are defined here together with component
    tokens. ``material_context.felt_surface`` is a host-owned colour, never a
    palette-selection policy. Optional overlay surface/text/input colours retain
    a host's coloured controls in an otherwise Native window. The overlay
    triple is used only when all three colours are valid. A plain Native
    scope installs no theme stylesheet, follows the current application palette
    and font, and preserves explicit pre-scope root overrides. It does not set
    an application-wide palette, font or Qt style. Desktop window treatments
    are not applied to Android; existing Android components retain their own
    platform-aware presentation.

    An explicit Android scope supplies touch geometry for ordinary QPushButton,
    QToolButton, QSpinBox, QComboBox, QCheckBox, QSlider and QToolBar controls.
    It uses the active Qt style and palette, not a desktop material imitation.
    Control-local, selector-isolated QSS supplies padding, indicator/arrow
    extents and role emphasis only;
    minimum sizes are saved and restored separately because Qt stylesheet
    unpolish can otherwise erase an explicit host minimum. Ordinary targets are
    at least 48 logical pixels; a host's explicit maximum size takes precedence.
    Primary, secondary, compact and inline-info button roles retain the existing
    content extents plus padding. Scope changes and deletion restore local host
    geometry, including later observable host edits. Root stylesheet, palette and
    font updates remain host-owned. No QApplication style or global sheet is set.
    Late children and nested scopes follow the same ownership boundary.

``shared_ui/qt/image_carousel.hpp``
    ``image_carousel`` presents a circular window of host-provided images.
    ``set_image_provider(count, callback)`` resets the source and navigation;
    the callback receives an index and logical display size, and returns a
    DPR-tagged QPixmap or null while an asynchronous image is unavailable.
    The host calls ``refresh_images`` on completion, owns source identity,
    cancels obsolete work and prevents stale source delivery. No image service,
    decoder, full-resolution cache or domain artwork is owned by the component.

    ``set_visible_range``, ``set_minimum_item_width``, ``set_item_spacing`` and
    ``set_item_size`` (aspect ratio) configure adaptive geometry. The selected
    minimum count/width remain real constraints; a host must select values
    appropriate to its available space. A short collection can repeat images
    to fill the configured window, preserving circular presentation; demand
    indices are always unique. Empty collections hide images and disable
    navigation; one image disables navigation. ``set_images`` instead retains
    the supplied originals because there is no provider to reload them.

    ``visible_item_indices`` excludes optional neighbouring demand;
    ``requested_item_indices`` includes it when ``set_prefetch_adjacent`` is
    enabled (the default). Provider display-pixmap retention is bounded by that
    window plus at most two neighbours. Disabling prefetch evicts neighbours;
    enabling it announces demand and loads them on the next refresh/navigation.
    Geometry, DPI and provider changes invalidate display pixels. A null result
    remains retryable. Providers and accessibility callbacks may replace data
    or destroy the carousel; retired callback results are discarded.

    ``demand_changed`` announces settled logical dimensions and also hide/show
    transitions. Logical indices remain queryable while hidden; the host checks
    ``isVisible()`` to withdraw asynchronous requests. Supply semantic names
    through ``set_item_accessible_name_provider``; descriptions include position
    and total. Navigation buttons keep the stable object names
    ``carousel_previous_button`` and ``carousel_next_button``. Tab/Space and
    directional keys operate the buttons; RTL mirrors direction and arrows.
    The enclosing presentation scope supplies native/material styling and
    Android touch geometry. An independent ``apply_presentation`` scope can be
    applied directly to the carousel. No global palette or style is installed.

``shared_ui/qt/readout_group.hpp``
    ``readout_group`` presents host-supplied values (label, value, unit,
    detail, tone, availability) as a metric strip,
    tiles, or a dense inspector list (Yodau diagnostics; not offered on
    Android, which falls back to the strip while keeping the request). Labels
    can be hidden, details shown, and the group marked loading or stale with
    a host-supplied age; stale is shown by a tag and dashed borders, not
    colour alone. Unavailable values draw a dash and the host's reason,
    muted unless the host marks the item negative: a missing observation is
    not a failure. Every value is a focusable item whose accessible name carries its full label,
    also when the label is hidden or elided; elided labels keep the full text
    in a tooltip. The group reports ``QAccessible::Grouping``, lays out
    right-to-left, and each instance keeps its own presentation state.
    A value may carry its own freshness when values age independently (two
    delivery paths of one stream): a value older than its group gets a
    dashed leading edge and ", stale" in its accessible name. An optional
    title heads the group and names it. The list variant is an inspector:
    values and details are plain-text labels, a value with several lines or
    one that does not fit beside its label wraps below it (the label then
    wraps across the full row instead of eliding), and
    ``set_text_selectable`` makes them selectable by mouse and keyboard, the
    value itself then being the focusable item. ``shown_value`` and
    ``shown_detail`` report what is drawn. The group grows in height for its
    width; a host puts it in its own scroll area.
    ``set_items`` compares every presentation field, including unit, tone and
    item freshness. An unchanged list does no work. Existing positional cells
    are reused; unchanged label text retains its selection and focus when
    another item or a non-text presentation field changes. The host supplies
    availability and freshness without duplicating item comparison logic.

``shared_ui/qt/status_strip.hpp``
    ``status_strip`` composes status, preparation progress, a labelled native
    slider and a trailing label. Classic uses native plain-text labels;
    Instruments draws explicit ``status_field`` captions, values, secondary
    continuations and optional ``status_kind`` indicators. The host supplies
    both the readable/accessibility text and fields; no string is parsed for
    colons, spaces, units or denominators. An empty field list deliberately
    draws the supplied plain text, including errors.

    Measurement and placement use the same prospective width. Separators
    tighten before fields wrap; oversized translated fields wrap without
    elision. Hidden controls consume no layout space. The original native
    slider keeps keyboard, focus, accessible-name and range semantics, with
    its instrument tape mirrored for RTL/inverted presentation. Updates and
    variant changes retain all child widgets.

    Apply a normal presentation scope to the strip or let it inherit its
    container. Variant selection does not select a material. Each host owns
    ranges, values, steps, tick intervals, progress, visibility, commands and
    clock formatting. There is no game dependency, timer or global theme.
    Kcuckoounter uses this component for both desktop HUD variants. Its Qt
    shell hides the trailing clock in Classic; KDE retains its native clock
    in both variants. The host supplies its chosen table colour to Felt.

``shared_ui/qt/action_group.hpp``
    ``action_group`` presents host-owned ``QAction`` s as labelled buttons,
    pills (a Felt/Slate kit form; System keeps native labelled buttons) or a
    compact form (icon-only where an icon exists, short text otherwise). The
    host keeps enablement, checked state and shortcuts. Actions that do not
    fit — and, in the compact form, icon-less ``QAction::LowPriority`` ones —
    move to a "More actions" menu, so every visible action stays reachable;
    ``overflow_changed`` reports moves. A host with its own fallback (a
    crowded slot that opens its controls in a window) sets
    ``action_overflow::host``: every visible action stays a button and the
    minimum size is the full extent. One action can be marked primary
    (Felt's gold Start/Pause, its paper pill). Groups lay out as a row or a
    column (an edge rail); labelled buttons can show their action's icon;
    ``set_compact_text`` keeps a short scope beside an icon whose meaning is
    ambiguous ("All"). Compact buttons show their description on keyboard
    focus as well as hover, outside the layout. Each button follows its
    action, is named by its text, takes ``<action name>_button`` as object
    name, is never narrower than its style draws it, and shows a checked
    action selected (Felt paper, Slate accent, the platform's own). The kits
    recolour action icons to the material's text. The group is a
    ``QAccessible::ToolBar``; touch profiles get 48 dp buttons. System
    installs no style sheet.
    Runtime action changes recompute the button form, size hints, parent
    geometry and overflow without replacing the buttons or host actions.
    Removing an icon restores text presentation; System uses the action's
    original icon. Accessibility names continue to follow the full action text.

    ``set_toolbar_style(true)`` supplies flat native toolbar controls with
    32px desktop/48px Android targets, 20px icons and strong focus. It keeps
    the existing material and variant. Full ``QAction::text`` names the
    command; ``iconText`` supplies its short visible text, and ``whatsThis``
    supplies an accessible description (rich help is converted to plain text).
    Yodau's real stream cells use this form. Desktop cells use the existing
    overflow menu; the Android branch explicitly retains inline host overflow
    policy and touch targets. Desktop fixture tests do not establish device
    acceptance.

``shared_ui/qt/toolbar_presentation.hpp``
    ``set_toolbar_presentation`` decorates an existing QToolBar or KToolBar in
    place. Qt retains docking, orientation, overflow, action order, menus and
    button lifetimes. The host supplies labelled/compact presentation and an
    optional primary QAction, which retains its label and receives the material's
    primary decoration. Custom QWidgetAction contents remain host-owned.

    Action changes, additions and removals refresh the native buttons without
    replacing actions or changing shortcuts. Compact icon buttons expose their
    descriptions on keyboard focus without expanding the toolbar. An icon-less
    action keeps its text. The existing presentation scope supplies material,
    palette and font changes; returning to System restores the action's original
    icon and the toolbar's native icon size. Unconfigured toolbars are untouched.

    ``set_toolbar_icon`` optionally supplies an explicit play/pause glyph for a
    kit's primary action. It never parses translated text or modifies the
    QAction's source icon, so native menus retain their icons. The host owns
    command semantics and supplies this hint when its state changes. The
    attachment is owned by the native toolbar, with state bounded by current
    actions. There is no replacement toolbar widget or global theme state.

``shared_ui/qt/answer_panel.hpp``
    ``answer_panel`` composes a host-owned numeric editor, caption, step buttons,
    commands and feedback. ``set_widgets`` transfers Qt ownership once;
    ``set_editor`` replaces the current editor without deleting or rewriting the
    retired widget. ``add_notice`` places host-owned validation/correction text.
    QLineEdit and QAbstractSpinBox keep their values, validators, ranges,
    connections and accessibility metadata. No floating-point stepper or number
    conversion is used. The host connects steps and submission commands and
    decides their availability.

    Numeric and chip variants use Native stacked, Felt inline or Felt ring
    arrangements. ``set_available_area`` takes the host's allocated area for
    figure sizing, without feeding the panel's own minimum back into the choice.
    ``show_feedback`` selects the host-requested page. Classic and stamp feedback
    share the supplied labels and proceed control. Two already-formatted
    ``answer_feedback_field`` values provide a Felt stamp band; text is escaped,
    never parsed as arithmetic or correctness. Empty fields hide the band.

    The panel accepts a normal ``apply_presentation`` scope and follows palette,
    font and material changes. It restores editor focus when chip controls
    disappear, retains tab order and handles Return on step buttons without
    repeating actions. Hosts retain cross-panel navigation, Check/Skip/Continue
    policy and the decision to move the same panel into a compact window.
    Kcuckoounter uses it with its legacy QSpinBox and signed 64-bit QLineEdit.
    The Android profile keeps numeric presentation without desktop chip/ring
    decoration; desktop tests do not establish device acceptance.

``shared_ui/qt/settings_section.hpp``
    ``settings_section`` presents host fields using the native Qt form's
    long-row wrapping. System frames are drawn by the active Qt/KDE style;
    Felt uses paper and Slate an inspector block. Fields keep their identity,
    values, enablement and label buddies inside an owned presentation scope.
    ``add_row`` pairs a label and field; ``add_full_width_row`` spans the form.
    ``set_fields_expanding`` explicitly chooses expanding inputs or compact
    controls, otherwise the material supplies its default. Native fonts and
    spacing follow the active platform style.

    ``add_control<Control>`` constructs a concrete native control with a stable
    identity, accessible caption and row. Hosts still set ranges, options,
    values, validation and callbacks. Button controls carry their own captions.
    ``add_inline_row`` places existing compound fields together on desktop and
    vertically on the Android profile. ``add_message`` creates wrapping plain
    guidance. Android rows stack their captions and use 48 dp control targets;
    returning to desktop restores existing minimum heights. Concrete host forms
    may derive from the section to bind domain state without another wrapper.
    Help supplied to ``add_control`` becomes its tooltip and accessible
    description; clearing validation restores that guidance. These owned painted
    forms use ``set_presentation`` directly, or inherit from a containing scope.
    Installing a second container scope on the same component is rejected.

    ``set_row_error`` presents only the host's plain-text validation result,
    with readable material colours, invalid-field decoration and an accessible
    description. Clearing it restores the previous local stylesheet, tooltip
    and description; changing material does not discard the error. Repeated
    identical results do no work. ``set_field_visible`` hides the entire row
    including any error without changing its value or enablement. The error
    label is available for stable host metadata. The section reports
    ``QAccessible::Grouping`` named by its title. Yodau uses it for optional
    source names and processing-budget controls; uniqueness, file discovery,
    ranges and processing policy remain entirely in Yodau.

``shared_ui/qt/editor_panel.hpp``
    ``editor_panel`` is presentation around the host's existing draft widget,
    with a plain or closable header and a native OK/Cancel footer. Escape,
    close and buttons emit requests. The component has no settings model,
    validation, commit, persistence or automatic acceptance behavior.

    ``place_in`` measures the panel against a host-supplied rectangle and
    alignment. If it cannot fit, it moves the same panel into one owned
    dialog, preserving the draft and child focus. Repeated calls do not
    recreate the editor or move it back inline. The footer follows the
    content's existing tab order in native Qt button order. ``detached`` lets
    the host supply window metadata; ``dismiss`` hides and retires the window
    without synchronously discarding the draft. Parent destruction and direct
    panel deletion reclaim the owned window. Kcuckoounter uses this for its
    staged card/drawer/sill settings, with its own phase restrictions,
    card/legend clearance and acceptance/rejection policy. Classic modal and
    inline fields retain their existing host implementations.

    ``set_scrollable`` makes only the body scroll while the header and command
    footer remain available. The same draft and its focus chain are retained.

``shared_ui/qt/adaptive_surface.hpp``
    ``adaptive_surface`` hosts one existing widget inline or in a temporary
    native dialog. It measures active controls before committing geometry;
    overflowing content exposes an accessible compact trigger. The host supplies
    visible content, opening permission, title, description and preferred input.
    An optional live opening predicate rechecks host eligibility at activation;
    cached display state alone cannot bypass it.
    It never clones a draft, executes a command or decides whether edits commit.

    Compact windows retain the same content through resizing and restore its
    parent on Close/Escape. Focus returns to the trigger or visible preferred
    input. Presentation contexts follow material changes while open; explicit
    nested scopes remain independent. Home/content destruction retires the owned
    window safely. ``editor_panel`` uses the same mechanism in immediate-window
    mode, retaining its existing host-decided draft-retirement semantics.
    Kcuckoounter supplies gameplay-phase permission and command/input state.
    Android hosts retain inline behavior; desktop tests do not imply device
    acceptance.

``shared_ui/qt/status_badge.hpp``
    ``status_badge`` communicates a supplied outcome (positive, negative,
    warning, progress, neutral, live) with text plus an icon or a dashed edge,
    never colour alone; ``status_colors_for`` gives each kind's colours, all
    of which keep 4.5:1 text contrast in every material.

``shared_ui/qt/micro_controls.hpp``
    ``stepper`` is − value + around a host-bounded number: one tab stop,
    arrows (mirrored right-to-left), Page and Home/End keys, wheel while
    focused, ends disabled at the bounds, accessible as a spin box whose value
    is the shown figure. ``toggle_switch`` is an on/off ``QAbstractButton``;
    System draws the platform check box, the kits a track and knob. Desktop
    controls are 26 px and touch controls separate 48 dp targets
    (``control_extent``). Both can draw on Felt's paper card.

``shared_ui/qt/glyphs.hpp``
    The generic glyph set (chevron, check, cross, info, warning, plus, minus,
    more, pause, progress, dot, expand) drawn from one 16-unit stroke set and
    recoloured per material: ``paint_glyph`` and ``glyph_icon``.

``shared_ui/qt/appearance_model.hpp``
    ``appearance_model`` holds one host's presets, explicit per-component
    overrides and their editing lifecycle. The host declares component
    families (supported), reports whether each is available and visible —
    neither removes it from the editor — and loads and stores the state.
    ``choose_preset`` clears available recognized overrides and can be undone; ``dirty``,
    ``mark_saved`` and ``revert`` back Save and Cancel. Saved values a host or
    profile does not offer degrade to the preset's choice, are reported by
    ``fallbacks`` and stay stored until the user picks another; entries for
    families the host does not declare are kept. Overrides of unavailable
    families are refused. ``to_variant``/``from_variant`` convert for the
    host's own storage and ignore malformed values; ``preference_scope`` keeps
    desktop Qt, desktop KDE and Android selections apart. The model owns no
    storage and applies nothing.

``shared_ui/qt/appearance_editor.hpp``
    ``appearance_editor`` is the host-integrated Appearance window over a
    host's ``appearance_model``: header (who opened it, which profile, what it
    does not touch), preset cards, the component list with each family's
    preset/override badge, current variant and visibility, a preview the host
    builds from real components, the variant cards with "Preset default"
    first, and an optional host settings panel shown for convenience. Notices
    cover an undoable preset change, saved choices that fell back, a live
    trial (Revert/Keep), a trial the host reports unsafe, and a failed save
    (Copy details/Cancel/Retry). ``commit_style::save_cancel`` gives
    Reset/Cancel/Try/Save (Kcuckoounter); ``commit_style::dialog`` gives
    Defaults/Cancel/Apply/OK (Yodau, Chess Tales). The editor only emits
    ``trial_requested``, ``trial_reverted``, ``save_requested`` and
    ``finished``; the host stores, applies and answers with ``report_saved``
    or ``report_save_failed``. Escape reverts a trial or cancels a dialog.
    Cards and rows are radio buttons (arrow keys, screen readers). Below
    900 px the columns stack; on the Android profile the editor becomes a
    phone flow — stacked presets, a component list whose rows open a detail
    screen with a Back button, and touch-sized Cancel/Apply.

``shared_ui/qt/fonts.hpp``
    ``register_fonts`` adds font files (asset paths or Qt resources) to the
    application font database, once per path; empty, missing or unreadable
    paths are skipped. ``first_family`` returns the first wanted family the
    database knows, compared case-insensitively, or the platform's
    general/fixed family. Font database calls belong to the GUI thread after
    the application object exists.

``shared_ui/qt/style_sheet.hpp``
    ``apply_style_tokens`` fills ``$name$`` placeholders of a Qt style-sheet
    template in one pass. Replacement values are not scanned again, a token
    cannot consume a longer one that shares its prefix, and unknown
    placeholders stay as written, so declaration order never matters.
    ``mix_colors`` blends two colours channel-wise and ``css_rgba`` formats a
    colour with an alpha for style sheets.

``shared_ui/qt/icons.hpp``
    ``themed_icon`` returns the first candidate found in the desktop icon
    theme, else a standard pixmap of the application style. Android builds
    skip theme lookup by design. ``tinted_icon`` redraws an icon's shape in
    one colour, so a platform glyph stays visible on a kit's dark surface.

Host consumers
--------------

Kcuckoounter presents each table slot's Details, Swap, Copy and Copy all —
``QAction`` s the slot owns, with their checked state, enablement and
handlers — through ``action_group``: Classic as labelled buttons with icons,
the Icon rail as a compact column with "All" kept beside its icon, Labelled
pills with Details as the primary pill, ``action_overflow::host`` so a
crowded slot keeps opening its own compact window. Its Felt chrome maps to
the Felt material with the table colour as surface; native chrome maps to
System, which has no pill form. Yodau's desktop Processing readout dock shows
three ``readout_group`` inspector sections (active stream, GUI observations,
effective policy) with per-path freshness and selectable text; its window
style maps Native to System and Slate to Slate. Both hosts keep their
commands, data, sampling, persistence, dock and slot layout.

Studio
------

``appearance_studio`` (``app/studio/``) is the standalone component Studio. It
links only the library and feeds stand-in content that follows the hosts'
actual contracts (the "Sample host" switch); no host code is imported. The
session sample is Kcuckoounter's Session HUD captions (status, score, pickup
interval, time) and its slot commands; the stream sample is Yodau's GUI
observations (input and processed-result delivery, retained summary, policy
targets) — no decoder, detector or pipeline rates — and its stream-cell
controls. Captions and checks say which forms a host really uses and which
are proposals (for example tiles, a stale HUD, status badges for answer
feedback, or Yodau's stream-cell controls, which Yodau still draws itself).
The catalogue selects one of the implemented components —
readout group, action group, settings section, status feedback, stepper and
switch, and the Appearance editor — and lists proposals without a consumer,
which are not selectable. The editor page plays two stand-in hosts: one with
Kcuckoounter's nine desktop families and Classic/Quiet/Felt defaults
(Save/Try, a convenience panel) and one with Yodau's Native/Slate window
style and its readout dock (dialog buttons, a hidden Logs family). Its
previews are the real shared components, and say so where a host still
draws a choice itself. There Error makes the host fail saves, Stale loads an
obsolete saved choice and Disabled makes the live trial unsafe.
The toolbar picks the platform profile and material; the stage shows the real
component on a synthetic host surface at the chosen available width (a
360 dp phone frame for the Android simulation, which is labelled as not
being Android acceptance); the inspector varies the states that component
has (normal, focused, disabled, and where meaningful loading, stale, error,
empty), label length (short, long, German), direction, and for the readout
labels and density. Checks under the stage are computed from the live
component: WCAG contrast, focus order, elision and overflow, profile
fallbacks, touch sizes, and whether a KDE profile is actually running under
KDE.

``appearance_studio --scenario profile=android,material=felt,variant=tiles``
starts in a given scenario (keys: ``component``, ``profile``, ``material``,
``variant``, ``actions``, ``sample``, ``state``, ``length``, ``dir``,
``width``, ``labels``, ``density``), and ``--screenshot out.png`` saves the laid-out window and exits,
which works under ``QT_QPA_PLATFORM=offscreen``.

Resources
---------

``assets/brand/fonts`` bundles the Latin subsets used by the materials —
Archivo and JetBrains Mono (Felt), Noto Sans and DejaVu Sans Mono (Slate) —
with their licences (SIL OFL 1.1; DejaVu's Bitstream Vera licence). Shared
check, chevron, stepper, switch and close SVGs are under ``assets/brand``.
``install_assets`` distributes them under ``share/shared_ui/assets`` with the
licences. ``material_resource_path`` and default ``register_material_fonts``
resolve only provider resources: ``:/shared_ui/``, a same-prefix installation,
then platform shared-data locations. Installed font families take precedence;
loading a kit must not replace a platform face used by Native windows. The Qt
artifact declares Core, Gui, Widgets and Svg; SVG image-format support is needed
for its decorative control assets. A custom SDK prefix must expose its
``share`` directory through ``XDG_DATA_DIRS`` on Linux, or supply an explicit
provider font directory to ``register_material_fonts``. Hosts do not maintain
copies. Missing fonts fall back to platform families; failed loads can be retried.
The data must accompany the provider in an installed distribution; a static
library alone does not contain these assets. No package-publication or device
acceptance is implied by a developer build. Card sets, logos, stream media and
other domain content remain host-owned.

Boundary
--------

Hosts keep their domain state, the decision which components, variants and
materials they support, and their own appearance preferences and storage.
Components never infer permissions or invent values: what exists, whether it
is fresh and whether it may be shown comes from the host. Extraction follows
real host demand; a single real host or independent component-test benefit
can justify it, the Studio alone cannot.

Packaging
---------

The installed ``shared_ui`` package exports ``shared_ui::qt__qt``, a static
library linking Qt Core, Gui and Widgets. The Studio and the QtTest target are
separate executables and are not required by consumers. Package configuration
is generated from the authored artifact manifest.

Configuration and lifecycle contracts
-------------------------------------

A platform profile constrains presentation. System uses the actual Qt style and
palette, including a KDE-provided Qt style when installed; selecting the KDE
profile alone does not install KDE integration. Felt and Slate remain distinct
materials. ``material_context.felt_surface`` accepts a host-selected table colour
and derives Felt's panel and readable text without changing domain behaviour.
Pass the same context to the related components.

Families declare supported options; availability and visibility are independent.
``appearance_option.support`` constrains profiles and materials. The typed
``readout_variant_support`` and ``action_variant_support`` helpers are also used
by the actual widgets. Incompatible cards are disabled; runtime widgets retain
their requested variant and resolve a supported presentation. Hosts must use
these constraints when declaring those options, rather than infer compatibility
from family availability.

An optional family with ``family_role::material`` declares System/Felt/Slate
using their ``material_id`` values. There may be one such family. Presets include
its choice alongside component choices; explicit overrides use the same state
map. Without this family the host supplies the material. The resolved preset
must be supported on the profile; unavailable or unknown raw selections remain
stored and reported as fallbacks. A material override may make a saved variant
unavailable; a safe available variant is shown without rewriting the saved one.
Choosing a preset or resetting clears only recognized, currently available
overrides. Explicitly choosing an option or its preset default replaces that
family's retained choice. Undo restores the complete pre-preset state.
The host stores each profile separately using ``preference_scope``.

``save_requested(id, state)`` submits an immutable snapshot. Reply with the same
editor-local ID using ``report_saved(id)`` or ``report_save_failed(id, ...)``.
The host persists and applies that exact snapshot, with a receiver lifetime safe
for asynchronous completion. Only one save is outstanding; repeated Save/Apply
is refused, but editing remains possible. An acknowledgment changes the saved
baseline, never newer edits. OK closes only if no newer edits remain. Stale
replies are ignored. A failed save keeps edits, restores any live trial, and
permits retry. Closing/Cancel while a save is outstanding is refused until the
host reports its outcome; destroying a parent does not cancel host-owned I/O.
Keep one model per host storage scope and await the pending outcome before
loading a different scope into it.

A trial is reverted on Cancel, Escape, hiding, closing, destruction, model
retirement, loss of trial permission or save failure. A successful save ends the
trial because the host has accepted and applied the submitted state. Trial
reversion restores the host's last accepted look, not arbitrary newer edits.
Hosts must connect rollback with a lifetime that outlives the editor.

A preview factory returns a new unparented widget (ownership transfers to the
editor) or reuses its current preview. Widgets owned elsewhere and parent cycles
are refused. Model, profile, material, palette and style changes invalidate the
preview; call ``invalidate_preview()`` when relevant host state changes.
``set_host_panel`` likewise takes ownership of an unparented widget; replacement
or removal deletes it. Hosts retain domain responsibility, not widget ownership.
These widgets are only edited on the GUI thread.

Validation boundary
-------------------

The library, Studio and Qt tests are separate artifacts. The visitor root builds
only the library and mandatory production dependencies; developer artifacts use
the independent generated graph. The installed target exposes Qt Core, Gui and
Widgets and its owned public headers, never Studio or QtTest dependencies.

Desktop Qt offscreen tests exercise interactions, palette/font changes, RTL,
focus, disabled states and logical DPR rendering. Android is a touch-profile
simulation, not device acceptance. Native KDE, platform screen readers, physical
high-DPI displays, Android lifecycle and actual host persistence remain separate
integration acceptance. Existing application visual variants are not retired by
this library's limited component catalogue.

Optional Rasterflow graphics
---------------------------

The separate ``graphics:qt`` artifact exports
``shared_ui::graphics__qt`` (library ``shared_ui_graphics_qt``). Its dependencies
are ``shared_ui::qt__qt`` and ``rasterflow::qt__qt``. It is not a dependency of
the Core artifact. Build/install a Core-only SDK for Rasterflow-free consumers;
a Core+Graphics SDK deliberately imports Rasterflow. One selected SDK prefix
and one Rasterflow provider must supply a consumer's complete graph. There is
no runtime plugin or package-component switch that removes dependencies from an
already selected full SDK. Canonical full-distribution/source-SDK preparation
includes declared distribution companions, including Graphics; use an explicitly
selected Core build when that companion is unwanted.

``shared_ui/graphics/qt/raster_image_binding.hpp``
    ``raster_image_binding(service)`` borrows an externally owned Rasterflow
    ``image_service`` on its owner thread. All calls and destruction belong to
    that same thread; do not move an active binding between threads. The host
    supplies a source handle registered with that service. No path acquisition,
    source registration, SVG interpretation, worker, scheduler or master cache
    is implemented here.

    ``set_target(raster_image_target)`` atomically sets source, element ID,
    optional source-coordinate viewport, logical size, DPR, priority, deadline
    and expected-use hint. Times use the supplied service's monotonic clock.
    Physical demand is ``ceil(logical * DPR)`` with checked finite positive DPR
    and integer overflow rejection. Empty size/source withdraws the primary
    image. An empty element ID explicitly requests the whole document; a named
    element never requests the other elements or a complete catalogue.

    ``image()`` borrows only Rasterflow's strict target-coverage result; it does
    not retain pixels or permit a smaller cached master as a quality fallback.
    ``status()`` preserves native preparing, pending, ready, missing, failed and
    resource-constrained outcomes. ``changed`` notifies current pixels or status;
    it delivers no old image payload. Query the current target after notification.
    Source replacement uses the native consumer's current intent; reentrant
    changes/destruction cannot publish an obsolete submission afterward.
    Native input rejection (for example a foreign service handle) raises its
    validation error and restores the previous binding intent. Already-known
    missing elements use explicit native inspection demand rather than an invalid
    raster submission, preserving Missing during resize/reopen without a document
    fallback or invented pixels.

    ``set_prefetch`` accepts explicit physical-pixel native image requests with
    ``required=false``. It rejects required entries rather than changing their
    meaning. ``set_active(false)`` withdraws both primary and speculative demand;
    destruction retires this consumer only. A retired service is reported as
    failed/unavailable and is never recreated. The binding does not withdraw an
    independent preparation obligation established by the host's registration.

    After service retirement, setters retain local presentation
    intent and notify observers without submitting even an empty native demand.
    ``image()`` stays empty and ``status()`` stays unavailable, including while
    hidden or after choosing another source. Geometry and request-shape errors
    remain errors, with inactive geometry still deferred until activation.
    Native source affinity/admission cannot be revalidated once
    the service is gone; retaining a handle is not admission or rebinding to
    another service. Create a new binding explicitly for a new service lifetime.

``shared_ui/graphics/qt/svg_image_view.hpp``
    ``svg_image_view(service, parent)`` owns a binding, display geometry and
    visibility. ``set_source(handle, element, viewport)`` preserves its current
    size/DPR. ``binding()`` lets the host set priority/deadline and prefetch;
    the view owns logical dimensions, DPR and active state. Hide withdraws demand;
    show restores it. Resize, content-margin and DPI changes update physical
    demand. The view neither parses nor rasterizes SVG.

    ``set_fit`` accepts Qt's aspect-ratio modes; ``set_alignment`` honours RTL.
    ``set_placeholder`` supplies optional host presentation while pixels are
    unavailable. Otherwise loading/error text uses the current scoped material
    and native palette. Set an accessible name using QWidget's ordinary API;
    the accessible description reports current availability/reason. System stays
    native; incoming artwork is not recoloured by a material. The view retains
    only its host placeholder, not delivered QImages or a display-pixmap cache.

    ``paint_raster_image`` shares fit/alignment for a host's existing custom
    canvas without adding a child widget. The host owns its destination rectangle,
    clipping, composition and domain fallback. The helper changes no painter
    style or clipping and never creates demand during painting.

Custom canvases and image providers
    ``raster_physical_size(logical, dpr)`` shares the binding's checked
    ``ceil(logical * DPR)`` conversion. Empty logical dimensions return an empty
    physical size; invalid DPR and overflowing dimensions are rejected. Rasterflow
    still owns size buckets, admission and residency.

    ``raster_image_covers(image, logical, dpr)`` applies Rasterflow's existing
    strict fitted-size coverage rule to current bytes. Image DPR metadata does
    not substitute for sufficient physical pixels. ``raster_image_pixmap``
    returns a fitted, smooth, display-sized and DPR-tagged pixmap only when
    coverage is sufficient; otherwise it returns null. Neither function retains
    images, submits demand, chooses sources or authorizes quality fallback.
    Pixmap conversion belongs to the GUI thread with a live QApplication.

    Compose an existing ``image_carousel`` provider with ``raster_image_pixmap``
    and the host's accepted image lookup. The carousel keeps its existing bounded
    display pixmaps; there is no second graphics carousel or master-image cache.
    A custom canvas can instead paint the borrowed QImage directly with
    ``paint_raster_image``, keeping its own geometry and scene transforms.

Decorated item scenes
---------------------

``shared_ui/qt/item_scene.hpp`` is part of the base Qt artifact. It accepts
transient presentation facts and borrowed QImages, with no application-domain
or Rasterflow dependency. ``item_geometry_for`` measures the safe region for a
finite layout angle between 0 and 90 degrees, reserving item jitter up to 3.5
degrees. Invalid geometry produces an empty region. Frame variants and labels
never change image-demand geometry.

``paint_item_scene`` composes Classic, Thin or Piping frames, material-aware
shadows and paper, transformed images or text, underlays, annotations, notches
and legends. ``item_scene_layer`` permits separate frame/content painting while
preserving the caller's painter state. Images and localized labels are supplied
by the host; no source selection, image cache, scheduler or domain model is
created. The host remains responsible for information visibility, image quality,
accessibility descriptions, random transforms and the lifetime of its state.

Scene transitions and control overlays
--------------------------------------

``shared_ui/qt/scene_transition.hpp`` supplies a non-interactive visual layer,
one native-style timeline, rectangle/rotation sampling, clipping and separate
frame/content composition. The caller approves paths and provides a stable
ordered cohort of native surfaces and their canvases. No placement algorithm,
application identities, commands, images or resource scheduling are owned here.

``reset`` installs a cohort at its endpoints. ``transition`` accepts new paths
for that same cohort, preserving sampled angles on interruption. Native controls
are projected from ``sample().frame`` in ``frame_changed``; content can move
independently along ``sample().content``. The caller keeps any typed orientation
and resize operations together. Renderer callbacks receive index, logical size,
angle and layer, and can use ``paint_item_scene`` with current visual facts.
They should paint without entering an event loop or executing application commands.

The layer stays below native controls and does not take focus or mouse events.
Borrowed canvas painting is suppressed only during content motion. ``complete``
settles at the endpoint, while ``cancel`` stops without discarding the cohort.
``clear`` releases the callback/cohort and restores ordinary canvas painting;
call it before destroying domain state captured by the renderer. Invalid paths,
foreign widgets or unannounced cohort changes are rejected before retargeting.
Hidden/disabled animation finishes immediately. Hosts retain animation eligibility;
Android defaults to immediate presentation.

``shared_ui/qt/control_overlay.hpp`` composes a supplied action group and content
panel, with row/column arrangements, secondary commands and material-aware primary
placement. It owns Qt composition, not command availability or persistence.
Repeated unchanged arrangements preserve layout items and focus. Compose it with
the existing ``adaptive_surface`` for inline/dialog overflow; it does not create
another hosting or draft-transaction system.
