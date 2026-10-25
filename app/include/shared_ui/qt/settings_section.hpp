#ifndef SHARED_UI_QT_SETTINGS_SECTION_HPP
#define SHARED_UI_QT_SETTINGS_SECTION_HPP

#include "shared_ui/qt/material.hpp"

#include <QList>
#include <QString>
#include <QWidget>
#include <optional>

class QFormLayout;
class QStyleOptionGroupBox;
class QLabel;

namespace shared_ui::qt {
// A titled group of labelled rows: a System group frame, Felt's paper rules
// card or a Slate inspector block. The host supplies the fields and decides
// ranges and validity; the section shows the errors it is given, as text
// under the row and in the field's accessible description.
class settings_section final : public QWidget {
    Q_OBJECT
public:
    explicit settings_section(
        const QString& title = {}, QWidget* parent = nullptr
    );

    void set_title(const QString& title);

    [[nodiscard]] QString title() const { return title_; }

    // Adds @p field (reparented into the owned field area) under a label;
    // returns the row index.
    int add_row(const QString& text, QWidget* field);
    // An unlabelled spanning row, sharing the same error/visibility contract.
    int add_full_width_row(QWidget* field);

    [[nodiscard]] int row_count() const {
        return static_cast<int>(rows_.size());
    }

    [[nodiscard]] QWidget* field(int row) const;
    [[nodiscard]] QLabel* label(int row) const;
    [[nodiscard]] QLabel* error_label(int row) const;
    // Field, caption and any error hide together, without changing values or
    // enablement. Unknown fields are ignored.
    void set_field_visible(QWidget* field, bool visible);
    // Full-width input forms; paired controls retain their natural extent.
    // Both arrangements wrap long rows using the native Qt form layout.
    void set_fields_expanding(bool expanding);

    // Empty @p message clears the row's error.
    void set_row_error(int index, const QString& message);
    [[nodiscard]] QString row_error(int index) const;

    // A muted closing line, e.g. where further settings live.
    void set_footnote(const QString& text);

    void set_presentation(
        material value, platform_profile profile,
        const material_context& context = {}
    );
    [[nodiscard]] material presentation_material() const;
    // Whether fields should draw on Felt's paper card.
    [[nodiscard]] bool on_card() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    struct row {
        QLabel* label;
        QWidget* field;
        QLabel* error;
        QString description;
        QString tooltip;
        QString style_sheet;
        bool invalid = false;
        bool visible = true;
    };

    int append_row(const QString& text, QWidget* field, bool full_width);
    void restyle();
    void restyle_error(row& r) const;
    [[nodiscard]] QStyleOptionGroupBox native_option() const;

    QString title_;
    QLabel* title_label_ = nullptr;
    QLabel* footnote_ = nullptr;
    QWidget* body_ = nullptr;
    QFormLayout* form_ = nullptr;
    std::optional<bool> expanding_;
    QList<row> rows_;
    material material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    material_tokens tokens_;
    material_context context_;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_SETTINGS_SECTION_HPP
