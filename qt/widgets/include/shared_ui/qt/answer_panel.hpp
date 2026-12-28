#ifndef SHARED_UI_QT_ANSWER_PANEL_HPP
#define SHARED_UI_QT_ANSWER_PANEL_HPP

#include <QAbstractButton>
#include <QFrame>
#include <QList>
#include <QPointer>
#include <QString>

class QBoxLayout;
class QLabel;
class QStackedLayout;

namespace shared_ui::qt {
enum class answer_variant { numeric, chips };
enum class answer_feedback_variant { classic, stamp };

/// Widgets and meaning come from the host. Adding them transfers Qt ownership
/// to the panel, without changing values, validators, ranges or connections.
struct answer_widgets {
    QLabel* caption = nullptr;
    QWidget* editor
        = nullptr; // QLineEdit/QAbstractSpinBox, never converted to double
    QList<QWidget*> commands;
    QLabel* feedback_heading = nullptr;
    QLabel* feedback = nullptr;
    QWidget* proceed = nullptr;
};

struct answer_step {
    QPointer<QAbstractButton> button;
    int direction = 0;
    bool emphasized = false;
};

/// Already formatted by the host: no arithmetic, correctness or range policy.
struct answer_feedback_field {
    QString label;
    QString value;
};

/// Answer/feedback composition, independent of domain values and submission.
/// Accepts apply_presentation() like an ordinary scoped container. The host
/// selects the page, controls permissions, and decides whether to move this
/// same panel into a compact fallback window. No implicit commands or renders.
class answer_panel final : public QFrame {
    Q_OBJECT
public:
    explicit answer_panel(QWidget* parent = nullptr);
    /// Configure once; the supplied editor can subsequently be replaced.
    void set_widgets(const answer_widgets& widgets);
    void set_editor(QWidget* editor);
    void set_steps(const QList<answer_step>& steps);
    /// Validation/correction content is host owned; the panel places it.
    void add_notice(QWidget* notice);
    void set_variants(answer_variant answer, answer_feedback_variant feedback);
    void show_feedback(bool visible);
    /// Empty hides the band. Two fields show a submitted/reference stamp;
    /// strings are escaped and never interpreted as numbers or markup.
    void set_feedback_fields(const QList<answer_feedback_field>& fields);
    /// Allocated host area, not the panel's own minimum/layout feedback loop.
    void set_available_area(const QSize& area);

    [[nodiscard]] QWidget* step_area() const { return steps_; }

    [[nodiscard]] QLabel* feedback_band() const { return band_; }

protected:
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    friend class presentation_scope;
    void restyle();
    void refresh_band();
    void tab_order();
    QWidget* prompt_;
    QWidget* feedback_;
    QWidget* steps_;
    QLabel* band_;
    QStackedLayout* pages_;
    QBoxLayout* prompt_layout_;
    QBoxLayout* row_;
    QBoxLayout* step_row_;
    QBoxLayout* commands_;
    QBoxLayout* feedback_layout_;
    QPointer<QLabel> caption_;
    QPointer<QWidget> editor_;
    QPointer<QLabel> heading_;
    QPointer<QLabel> message_;
    QPointer<QWidget> proceed_;
    QList<QPointer<QWidget>> command_widgets_;
    QList<answer_step> step_buttons_;
    QList<answer_feedback_field> fields_;
    QSize area_;
    int notices_ = 0;
    answer_variant variant_ = answer_variant::numeric;
    answer_feedback_variant feedback_variant_
        = answer_feedback_variant::classic;
    bool configured_ = false;
    bool had_desktop_scope_ = false;
    bool restyling_ = false;
};
} // namespace shared_ui::qt
#endif // SHARED_UI_QT_ANSWER_PANEL_HPP
