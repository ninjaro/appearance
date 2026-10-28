#ifndef SHARED_UI_TOOLBAR_PRESENTATION_P_HPP
#define SHARED_UI_TOOLBAR_PRESENTATION_P_HPP
class QToolBar;
class QToolButton;
class QSize;

namespace shared_ui::qt::detail {
// Captured before scoped CSS polishes a Qt-created toolbar button. The toolbar
// attachment must not mistake Appearance's touch minimum for a native one.
inline constexpr auto toolbar_original_minimum
    = "appearance_toolbar_original_minimum";
// Existing 62px content target, measured by Qt with the current padding/style.
QSize toolbar_touch_minimum(const QToolButton& button);
// Refresh only an explicitly configured toolbar; never attach implicitly.
void refresh_toolbar(QToolBar& toolbar);
}
#endif
