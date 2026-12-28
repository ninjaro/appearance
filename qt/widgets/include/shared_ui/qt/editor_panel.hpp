#ifndef SHARED_UI_QT_EDITOR_PANEL_HPP
#define SHARED_UI_QT_EDITOR_PANEL_HPP

#include <QFrame>
#include <QPointer>

class QDialog;
class QDialogButtonBox;
class QLabel;
class QToolButton;
class QScrollArea;
class QVBoxLayout;

namespace shared_ui::qt {
class adaptive_surface;
enum class editor_header { plain, closable };

/// Presentation for a host-owned draft. OK/Cancel/Escape only emit requests;
/// the host alone validates, commits, rejects and ends its editing session.
/// It is a normal scoped presentation container, with no transaction model.
class editor_panel final : public QFrame {
    Q_OBJECT
public:
    explicit editor_panel(QWidget* parent = nullptr);
    ~editor_panel() override;
    void set_heading(const QString& text, const QString& help = {});
    void set_header_style(editor_header style);
    /// Takes widget ownership. Replacing content deletes the old widget later.
    void set_content(QWidget* content);
    /// The same draft and footer, with only the body scrolling. Toggling this
    /// never replaces the draft or changes accept/cancel policy.
    void set_scrollable(bool enabled);

    [[nodiscard]] QWidget* content() const { return content_; }

    [[nodiscard]] QLabel* heading_label() const { return heading_; }

    [[nodiscard]] QFrame* header_widget() const { return header_; }

    [[nodiscard]] QToolButton* close_button() const { return close_; }

    [[nodiscard]] QDialogButtonBox* buttons() const { return buttons_; }

    [[nodiscard]] QDialog* detached_window() const;

    // Measures before placement. A draft that does not fit moves once into a
    // separate window with this panel's windowTitle, retaining widget/focus
    // identity. Further calls never recreate it or force it inline again.
    void
    place_in(const QRect& available, Qt::Alignment alignment = Qt::AlignCenter);
    /// Hides and retires the owned window; never applies or deletes the draft
    /// synchronously. The host may still read it before deleting the panel.
    void dismiss();

signals:
    void accept_requested();
    void cancel_requested();
    /// Before showing a new owned window, e.g. for host window metadata.
    void detached(QDialog* window);

protected:
    bool event(QEvent* event) override;

private:
    friend class presentation_scope;
    void restyle();
    QPointer<QWidget> home_;
    QPointer<QWidget> content_;
    QPointer<adaptive_surface> hosting_;
    QVBoxLayout* column_;
    QFrame* header_;
    QLabel* heading_;
    QToolButton* close_;
    QDialogButtonBox* buttons_;
    QScrollArea* scroll_ = nullptr;
    QMargins native_margins_;
    int native_spacing_;
};
} // namespace shared_ui::qt
#endif
