#include "shared_ui/qt/settings_section.hpp"

#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/style_sheet.hpp"
#include "shared_ui/qt/touch_kit.hpp"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QBoxLayout>
#include <QEvent>
#include <QFormLayout>
#include <QLabel>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionGroupBox>
#include <QVBoxLayout>

namespace shared_ui::qt {
namespace {
    void touch_height(QWidget& widget, bool touch) {
        // The body's scope already owns native controls' reversible geometry.
        // Capturing its active touch minimum here would make it permanent.
        if (touch
            && widget.property("appearance_touch_applied_sheet").isValid())
            return;
        constexpr auto key = "appearance_touch_minimum_height";
        if (touch) {
            if (!widget.property(key).isValid())
                widget.setProperty(key, widget.minimumHeight());
            widget.setMinimumHeight(std::max(48, widget.property(key).toInt()));
        } else if (widget.property(key).isValid()) {
            widget.setMinimumHeight(widget.property(key).toInt());
            widget.setProperty(key, {});
        }
    }

    QAccessibleInterface* section_factory(const QString& key, QObject* object) {
        if (key == QLatin1String("shared_ui::qt::settings_section"))
            if (auto* widget = qobject_cast<QWidget*>(object))
                return new QAccessibleWidget(widget, QAccessible::Grouping);
        return nullptr;
    }

    void ink(QWidget* widget, const QColor& color) {
        QPalette palette = widget->palette();
        palette.setColor(QPalette::WindowText, color);
        palette.setColor(QPalette::Text, color);
        palette.setColor(
            QPalette::Disabled, QPalette::WindowText,
            widget->parentWidget()->palette().color(
                QPalette::Disabled, QPalette::WindowText
            )
        );
        widget->setPalette(palette);
    }
} // namespace

settings_section::settings_section(const QString& title, QWidget* parent)
    : QWidget(parent) {
    static const bool factory_installed
        = (QAccessible::installFactory(section_factory), true);
    Q_UNUSED(factory_installed);
    auto* column = new QVBoxLayout(this);
    column->setSpacing(10);
    title_label_ = new QLabel(this);
    column->addWidget(title_label_);
    body_ = new QWidget(this);
    form_ = new QFormLayout(body_);
    form_->setContentsMargins(0, 0, 0, 0);
    form_->setHorizontalSpacing(12);
    form_->setVerticalSpacing(4);
    form_->setRowWrapPolicy(QFormLayout::WrapLongRows);
    column->addWidget(body_);
    footnote_ = new QLabel(this);
    footnote_->setWordWrap(true);
    footnote_->hide();
    column->addWidget(footnote_);
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    set_title(title);
}

void settings_section::set_title(const QString& title) {
    title_ = title;
    setAccessibleName(title);
    restyle();
}

int settings_section::add_row(const QString& text, QWidget* field) {
    return append_row(text, field, false);
}

int settings_section::add_full_width_row(QWidget* field) {
    return append_row({}, field, true);
}

int settings_section::add_inline_row(
    const QString& text, const QList<QWidget*>& fields
) {
    auto* area = new QWidget;
    auto* compound_layout = new QBoxLayout(QBoxLayout::LeftToRight, area);
    compound_layout->setContentsMargins(0, 0, 0, 0);
    for (auto* field : fields)
        compound_layout->addWidget(field);
    if (!fields.isEmpty())
        area->setFocusProxy(fields.constFirst());
    compound_layout->addStretch();
    compounds_.append(area);
    return append_row(text, area, text.isEmpty());
}

QLabel* settings_section::add_message(const QString& text) {
    auto* message = new QLabel(text);
    message->setTextFormat(Qt::PlainText);
    message->setWordWrap(true);
    add_full_width_row(message);
    return message;
}

int settings_section::append_row(
    const QString& text, QWidget* field, const bool full_width
) {
    const int index = static_cast<int>(rows_.size());
    auto* label = new QLabel(text, body_);
    label->setBuddy(field);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    auto* error = new QLabel(body_);
    error->setWordWrap(true);
    error->setTextFormat(Qt::PlainText);
    error->hide();
    field->setParent(body_);
    if (full_width)
        form_->addRow(field);
    else
        form_->addRow(label, field);
    form_->addRow(error);
    form_->setRowVisible(index * 2 + 1, false);
    label->setVisible(!text.isEmpty());
    rows_.append({ label, field, error, {}, {}, {}, false, true });
    if (field->accessibleName().isEmpty())
        field->setAccessibleName(text);
    restyle();
    return index;
}

QWidget* settings_section::field(const int index) const {
    return index >= 0 && index < rows_.size() ? rows_[index].field : nullptr;
}

QLabel* settings_section::label(const int index) const {
    return index >= 0 && index < rows_.size() ? rows_[index].label : nullptr;
}

QLabel* settings_section::error_label(const int index) const {
    return index >= 0 && index < rows_.size() ? rows_[index].error : nullptr;
}

void settings_section::set_field_visible(QWidget* field, const bool visible) {
    for (qsizetype i = 0; i < rows_.size(); ++i) {
        row& r = rows_[i];
        if (r.field != field)
            continue;
        if (r.visible == visible)
            return;
        r.visible = visible;
        form_->setRowVisible(static_cast<int>(i) * 2, visible);
        r.label->setVisible(visible && !r.label->text().isEmpty());
        form_->setRowVisible(static_cast<int>(i) * 2 + 1, visible && r.invalid);
        return;
    }
}

void settings_section::set_fields_expanding(const bool expanding) {
    expanding_ = expanding;
    restyle();
}

void settings_section::set_row_error(const int index, const QString& message) {
    if (index < 0 || index >= rows_.size())
        return;
    row& r = rows_[index];
    if (r.error->text() == message)
        return;
    if (!r.invalid && !message.isEmpty()) {
        r.description = r.field->accessibleDescription();
        r.tooltip = r.field->toolTip();
        r.style_sheet = r.field->styleSheet();
    }
    const bool was_invalid = r.invalid;
    r.invalid = !message.isEmpty();
    r.error->setText(message);
    form_->setRowVisible(index * 2 + 1, r.visible && r.invalid);
    if (r.invalid || was_invalid) {
        r.field->setAccessibleDescription(
            message.isEmpty()             ? r.description
                : r.description.isEmpty() ? message
                                          : r.description + u' ' + message
        );
        r.field->setToolTip(
            message.isEmpty()         ? r.tooltip
                : r.tooltip.isEmpty() ? message
                                      : r.tooltip + u'\n' + message
        );
        r.field->setProperty("invalid", r.invalid);
        restyle_error(r);
        if (!r.invalid)
            r.field->setStyleSheet(r.style_sheet);
        QAccessibleEvent event(r.field, QAccessible::DescriptionChanged);
        QAccessible::updateAccessibility(&event);
    }
    updateGeometry();
    update();
}

void settings_section::restyle_error(row& r) const {
    if (!r.invalid)
        return;
    const auto ground
        = on_card() ? tokens_.card : flatten(tokens_.panel, tokens_.surface);
    const auto color = readable_on(tokens_.negative, ground);
    r.field->setStyleSheet(
        r.style_sheet
        + QStringLiteral("\n*[invalid=\"true\"] { border: 1px solid %1; }")
              .arg(color.name())
    );
}

QStyleOptionGroupBox settings_section::native_option() const {
    QStyleOptionGroupBox option;
    option.initFrom(this);
    option.text = title_;
    option.textAlignment = Qt::AlignLeading;
    option.lineWidth
        = style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &option, this);
    option.subControls = QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel;
    return option;
}

QString settings_section::row_error(const int index) const {
    return index >= 0 && index < rows_.size() ? rows_[index].error->text()
                                              : QString();
}

void settings_section::set_footnote(const QString& text) {
    footnote_->setText(text);
    footnote_->setVisible(!text.isEmpty());
}

void settings_section::set_presentation(
    const material value, const platform_profile profile,
    const material_context& context
) {
    material_ = value;
    profile_ = profile;
    context_ = context;
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    restyle();
}

material settings_section::presentation_material() const {
    return resolve_material(material_, profile_);
}

bool settings_section::on_card() const {
    return presentation_material() == material::felt && !touch_card_shown();
}

bool settings_section::touch_card_shown() const {
    return profile_ == platform_profile::android
        && presentation_material() != material::system;
}

void settings_section::restyle() {
    const material shown = presentation_material();
    const material_tokens& t = tokens_;
    const qreal m = type_scale(profile_);
    auto* column = dynamic_cast<QVBoxLayout*>(layout());
    const QColor ground = on_card() ? t.card : flatten(t.panel, t.surface);
    const QColor text = on_card() ? t.card_text : t.text;
    const QColor muted = on_card() ? t.card_muted : t.muted;

    QFont body = shown == material::system ? font() : QFont(t.font_family);
    if (shown != material::system)
        body.setPixelSize(qRound(13 * m));
    QFont heading = body;
    switch (shown) {
    case material::felt:
        column->setContentsMargins(16, 14, 16, 14);
        heading = QFont(t.mono_family);
        heading.setPixelSize(qRound(11 * m));
        heading.setLetterSpacing(
            QFont::AbsoluteSpacing, 0.18 * heading.pixelSize()
        );
        // Upper case is display only; the accessible name keeps the title.
        title_label_->setText(title_.toUpper());
        title_label_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        ink(title_label_, muted);
        break;
    default:
    case material::slate:
    case material::graphite:
        column->setContentsMargins(14, 12, 14, 12);
        heading.setPixelSize(qRound(12 * m));
        title_label_->setText(title_);
        title_label_->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);
        ink(title_label_, muted);
        break;
    case material::system:
        column->setContentsMargins(14, 10, 14, 14);
        heading.setWeight(QFont::DemiBold);
        title_label_->setText(title_);
        title_label_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        ink(title_label_, text);
        break;
    }
    // On a phone a kit material draws the touch kit's card: the caption sits
    // above it, as the touch form theme draws native group boxes.
    const bool touch_card = touch_card_shown();
    body_->setContentsMargins(touch_card ? 10 : 0, 0, touch_card ? 10 : 0, 0);
    footnote_->setContentsMargins(
        touch_card ? 10 : 0, 0, touch_card ? 10 : 0, 0
    );
    if (touch_card) {
        const auto k = touch_tokens_for(shown, palette(), context_);
        column->setContentsMargins(4, 0, 4, 12);
        heading = body;
        title_label_->setText(title_);
        title_label_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        ink(title_label_, k.label);
    }
    title_label_->setFont(heading);
    title_label_->setVisible(shown != material::system && !title_.isEmpty());
    if (shown == material::system) {
        const auto option = native_option();
        const QRect inside = style()->subControlRect(
            QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxContents, this
        );
        const int margin
            = style()->pixelMetric(QStyle::PM_LayoutLeftMargin, nullptr, this);
        column->setContentsMargins(
            inside.left() + margin, inside.top() + margin,
            width() - inside.right() - 1 + margin,
            height() - inside.bottom() - 1 + margin
        );
    }
    apply_presentation(
        *body_, { material_, profile_, context_ },
        on_card() ? presentation_surface::paper : presentation_surface::window
    );

    QFont small = body;
    if (shown != material::system)
        small.setPixelSize(qRound(12 * m));
    const auto k = touch_tokens_for(shown, palette(), context_);
    const QColor error
        = touch_card ? k.negative : readable_on(t.negative, ground);
    for (row& r : rows_) {
        r.label->setFont(body);
        ink(r.label,
            touch_card                     ? k.text
                : shown == material::slate ? muted
                                           : text);
        r.error->setFont(small);
        ink(r.error, error);
        restyle_error(r);
        r.label->setMinimumHeight(
            profile_ == platform_profile::android ? 48 : 0
        );
        // A compound's layout owns its minimum. Assigning 48 to the wrapper
        // overrides the sum of its children's touch targets in QFormLayout.
        if (!qobject_cast<QLabel*>(r.field) && !compounds_.contains(r.field))
            touch_height(*r.field, profile_ == platform_profile::android);
    }
    for (auto* area : compounds_) {
        qobject_cast<QBoxLayout*>(area->layout())
            ->setDirection(
                profile_ == platform_profile::android ? QBoxLayout::TopToBottom
                                                      : QBoxLayout::LeftToRight
            );
        const auto children = area->findChildren<QWidget*>(
            QString(), Qt::FindDirectChildrenOnly
        );
        for (auto* child : children)
            if (!qobject_cast<QLabel*>(child))
                touch_height(*child, profile_ == platform_profile::android);
    }
    form_->setRowWrapPolicy(
        profile_ == platform_profile::android ? QFormLayout::WrapAllRows
                                              : QFormLayout::WrapLongRows
    );
    footnote_->setFont(small);
    ink(footnote_, touch_card ? k.muted : muted);
    form_->setFieldGrowthPolicy(
        expanding_.value_or(shown == material::slate)
            ? QFormLayout::AllNonFixedFieldsGrow
            : QFormLayout::FieldsStayAtSizeHint
    );
    form_->setHorizontalSpacing(
        shown == material::system
            ? style()->pixelMetric(
                  QStyle::PM_LayoutHorizontalSpacing, nullptr, this
              )
            : 12
    );
    form_->setVerticalSpacing(
        shown == material::system
            ? style()->pixelMetric(
                  QStyle::PM_LayoutVerticalSpacing, nullptr, this
              )
            : 4
    );
    form_->setFormAlignment(Qt::AlignTop | Qt::AlignLeading);
    form_->setLabelAlignment(Qt::AlignLeading | Qt::AlignVCenter);
    updateGeometry();
    update();
}

void settings_section::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (presentation_material() == material::system) {
        const auto option = native_option();
        style()->drawComplexControl(QStyle::CC_GroupBox, &option, &p, this);
        return;
    }
    p.setRenderHint(QPainter::Antialiasing);
    const material_tokens& t = tokens_;
    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    if (touch_card_shown()) {
        const auto k
            = touch_tokens_for(presentation_material(), palette(), context_);
        QRectF card = box;
        if (title_label_->isVisible())
            card.setTop(title_label_->geometry().bottom() + 5.5);
        p.setPen(QPen(k.line, 1));
        p.setBrush(k.surface);
        p.drawRoundedRect(card, 16, 16);
        return;
    }
    if (on_card()) {
        // A soft drop shadow, then the paper.
        p.setPen(Qt::NoPen);
        for (int i = 3; i >= 1; --i) {
            p.setBrush(QColor(0, 0, 0, 18 * i));
            p.drawRoundedRect(
                box.adjusted(-i + 1, i + 1, i - 1, i + 1), 8 + i, 8 + i
            );
        }
        p.setBrush(t.card);
        p.drawRoundedRect(box.adjusted(2, 0, -2, -4), 8, 8);
        return;
    }
    p.setPen(QPen(flatten(t.line, flatten(t.panel, t.surface)), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(box, t.radius, t.radius);
}

void settings_section::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::StyleChange
        || event->type() == QEvent::EnabledChange) {
        tokens_ = tokens_for(material_, profile_, palette(), context_);
        restyle();
    }
}
} // namespace shared_ui::qt
