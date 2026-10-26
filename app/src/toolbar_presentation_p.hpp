#ifndef SHARED_UI_TOOLBAR_PRESENTATION_P_HPP
#define SHARED_UI_TOOLBAR_PRESENTATION_P_HPP
class QToolBar;

namespace shared_ui::qt::detail {
// Refresh only an explicitly configured toolbar; never attach implicitly.
void refresh_toolbar(QToolBar& toolbar);
}
#endif
