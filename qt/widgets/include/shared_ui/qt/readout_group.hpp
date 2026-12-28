#ifndef SHARED_UI_QT_READOUT_GROUP_HPP
#define SHARED_UI_QT_READOUT_GROUP_HPP

#include "shared_ui/qt/material.hpp"

#include <QList>
#include <QString>
#include <QWidget>

#include <optional>

namespace shared_ui::qt {
/// Emphasis the host gives a value. The component maps it to colour and never
/// derives it from the value itself.
enum class readout_tone { normal, accent, negative, warning };

/// Freshness of a group or of one value, as the host reports it.
enum class readout_freshness { live, loading, stale };

/// One host-supplied value. An unavailable item draws a dash and its detail
/// (the host's reason) instead of inventing a value. Values and details are
/// plain text; the list variant wraps them, so a value may have several lines.
struct readout_item {
    QString label;
    QString value;
    QString unit;
    QString detail;
    readout_tone tone = readout_tone::normal;
    bool available = true;
    /// This value's own freshness where values age independently (e.g. two
    /// delivery paths); unset follows the group.
    std::optional<readout_freshness> freshness = {};
    friend bool operator==(const readout_item&, const readout_item&) = default;
};

/// Compact metric strip, tiles, or dense inspector list (Yodau
/// diagnostics, desktop only).
enum class readout_variant { strip, tiles, list };

/// Detailed shows each item's detail line where the variant has room.
enum class readout_density { concise, detailed };

[[nodiscard]] presentation_support
readout_variant_support(readout_variant variant);

[[nodiscard]] bool
readout_variant_available(readout_variant variant, platform_profile profile);

/// @p requested where @p profile offers it, else the strip.
[[nodiscard]] readout_variant
resolve_readout_variant(readout_variant requested, platform_profile profile);

class readout_cell;

/// A group of labelled values presented as one component. The host decides
/// which values exist, whether they are fresh and whether they may be shown;
/// the group decides only how they are drawn. Each value is a focusable item
/// whose accessible name carries its full label, also when labels are hidden
/// or elided. Disable the widget to draw it disabled.
///
/// The list variant is an inspector: a value that does not fit beside its
/// label, or has several lines, wraps below it, and values and details can be
/// made selectable so they can be copied. The group grows in height for its
/// width; a host showing it in a small panel puts it in a scroll area.
class readout_group final : public QWidget {
    Q_OBJECT
public:
    explicit readout_group(QWidget* parent = nullptr);
    ~readout_group() override;

    void set_items(const QList<readout_item>& items);

    [[nodiscard]] const QList<readout_item>& items() const { return items_; }

    /// The requested variant; variant() is what @p profile allows.
    void set_variant(readout_variant variant);

    [[nodiscard]] readout_variant requested_variant() const {
        return requested_variant_;
    }

    [[nodiscard]] readout_variant variant() const;

    void set_presentation(
        material value, platform_profile profile,
        const material_context& context = {}
    );
    [[nodiscard]] material presentation_material() const;

    [[nodiscard]] platform_profile profile() const { return profile_; }

    [[nodiscard]] const material_tokens& tokens() const { return tokens_; }

    void set_labels_visible(bool visible);

    [[nodiscard]] bool labels_visible() const { return labels_visible_; }

    void set_density(readout_density density);

    [[nodiscard]] readout_density density() const { return density_; }

    // @p stale_note is the host's age text (e.g. "4 s") shown in the tag.
    void
    set_freshness(readout_freshness freshness, const QString& stale_note = {});

    [[nodiscard]] readout_freshness freshness() const { return freshness_; }

    /// Shown, dashed, when the host supplies no items.
    void set_empty_text(const QString& text);

    /// Accessible name of the group; items name themselves.
    void set_group_name(const QString& name);

    /// Heading drawn above the items (an inspector section); also the
    /// accessible name unless set_group_name gives one.
    void set_title(const QString& title);

    [[nodiscard]] const QString& title() const { return title_; }

    /// List variant: values and details become selectable plain text, and the
    /// focusable item is the value text itself (keyboard selection included).
    void set_text_selectable(bool selectable);

    [[nodiscard]] bool text_selectable() const { return selectable_; }

    /// One focusable widget per item, in focus order.
    [[nodiscard]] QList<QWidget*> item_widgets() const;
    /// Plain text drawn for item @p index's value and detail, as shown.
    [[nodiscard]] QString shown_value(qsizetype index) const;
    [[nodiscard]] QString shown_detail(qsizetype index) const;
    /// Items whose label is visible but drawn shortened at the current width.
    [[nodiscard]] int elided_label_count() const;

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

    [[nodiscard]] bool hasHeightForWidth() const override { return true; }

    [[nodiscard]] int heightForWidth(int width) const override;

signals:
    /// The drawn presentation changed (variant, layout, elision).
    void presentation_changed();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    friend class readout_cell;

    struct frame_metrics {
        int left;
        int top;
        int right;
        int bottom;
        int gap;
    };

    void rebuild();
    void refresh(bool restyle_cells = true);
    [[nodiscard]] frame_metrics metrics() const;
    [[nodiscard]] int tag_height() const;
    [[nodiscard]] QFont title_font() const;
    [[nodiscard]] int title_height() const;
    [[nodiscard]] QString shown_title() const;
    /// Places the cells in @p width (or only measures when @p apply is false)
    /// and returns the content height.
    [[nodiscard]] int arrange(int width, bool apply) const;
    [[nodiscard]] QString tag_text() const;
    [[nodiscard]] QColor shade(const QColor& color) const;

    QList<readout_item> items_;
    QList<readout_cell*> cells_;
    QWidget* tag_ = nullptr;
    material_tokens tokens_;
    material_context context_;
    material material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    readout_variant requested_variant_ = readout_variant::strip;
    readout_density density_ = readout_density::concise;
    readout_freshness freshness_ = readout_freshness::live;
    QString stale_note_;
    QString empty_text_;
    QString title_;
    QString group_name_;
    bool labels_visible_ = true;
    bool selectable_ = false;
    int last_elided_ = 0;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_READOUT_GROUP_HPP
