#ifndef SHARED_UI_QT_STATUS_STRIP_HPP
#define SHARED_UI_QT_STATUS_STRIP_HPP

#include "shared_ui/qt/status_badge.hpp"

#include <QFrame>
#include <QList>
#include <QString>

#include <optional>

class QLabel;
class QProgressBar;
class QSlider;

namespace shared_ui::qt {
namespace status_strip_detail {
    class instrument_label;
    class tape_slider;
}

/// Explicit presentation data, independent of the accessible/plain-text label.
/// secondary is a de-emphasized continuation (for example a denominator).
/// An indicator communicates only the state supplied by the host.
struct status_field {
    QString caption;
    QString value;
    QString secondary;
    std::optional<status_kind> indicator = {};
    friend bool operator==(const status_field&, const status_field&) = default;
};

enum class status_strip_variant { classic, instruments };

/// Measured status, progress, control readout/slider and trailing label. The
/// host owns every value, range, enabled/visible state and signal connection.
/// Like any container, it accepts apply_presentation() and independent scopes;
/// choosing a variant does not choose a material or change control semantics.
class status_strip : public QFrame {
    Q_OBJECT
public:
    explicit status_strip(QWidget* parent = nullptr);
    void set_variant(status_strip_variant variant);

    [[nodiscard]] status_strip_variant variant() const { return variant_; }

    // Plain text is used by Classic and accessibility. Instrument fields are
    // never inferred from it. Empty fields deliberately use the plain label.
    void
    set_status(const QString& text, const QList<status_field>& fields = {});
    void
    set_readout(const QString& text, const QList<status_field>& fields = {});
    [[nodiscard]] const QList<status_field>& status_fields() const;
    [[nodiscard]] const QList<status_field>& readout_fields() const;

    [[nodiscard]] QLabel* status_label() const;
    [[nodiscard]] QLabel* readout_label() const;
    [[nodiscard]] QLabel* trailing_label() const;
    [[nodiscard]] QSlider* control_slider() const;
    [[nodiscard]] QProgressBar* progress_bar() const;

private:
    status_strip_detail::instrument_label* status_;
    status_strip_detail::instrument_label* readout_;
    QLabel* trailing_;
    status_strip_detail::tape_slider* slider_;
    QProgressBar* progress_;
    status_strip_variant variant_ = status_strip_variant::classic;
};
} // namespace shared_ui::qt
#endif
