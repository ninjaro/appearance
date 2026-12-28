#ifndef SHARED_UI_QT_TOOLBAR_PRESENTATION_HPP
#define SHARED_UI_QT_TOOLBAR_PRESENTATION_HPP

class QAction;
class QToolBar;

namespace shared_ui::qt {
enum class toolbar_variant { labelled, compact };
enum class toolbar_icon { action, play, pause };

/// Decorates the existing native toolbar in place. Qt retains docking,
/// orientation, overflow, action order, menus and action/button lifetimes.
/// Repeated calls update one toolbar-owned attachment; no replacement widget.
/// The primary action keeps its label in Compact and receives kit emphasis.
void set_toolbar_presentation(
    QToolBar& toolbar, toolbar_variant variant, QAction* primary = nullptr
);

/// Optional kit-only glyph. The host supplies semantic state explicitly;
/// translated action text is never parsed. QAction::icon() and menus retain
/// the original native icon. `action` removes this presentation hint.
void set_toolbar_icon(QAction& action, toolbar_icon icon);
} // namespace shared_ui::qt
#endif // SHARED_UI_QT_TOOLBAR_PRESENTATION_HPP
