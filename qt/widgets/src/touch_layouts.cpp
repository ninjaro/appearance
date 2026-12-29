#include "shared_ui/qt/touch_layouts.hpp"

#include <QAction>
#include <QApplication>

#include <QEvent>
#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QScroller>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace shared_ui::qt {
touch_top_bar::touch_top_bar(const QString& title, QWidget* parent)
    : touch_panel(touch_surface::ground, parent)
    , row_(new QHBoxLayout(this))
    , back_(new touch_button({}, touch_button_style::bare_icon, this))
    , title_(new touch_label(title, touch_type::title, touch_ink::text, this)) {
    setFixedHeight(56);
    row_->setContentsMargins(8, 0, 8, 0);
    row_->setSpacing(4);
    back_->set_icon(touch_icon::back);
    back_->setFixedSize(48, 48);
    back_->setAccessibleName(tr("Back"));
    back_->setObjectName(QStringLiteral("touch_back"));
    row_->addWidget(back_);
    row_->addWidget(title_, 1);
    connect(
        back_, &QAbstractButton::clicked, this, &touch_top_bar::back_requested
    );
}

void touch_top_bar::set_title(const QString& title) {
    title_->setTextFormat(Qt::PlainText);
    title_->setText(title);
}

void touch_top_bar::set_wordmark(
    const QString& lead, const QString& accent_part, const QString& tail
) {
    const auto tokens = touch_tokens_for(*this);
    title_->setTextFormat(Qt::RichText);
    title_->set_custom_font(
        touch_font(tokens, 22, QFont::Bold, touch_face::sans, -0.01)
    );
    title_->setText(QStringLiteral("%1<span style=\"color:%2\">%3</span>%4")
                        .arg(
                            lead.toHtmlEscaped(), tokens.accent.name(),
                            accent_part.toHtmlEscaped(), tail.toHtmlEscaped()
                        ));
    title_->setAccessibleName(lead + accent_part + tail);
    row_->setContentsMargins(20, 0, 8, 0);
    setFixedHeight(64);
}

void touch_top_bar::set_back_visible(
    const bool visible, const touch_icon icon
) {
    back_->setVisible(visible);
    back_->set_icon(icon);
    back_->setAccessibleName(
        icon == touch_icon::close ? tr("Close") : tr("Back")
    );
    // A closing cross sits at the trailing end, as the kit draws it.
    row_->removeWidget(back_);
    if (icon == touch_icon::close)
        row_->addWidget(back_);
    else
        row_->insertWidget(0, back_);
    row_->setContentsMargins(
        visible && icon != touch_icon::close ? 8 : 16, 0, 8, 0
    );
}

void touch_top_bar::set_trailing(QWidget* widget) {
    if (trailing_)
        trailing_->deleteLater();
    trailing_ = widget;
    if (widget)
        row_->addWidget(widget);
}

touch_setting_row::touch_setting_row(
    const QString& title, QWidget* control, QWidget* parent
)
    : QWidget(parent)
    , title_(new touch_label(title, touch_type::body, touch_ink::text, this))
    , note_(new touch_label({}, touch_type::note, touch_ink::muted, this)) {
    setMinimumHeight(56);
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 6, 0, 6);
    row->setSpacing(12);
    auto* text = new QVBoxLayout;
    text->setSpacing(2);
    text->setContentsMargins(0, 0, 0, 0);
    title_->setWordWrap(true);
    note_->setWordWrap(true);
    note_->hide();
    text->addWidget(title_);
    text->addWidget(note_);
    // Centred by alignment: stretches would make every row, and the card
    // around it, take a share of a tall page's free space.
    row->addLayout(text, 1);
    row->setAlignment(text, Qt::AlignVCenter);
    if (control) {
        control->setParent(this);
        row->addWidget(control, 0, Qt::AlignVCenter | Qt::AlignRight);
    }
}

void touch_setting_row::set_note(const QString& text, const touch_ink ink) {
    note_ink_ = ink;
    note_->set_type(mono_note_ ? touch_type::mono : touch_type::note, ink);
    note_->setText(text);
    note_->setVisible(!text.isEmpty());
}

void touch_setting_row::set_note_mono(const bool mono) {
    mono_note_ = mono;
    note_->set_type(mono ? touch_type::mono : touch_type::note, note_ink_);
}

void touch_setting_row::set_clickable(const bool clickable) {
    clickable_ = clickable;
    setCursor(clickable ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void touch_setting_row::set_dimmed(const bool dimmed) {
    dimmed_ = dimmed;
    title_->set_dimmed(dimmed);
    note_->set_dimmed(dimmed);
}

void touch_setting_row::mouseReleaseEvent(QMouseEvent* event) {
    if (clickable_ && isEnabled()
        && rect().contains(event->position().toPoint()))
        emit clicked();
    QWidget::mouseReleaseEvent(event);
}

void touch_setting_row::paintEvent(QPaintEvent*) { }

touch_section::touch_section(const QString& caption, QWidget* parent)
    : QWidget(parent)
    , rows_(nullptr)
    , card_(new touch_panel(touch_surface::card, this))
    , caption_(
          new touch_label(caption, touch_type::caption, touch_ink::muted, this)
      )
    , trailing_(
          new touch_label({}, touch_type::small, touch_ink::muted, this)
      ) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);
    auto* head = new QHBoxLayout;
    head->setContentsMargins(0, 0, 0, 0);
    head->addWidget(caption_);
    head->addStretch();
    head->addWidget(trailing_);
    trailing_->hide();
    caption_->setVisible(!caption.isEmpty());
    layout->addLayout(head);
    layout->addWidget(card_);
    rows_ = new QVBoxLayout(card_);
    rows_->setContentsMargins(14, 6, 14, 6);
    rows_->setSpacing(0);
}

void touch_section::add_row(QWidget* row) {
    if (count_++ > 0)
        rows_->addWidget(new touch_divider(card_));
    row->setParent(card_);
    rows_->addWidget(row);
}

touch_label* touch_section::add_hint(const QString& text) {
    if (count_ > 0)
        rows_->addWidget(new touch_divider(card_));
    auto* hint
        = new touch_label(text, touch_type::note, touch_ink::muted, card_);
    hint->setWordWrap(true);
    hint->setContentsMargins(0, 8, 0, 6);
    rows_->addWidget(hint);
    return hint;
}

void touch_section::set_caption_trailing(const QString& text) {
    trailing_->setText(text);
    trailing_->setVisible(!text.isEmpty());
}

touch_list_row::touch_list_row(const QString& title, QWidget* parent)
    : QAbstractButton(parent) {
    setText(title);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void touch_list_row::set_subtitle(const QString& text) {
    subtitle_ = text;
    updateGeometry();
    update();
}

void touch_list_row::set_icon(const touch_icon icon) {
    icon_ = icon;
    update();
}

void touch_list_row::set_trailing_text(const QString& text) {
    trailing_ = text;
    update();
}

void touch_list_row::set_chevron(const bool chevron) {
    chevron_ = chevron;
    update();
}

void touch_list_row::set_tags(
    const QStringList& tags, const touch_tag_style style
) {
    tags_ = tags;
    tag_style_ = style;
    update();
}

void touch_list_row::set_title_type(const touch_type type) {
    title_type_ = type;
    updateGeometry();
    update();
}

void touch_list_row::set_divider(const bool divider) {
    divider_ = divider;
    update();
}

void touch_list_row::set_icon_ink(const touch_ink ink) {
    icon_ink_ = ink;
    update();
}

void touch_list_row::set_trailing_outlined(const bool outlined) {
    trailing_outlined_ = outlined;
    update();
}

QSize touch_list_row::sizeHint() const {
    return { 200, subtitle_.isEmpty() ? 64 : 66 };
}

void touch_list_row::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (isDown())
        painter.fillRect(rect(), touch_alpha(t.text, 0.05));
    if (divider_)
        painter.fillRect(
            QRectF(0, height() - 1, width(), 1), touch_alpha(t.text, 0.08)
        );
    qreal x = 16;
    qreal right = width() - 16.0;
    if (icon_ != touch_icon::none) {
        const QRectF tile(x, (height() - 40) / 2.0, 40, 40);
        painter.setPen(Qt::NoPen);
        painter.setBrush(touch_alpha(t.text, 0.08));
        painter.drawRoundedRect(tile, 10, 10);
        paint_touch_icon(
            painter, icon_, tile.adjusted(10, 10, -10, -10),
            touch_ink_color(t, icon_ink_)
        );
        x += 40 + 14;
    }
    if (chevron_) {
        paint_touch_icon(
            painter, touch_icon::chevron,
            QRectF(right - 16, (height() - 16) / 2.0, 16, 16), t.text
        );
        right -= 16 + 12;
    }
    if (!trailing_.isEmpty() && trailing_outlined_) {
        const QFont font = touch_font(t, 13, QFont::Medium);
        const qreal w = QFontMetricsF(font).horizontalAdvance(trailing_) + 28;
        const QRectF box(right - w, (height() - 36) / 2.0, w, 36);
        painter.setPen(QPen(t.line, 1.0));
        painter.setBrush(
            isDown() ? QBrush(touch_alpha(t.text, 0.06)) : QBrush(Qt::NoBrush)
        );
        painter.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);
        painter.setFont(font);
        painter.setPen(isEnabled() ? t.text : t.muted);
        painter.drawText(box, Qt::AlignCenter, trailing_);
        right -= w + 14;
    } else if (!trailing_.isEmpty()) {
        const QFont font = touch_font(t, 13, QFont::Normal, touch_face::mono);
        painter.setFont(font);
        painter.setPen(t.accent);
        const qreal w = QFontMetricsF(font).horizontalAdvance(trailing_);
        painter.drawText(
            QRectF(right - w, 0, w, height()),
            Qt::AlignVCenter | Qt::AlignRight, trailing_
        );
        right -= w + 14;
    }
    for (const auto& tag : std::views::reverse(std::as_const(tags_))) {
        const QSizeF size = touch_tag_size(t, tag, tag_style_);
        paint_touch_tag(
            painter, t,
            QPointF(right - size.width(), (height() - size.height()) / 2.0),
            tag, tag_style_
        );
        right -= size.width() + 8;
    }
    const QFont title_font = touch_type_font(t, title_type_);
    const QFontMetricsF title_metrics(title_font);
    const qreal available = std::max(0.0, right - x - 8);
    painter.setFont(title_font);
    painter.setPen(t.text);
    if (subtitle_.isEmpty()) {
        painter.drawText(
            QRectF(x, 0, available, height()), Qt::AlignVCenter | Qt::AlignLeft,
            title_metrics.elidedText(text(), Qt::ElideRight, available)
        );
    } else {
        const QFont sub_font
            = touch_font(t, 12, QFont::Normal, touch_face::mono);
        const QFontMetricsF sub_metrics(sub_font);
        const qreal block = title_metrics.height() + 3 + sub_metrics.height();
        const qreal top = (height() - block) / 2.0;
        painter.drawText(
            QRectF(x, top, available, title_metrics.height()),
            Qt::AlignLeft | Qt::AlignVCenter,
            title_metrics.elidedText(text(), Qt::ElideRight, available)
        );
        painter.setFont(sub_font);
        painter.setPen(t.muted);
        painter.drawText(
            QRectF(
                x, top + title_metrics.height() + 3, available,
                sub_metrics.height()
            ),
            Qt::AlignLeft | Qt::AlignVCenter,
            sub_metrics.elidedText(subtitle_, Qt::ElideRight, available)
        );
    }
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(t.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(rect()).adjusted(1, 1, -1, -2));
    }
}

namespace {
    class radio_row final : public QAbstractButton {
    public:
        radio_row(const QString& text, QString hint, QWidget* parent)
            : QAbstractButton(parent)
            , hint_(std::move(hint)) {
            setText(text);
            setCheckable(true);
            setAutoExclusive(true);
            setFocusPolicy(Qt::StrongFocus);
            setCursor(Qt::PointingHandCursor);
            setMinimumHeight(52);
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        }

        void set_last(bool last) {
            last_ = last;
            update();
        }

        [[nodiscard]] QSize sizeHint() const override { return { 200, 52 }; }

    protected:
        void paintEvent(QPaintEvent*) override {
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing, true);
            const auto t = touch_tokens_for(*this);
            if (!last_)
                painter.fillRect(
                    QRectF(0, height() - 1, width(), 1),
                    touch_alpha(t.text, 0.07)
                );
            const QRectF dot(0, (height() - 20) / 2.0, 20, 20);
            if (isChecked()) {
                painter.setPen(QPen(t.accent, 6));
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(dot.adjusted(3, 3, -3, -3));
            } else {
                painter.setPen(QPen(t.muted, 2));
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(dot.adjusted(1, 1, -1, -1));
            }
            qreal right = width();
            if (!hint_.isEmpty()) {
                const QFont font
                    = touch_font(t, 12, QFont::Normal, touch_face::mono);
                const qreal w = QFontMetricsF(font).horizontalAdvance(hint_);
                painter.setFont(font);
                painter.setPen(t.muted);
                painter.drawText(
                    QRectF(right - w, 0, w, height()), Qt::AlignVCenter, hint_
                );
                right -= w + 8;
            }
            const QFont font = touch_font(t, 15);
            painter.setFont(font);
            painter.setPen(t.text);
            painter.drawText(
                QRectF(32, 0, right - 32, height()),
                Qt::AlignVCenter | Qt::AlignLeft,
                QFontMetricsF(font).elidedText(
                    text(), Qt::ElideRight, right - 32
                )
            );
            if (touch_keyboard_focus(*this)) {
                painter.setPen(QPen(t.accent, 1.5));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(
                    QRectF(rect()).adjusted(-4, 2, 4, -2), 6, 6
                );
            }
        }

    private:
        QString hint_;
        bool last_ = false;
    };
} // namespace

touch_radio_list::touch_radio_list(QWidget* parent)
    : QWidget(parent)
    , layout_(new QVBoxLayout(this)) {
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(0);
}

void touch_radio_list::add_option(const QString& text, const QString& hint) {
    auto* row = new radio_row(text, hint, this);
    const int index = int(rows_.size());
    rows_.append(row);
    details_.append(nullptr);
    layout_->addWidget(row);
    connect(row, &QAbstractButton::toggled, this, [this, index](bool on) {
        if (!on || index == current_)
            return;
        current_ = index;
        refresh();
        emit current_changed(index);
    });
    refresh();
}

void touch_radio_list::set_detail(const int index, QWidget* widget) {
    if (index < 0 || index >= rows_.size())
        return;
    widget->setParent(this);
    details_[index] = widget;
    layout_->insertWidget(layout_->indexOf(rows_.at(index)) + 1, widget);
    refresh();
}

void touch_radio_list::set_current(const int index) {
    if (index < 0 || index >= rows_.size())
        return;
    current_ = index;
    refresh();
}

void touch_radio_list::refresh() {
    for (int i = 0; i < rows_.size(); ++i) {
        auto* row = dynamic_cast<radio_row*>(rows_.at(i));
        const QSignalBlocker blocker(row);
        row->setChecked(i == current_);
        row->set_last(
            i == rows_.size() - 1 && !(details_.at(i) && i == current_)
        );
        if (details_.at(i))
            details_.at(i)->setVisible(i == current_);
    }
}

touch_deck_card::touch_deck_card(QWidget* parent)
    : QAbstractButton(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void touch_deck_card::set_deck(
    const QString& index, const QString& name, const QString& summary,
    const QStringList& solid_tags, const QStringList& outline_tags
) {
    index_ = index;
    name_ = name;
    summary_ = summary;
    solid_ = solid_tags;
    outline_ = outline_tags;
    setAccessibleName(index + QStringLiteral(" ") + name);
    // Tags first, then the summary; an empty part leaves no stray comma.
    QStringList parts = solid_tags + outline_tags;
    parts.removeAll(QString());
    if (!summary.isEmpty())
        parts.append(summary);
    setAccessibleDescription(parts.join(QStringLiteral(", ")));
    updateGeometry();
    update();
}

QSize touch_deck_card::sizeHint() const { return { 320, heightForWidth(320) }; }

int touch_deck_card::heightForWidth(int width) const {
    const auto t = touch_tokens_for(*this);
    const qreal text_left = 14 + 40 + 14;
    const qreal text_right = width - 14 - 18 - 14;
    qreal used = QFontMetricsF(touch_type_font(t, touch_type::item))
                     .horizontalAdvance(name_)
        + 8;
    for (const auto& tag : solid_)
        used += touch_tag_size(t, tag, touch_tag_style::solid).width() + 8;
    for (const auto& tag : outline_)
        used += touch_tag_size(t, tag, touch_tag_style::outline).width() + 8;
    const bool wrap = used > text_right - text_left;
    return wrap ? 104 : 80;
}

void touch_deck_card::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const QRectF box = QRectF(rect());
    painter.setPen(QPen(t.line, 1.0));
    painter.setBrush(isDown() ? t.raised : t.surface);
    painter.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), 14, 14);
    const QRectF plate(14, (height() - 56) / 2.0, 40, 56);
    painter.setPen(Qt::NoPen);
    painter.setBrush(t.ground);
    painter.drawRoundedRect(plate, 6, 6);
    painter.setPen(t.accent);
    painter.setFont(touch_font(t, 18, QFont::DemiBold, touch_face::mono));
    painter.drawText(plate, Qt::AlignCenter, index_);
    paint_touch_icon(
        painter, touch_icon::chevron,
        QRectF(width() - 14 - 18, (height() - 18) / 2.0, 18, 18), t.muted
    );
    const qreal left = 14 + 40 + 14;
    const qreal right = width() - 14 - 18 - 14;
    const QFont name_font = touch_type_font(t, touch_type::item);
    const QFontMetricsF name_metrics(name_font);
    const QFont sub_font = touch_font(t, 12, QFont::Normal, touch_face::mono);
    const QFontMetricsF sub_metrics(sub_font);
    const bool wrap = height() > 90;
    const qreal tag_height
        = touch_tag_size(t, QStringLiteral("X"), touch_tag_style::solid)
              .height();
    const qreal line = std::max(name_metrics.height(), tag_height);
    const qreal block
        = line + (wrap ? tag_height + 6 : 0) + 5 + sub_metrics.height();
    qreal y = (height() - block) / 2.0;
    painter.setFont(name_font);
    painter.setPen(t.text);
    const qreal name_width
        = std::min(name_metrics.horizontalAdvance(name_), right - left);
    painter.drawText(
        QRectF(left, y, name_width, line), Qt::AlignLeft | Qt::AlignVCenter,
        name_metrics.elidedText(name_, Qt::ElideRight, right - left)
    );
    qreal x = wrap ? left : left + name_width + 8;
    qreal tag_y = wrap ? y + line + 6 : y + (line - tag_height) / 2.0;
    for (const auto& tag : solid_)
        x = paint_touch_tag(
                painter, t, QPointF(x, tag_y), tag, touch_tag_style::solid
            )
                .right()
            + 8;
    for (const auto& tag : outline_)
        x = paint_touch_tag(
                painter, t, QPointF(x, tag_y), tag, touch_tag_style::outline
            )
                .right()
            + 8;
    y += line + (wrap ? tag_height + 6 : 0) + 5;
    painter.setFont(sub_font);
    painter.setPen(t.muted);
    painter.drawText(
        QRectF(left, y, right - left, sub_metrics.height()),
        Qt::AlignLeft | Qt::AlignVCenter,
        sub_metrics.elidedText(summary_, Qt::ElideRight, right - left)
    );
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(t.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(box.adjusted(1, 1, -1, -1), 13, 13);
    }
}

touch_sheet::touch_sheet(QWidget& host, const touch_surface surface)
    : QWidget(&host)
    , host_(host)
    , panel_(new touch_panel(surface, this))
    , panel_layout_(new QVBoxLayout(panel_))
    , handle_(new QWidget(panel_)) {
    setAttribute(Qt::WA_NoSystemBackground);
    panel_layout_->setContentsMargins(0, 10, 0, 0);
    panel_layout_->setSpacing(0);
    handle_->setFixedSize(40, 5);
    handle_->setAttribute(Qt::WA_TransparentForMouseEvents);
    handle_->installEventFilter(this);
    panel_layout_->addWidget(handle_, 0, Qt::AlignHCenter);
    panel_layout_->addSpacing(14);
    host.installEventFilter(this);
    hide();
}

void touch_sheet::set_content(QWidget* content) {
    if (content_)
        content_->deleteLater();
    content_ = content;
    if (content) {
        content->setParent(panel_);
        panel_layout_->addWidget(content, 1);
    }
    place();
}

void touch_sheet::set_handle(const bool visible) {
    handle_->setVisible(visible);
    panel_layout_->setContentsMargins(0, visible ? 10 : 0, 0, 0);
    if (auto* spacer = panel_layout_->itemAt(1); spacer && spacer->spacerItem())
        spacer->spacerItem()->changeSize(0, visible ? 14 : 0);
    place();
}

void touch_sheet::set_scrim(const bool dim) {
    scrim_ = dim;
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    update();
}

void touch_sheet::set_dismissible(const bool dismissible) {
    dismissible_ = dismissible;
}

void touch_sheet::set_side(const bool side, const int width) {
    side_ = side;
    side_width_ = width;
    panel_->set_surface(side ? touch_surface::side : touch_surface::sheet);
    place();
}

void touch_sheet::open() {
    show();
    // Measure visible, polished content. Hidden wrapping labels can still
    // have their previous height-for-width when the sheet first opens.
    place();
    raise();
    // A dismissible sheet takes the focus so Back closes it before the host
    // page sees the key; a sheet the host must answer leaves Back to it.
    if (dismissible_) {
        return_focus_ = QApplication::focusWidget();
        setFocus(Qt::OtherFocusReason);
    }
}

void touch_sheet::keyPressEvent(QKeyEvent* event) {
    if (dismissible_
        && (event->key() == Qt::Key_Back || event->key() == Qt::Key_Escape)) {
        event->accept();
        emit dismissed();
        return;
    }
    QWidget::keyPressEvent(event);
}

void touch_sheet::close_sheet() {
    // Hiding a focused widget moves the focus on as if by Tab, which hosts
    // read as keyboard navigation; give it back the way it came instead.
    if (isAncestorOf(QApplication::focusWidget())
        || QApplication::focusWidget() == this) {
        QWidget* back = return_focus_ ? return_focus_.data() : &host_;
        back->setFocus(Qt::OtherFocusReason);
    }
    return_focus_.clear();
    hide();
}

touch_sheet* make_touch_action_sheet(
    QWidget& host, const QString& title,
    const QList<std::pair<QAction*, touch_icon>>& actions
) {
    auto* sheet = new touch_sheet(host);
    sheet->set_dismissible(true);
    QObject::connect(
        sheet, &touch_sheet::dismissed, sheet, &touch_sheet::close_sheet
    );
    auto* content = new QWidget;
    auto* column = new QVBoxLayout(content);
    column->setContentsMargins(0, 0, 0, 16);
    column->setSpacing(0);
    if (!title.isEmpty()) {
        auto* heading = new touch_label(
            title, touch_type::heading, touch_ink::text, content
        );
        heading->setContentsMargins(20, 0, 20, 8);
        column->addWidget(heading);
    }
    for (const auto& [action, icon] : actions) {
        auto* row = new touch_list_row(action->text(), content);
        if (!action->objectName().isEmpty())
            row->setObjectName(action->objectName() + QStringLiteral("_row"));
        row->set_icon(icon);
        const auto follow = [row, action] {
            // Menu text may carry a mnemonic; a row is tapped, not keyed.
            row->setText(QString(action->text()).remove(u'&'));
            // A written tooltip explains the command; Qt's default repeats it.
            row->set_subtitle(
                action->toolTip() != action->iconText() ? action->toolTip()
                                                        : QString()
            );
            row->setEnabled(action->isEnabled());
            row->setVisible(action->isVisible());
        };
        follow();
        QObject::connect(action, &QAction::changed, row, follow);
        QObject::connect(
            row, &QAbstractButton::clicked, action, [sheet, action] {
                sheet->close_sheet();
                action->trigger();
            }
        );
        column->addWidget(row);
    }
    sheet->set_content(content);
    return sheet;
}

touch_sheet* make_touch_confirm_sheet(
    QWidget& host, const QString& title, const QString& explanation,
    const QString& keep, QAction* confirm, const touch_button_style style
) {
    auto* sheet = new touch_sheet(host);
    sheet->set_dismissible(true);
    QObject::connect(
        sheet, &touch_sheet::dismissed, sheet, &touch_sheet::close_sheet
    );
    auto* content = new QWidget;
    auto* column = new QVBoxLayout(content);
    column->setContentsMargins(20, 0, 20, 20);
    column->setSpacing(12);
    column->addWidget(
        new touch_label(title, touch_type::heading, touch_ink::text, content)
    );
    if (!explanation.isEmpty()) {
        auto* note = new touch_label(
            explanation, touch_type::small, touch_ink::muted, content
        );
        note->setWordWrap(true);
        column->addWidget(note);
    }
    auto* keep_button
        = new touch_button(keep, touch_button_style::outline, content);
    auto* confirm_button = new touch_button(
        QString(confirm->text()).remove(u'&'), style, content
    );
    confirm_button->setObjectName(confirm->objectName());
    // Styles differ in height; the two answers form one row.
    const int height = std::max(
        keep_button->sizeHint().height(), confirm_button->sizeHint().height()
    );
    keep_button->set_height(height);
    confirm_button->set_height(height);
    QObject::connect(confirm, &QAction::changed, confirm_button, [=] {
        confirm_button->setText(QString(confirm->text()).remove(u'&'));
        confirm_button->setEnabled(confirm->isEnabled());
    });
    QObject::connect(
        keep_button, &QAbstractButton::clicked, sheet, &touch_sheet::dismissed
    );
    QObject::connect(
        confirm_button, &QAbstractButton::clicked, confirm, [sheet, confirm] {
            sheet->close_sheet();
            confirm->trigger();
        }
    );
    column->addLayout(touch_row_layout({ keep_button, confirm_button }));
    sheet->set_content(content);
    return sheet;
}

void touch_sheet::place() {
    setGeometry(host_.rect());
    if (side_) {
        panel_->setGeometry(width() - side_width_, 0, side_width_, height());
        return;
    }
    panel_->setMaximumHeight(height());
    const int hint = panel_->layout()->totalHeightForWidth(width());
    const int wanted
        = std::min(height(), hint > 0 ? hint : panel_->sizeHint().height());
    panel_->setGeometry(0, height() - wanted, width(), wanted);
}

bool touch_sheet::eventFilter(QObject* watched, QEvent* event) {
    if (watched == &host_
        && (event->type() == QEvent::Resize
            || event->type() == QEvent::LayoutRequest))
        place();
    if (watched == handle_ && event->type() == QEvent::Paint) {
        QPainter painter(handle_);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const auto t = touch_tokens_for(*this);
        painter.setPen(Qt::NoPen);
        painter.setBrush(t.line);
        painter.drawRoundedRect(QRectF(handle_->rect()), 2.5, 2.5);
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void touch_sheet::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (!side_) {
        const int hint = panel_->layout()->totalHeightForWidth(width());
        const int wanted
            = std::min(height(), hint > 0 ? hint : panel_->sizeHint().height());
        panel_->setGeometry(0, height() - wanted, width(), wanted);
    } else {
        panel_->setGeometry(width() - side_width_, 0, side_width_, height());
    }
}

void touch_sheet::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    if (scrim_)
        painter.fillRect(rect(), QColor(0, 0, 0, 140));
    // A soft shadow above the sheet.
    const QRect panel = panel_->geometry();
    for (int i = 0; i < 12; ++i) {
        QColor shade(0, 0, 0, 4 + i * 3);
        if (side_)
            painter.fillRect(
                QRect(panel.left() - 12 + i, 0, 1, height()), shade
            );
        else
            painter.fillRect(
                QRect(0, panel.top() - 12 + i + 10, width(), 1), shade
            );
    }
}

void touch_sheet::mouseReleaseEvent(QMouseEvent* event) {
    if (dismissible_
        && !panel_->geometry().contains(event->position().toPoint()))
        emit dismissed();
}

touch_banner::touch_banner(QWidget* parent)
    : touch_panel(touch_surface::card, parent)
    , title_(new touch_label({}, touch_type::body, touch_ink::text, this))
    , text_(new touch_label({}, touch_type::body, touch_ink::muted, this))
    , action_(new touch_button({}, touch_button_style::secondary, this)) {
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(14, 14, 14, 14);
    row->setSpacing(12);
    auto* text = new QVBoxLayout;
    text->setSpacing(2);
    const auto t = touch_tokens_for(*this);
    title_->set_custom_font(touch_font(t, 15, QFont::Bold));
    text_->set_custom_font(touch_font(t, 14));
    text_->setWordWrap(true);
    title_->setWordWrap(true);
    text->addWidget(title_);
    text->addWidget(text_);
    row->addLayout(text, 1);
    action_->set_height(44);
    action_->set_text_size(14);
    row->addWidget(action_, 0, Qt::AlignVCenter);
    action_->hide();
    connect(
        action_, &QAbstractButton::clicked, this,
        &touch_banner::action_requested
    );
}

void touch_banner::set_message(
    const QString& title, const QString& text, const QString& action,
    const bool alert
) {
    set_surface(alert ? touch_surface::banner_alert : touch_surface::card);
    title_->setText(title);
    text_->setText(text);
    text_->setVisible(!text.isEmpty());
    action_->setText(action);
    action_->setVisible(!action.isEmpty());
    action_->set_style(
        alert ? touch_button_style::alert : touch_button_style::secondary
    );
    setAccessibleName(title);
    setAccessibleDescription(text);
}

touch_empty_state::touch_empty_state(QWidget* parent)
    : QWidget(parent)
    , disc_(new QWidget(this))
    , title_(new touch_label({}, touch_type::heading, touch_ink::text, this))
    , text_(new touch_label({}, touch_type::body, touch_ink::muted, this))
    , action_(new touch_button({}, touch_button_style::primary, this)) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(32, 24, 32, 24);
    column->setSpacing(0);
    column->addStretch(2);
    disc_->setFixedSize(72, 72);
    disc_->setAttribute(Qt::WA_TransparentForMouseEvents);
    column->addWidget(disc_, 0, Qt::AlignHCenter);
    column->addSpacing(20);
    title_->setAlignment(Qt::AlignHCenter);
    title_->setWordWrap(true);
    column->addWidget(title_);
    column->addSpacing(8);
    text_->setAlignment(Qt::AlignHCenter);
    text_->setWordWrap(true);
    column->addWidget(text_);
    column->addSpacing(24);
    column->addWidget(action_, 0, Qt::AlignHCenter);
    column->addStretch(3);
    action_->setMinimumWidth(200);
    action_->hide();
    connect(
        action_, &QAbstractButton::clicked, this,
        &touch_empty_state::action_requested
    );
}

void touch_empty_state::set_message(
    const touch_icon icon, const QString& title, const QString& text,
    const QString& action
) {
    icon_ = icon;
    disc_->setVisible(icon != touch_icon::none);
    title_->setText(title);
    text_->setText(text);
    text_->setVisible(!text.isEmpty());
    action_->setText(action);
    action_->setVisible(!action.isEmpty());
    setAccessibleName(title);
    setAccessibleDescription(text);
    update();
}

void touch_empty_state::paintEvent(QPaintEvent*) {
    if (icon_ == touch_icon::none)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const QRectF disc = QRectF(disc_->geometry());
    painter.setPen(QPen(t.line, 1.0));
    painter.setBrush(t.raised);
    painter.drawEllipse(disc.adjusted(0.5, 0.5, -0.5, -0.5));
    paint_touch_icon(painter, icon_, disc.adjusted(22, 22, -22, -22), t.muted);
}

touch_stat_tile::touch_stat_tile(const bool big, QWidget* parent)
    : touch_panel(touch_surface::card, parent)
    , big_(big)
    , caption_(
          new touch_label({}, touch_type::caption_small, touch_ink::label, this)
      )
    , value_(new touch_label({}, touch_type::value, touch_ink::text, this))
    , note_(new touch_label({}, touch_type::note, touch_ink::muted, this)) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    auto* column = new QVBoxLayout(this);
    const int pad = big ? 18 : 14;
    column->setContentsMargins(pad, pad, pad, pad);
    column->setSpacing(8);
    const auto t = touch_tokens_for(*this);
    caption_->set_custom_font(touch_font(
        t, 10, big ? QFont::DemiBold : QFont::Medium, touch_face::mono,
        big ? 0.14 : 0.12
    ));
    value_->set_custom_font(
        big ? touch_font(t, 48, QFont::DemiBold, touch_face::display)
            : touch_font(t, 20, QFont::DemiBold, touch_face::mono)
    );
    note_->setWordWrap(true);
    column->addWidget(caption_);
    column->addWidget(value_);
    column->addWidget(note_);
    note_->hide();
}

void touch_stat_tile::set_tone(const touch_stat_tone tone) {
    if (tone_ == tone)
        return;
    tone_ = tone;
    const bool accent = tone == touch_stat_tone::accent;
    caption_->set_type(
        touch_type::caption_small,
        accent ? touch_ink::on_accent : touch_ink::label
    );
    value_->set_type(
        touch_type::value,
        accent ? touch_ink::on_accent
               : (tone == touch_stat_tone::negative ? touch_ink::negative
                                                    : touch_ink::text)
    );
    note_->set_type(
        touch_type::note, accent ? touch_ink::on_accent : touch_ink::muted
    );
    update();
}

void touch_stat_tile::paintEvent(QPaintEvent* event) {
    if (tone_ != touch_stat_tone::accent) {
        touch_panel::paintEvent(event);
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(touch_tokens_for(*this).accent);
    painter.drawRoundedRect(QRectF(rect()), 18, 18);
}

void touch_stat_tile::set_values(
    const QString& caption, const QString& value, const QString& note
) {
    // Fonts come from the tile's scope, which may not exist at construction.
    const auto t = touch_tokens_for(*this);
    caption_->set_custom_font(touch_font(
        t, 10, big_ ? QFont::DemiBold : QFont::Medium, touch_face::mono,
        big_ ? 0.14 : 0.12
    ));
    value_->set_custom_font(
        big_ ? touch_font(t, 48, QFont::DemiBold, touch_face::display)
             : touch_font(t, 20, QFont::DemiBold, touch_face::mono)
    );
    caption_->setText(caption.toUpper());
    value_->setText(value);
    note_->setText(note);
    note_->setVisible(big_ && !note.isEmpty());
    setAccessibleName(caption + QStringLiteral(": ") + value);
}

touch_tag_flow::touch_tag_flow(QWidget* parent)
    : QWidget(parent) {
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void touch_tag_flow::set_tags(
    const QStringList& tags, const touch_tag_style style
) {
    tags_ = tags;
    style_ = style;
    setAccessibleName(tags.join(QStringLiteral(", ")));
    updateGeometry();
    update();
}

QList<QRectF> touch_tag_flow::place(const qreal width) const {
    QList<QRectF> boxes;
    const auto t = touch_tokens_for(*this);
    qreal x = 0;
    qreal y = 0;
    for (const auto& tag : tags_) {
        const QSizeF size = touch_tag_size(t, tag, style_);
        if (x > 0 && x + size.width() > width) {
            x = 0;
            y += size.height() + 6;
        }
        boxes.append(QRectF(QPointF(x, y), size));
        x += size.width() + 6;
    }
    return boxes;
}

QSize touch_tag_flow::sizeHint() const { return { 300, heightForWidth(300) }; }

int touch_tag_flow::heightForWidth(const int width) const {
    const auto boxes = place(width);
    return boxes.isEmpty() ? 0
                           : static_cast<int>(std::ceil(boxes.back().bottom()));
}

void touch_tag_flow::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const auto t = touch_tokens_for(*this);
    const auto boxes = place(width());
    for (int i = 0; i < boxes.size(); ++i)
        paint_touch_tag(painter, t, boxes.at(i).topLeft(), tags_.at(i), style_);
}

touch_value_grid::touch_value_grid(QWidget* parent)
    : QWidget(parent) {
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void touch_value_grid::set_cells(
    const QList<touch_grid_cell>& cells, const int columns
) {
    cells_ = cells;
    columns_ = std::max(1, columns);
    QStringList text;
    for (const auto& cell : cells)
        text.append(cell.key + QStringLiteral(" ") + cell.value);
    setAccessibleDescription(text.join(QStringLiteral(", ")));
    updateGeometry();
    update();
}

QSize touch_value_grid::sizeHint() const {
    return { 330, heightForWidth(330) };
}

int touch_value_grid::heightForWidth(int) const {
    const int rows = (int(cells_.size()) + columns_ - 1) / columns_;
    return rows * 50 + std::max(0, rows - 1) * 4;
}

void touch_value_grid::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const qreal gap = 4;
    const qreal w = (width() - gap * (columns_ - 1)) / columns_;
    const QFont key = touch_font(t, 14, QFont::DemiBold);
    const QFont value = touch_font(t, 13, QFont::Medium, touch_face::mono);
    for (int i = 0; i < cells_.size(); ++i) {
        const auto& cell = cells_.at(i);
        const int row = i / columns_;
        const QRectF box((i % columns_) * (w + gap), row * 54.0, w, 50);
        if (!cell.quiet) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(t.raised);
            painter.drawRoundedRect(box, 7, 7);
        }
        painter.setFont(key);
        painter.setPen(cell.quiet ? t.muted : t.text);
        painter.drawText(
            box.adjusted(0, 6, 0, -box.height() / 2),
            Qt::AlignHCenter | Qt::AlignVCenter, cell.key
        );
        painter.setFont(value);
        painter.setPen(
            cell.tone > 0 ? t.positive : (cell.tone < 0 ? t.negative : t.muted)
        );
        painter.drawText(
            box.adjusted(0, box.height() / 2, 0, -5),
            Qt::AlignHCenter | Qt::AlignVCenter, cell.value
        );
    }
}

touch_record_row::touch_record_row(QWidget* parent)
    : QAbstractButton(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void touch_record_row::set_record(
    const QString& title, const QString& tag, const touch_tag_style tag_style,
    const QString& figures, const QString& detail, const bool mono_detail
) {
    setText(title);
    tag_ = tag;
    tag_style_ = tag_style;
    figures_ = figures;
    detail_ = detail;
    mono_detail_ = mono_detail;
    setAccessibleName(title);
    setAccessibleDescription(
        QStringList { tag, figures, detail }.join(QStringLiteral(". "))
    );
    updateGeometry();
    update();
}

void touch_record_row::set_divider(const bool divider) {
    divider_ = divider;
    update();
}

void touch_record_row::set_inset(const int inset) {
    inset_ = inset;
    update();
}

QSize touch_record_row::sizeHint() const {
    return { 300, detail_.isEmpty() ? 70 : 90 };
}

void touch_record_row::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (isDown())
        painter.fillRect(rect(), touch_alpha(t.text, 0.05));
    if (divider_)
        painter.fillRect(
            QRectF(0, height() - 1, width(), 1), touch_alpha(t.text, 0.08)
        );
    const qreal left = inset_;
    const qreal right = width() - inset_;
    const QFont title = touch_font(t, 15, QFont::DemiBold);
    const QFont figures = touch_font(t, 12, QFont::Normal, touch_face::mono);
    const QFont detail = mono_detail_
        ? touch_font(t, 12, QFont::Normal, touch_face::mono)
        : touch_font(t, 12);
    const QFontMetricsF title_metrics(title);
    const QFontMetricsF figure_metrics(figures);
    const QFontMetricsF detail_metrics(detail);
    qreal y = 14;
    qreal title_right = right;
    if (!tag_.isEmpty()) {
        const QSizeF size = touch_tag_size(t, tag_, tag_style_);
        paint_touch_tag(
            painter, t,
            QPointF(
                right - size.width(),
                y + (title_metrics.height() - size.height()) / 2.0
            ),
            tag_, tag_style_
        );
        title_right -= size.width() + 10;
    }
    painter.setFont(title);
    painter.setPen(t.text);
    painter.drawText(
        QRectF(left, y, title_right - left, title_metrics.height()),
        Qt::AlignLeft | Qt::AlignVCenter,
        title_metrics.elidedText(text(), Qt::ElideRight, title_right - left)
    );
    y += title_metrics.height() + 6;
    painter.setFont(figures);
    painter.setPen(t.muted);
    painter.drawText(
        QRectF(left, y, right - left, figure_metrics.height()),
        Qt::AlignLeft | Qt::AlignVCenter,
        figure_metrics.elidedText(figures_, Qt::ElideRight, right - left)
    );
    y += figure_metrics.height() + 4;
    painter.setFont(detail);
    painter.setPen(t.label);
    painter.drawText(
        QRectF(left, y, right - left, detail_metrics.height()),
        Qt::AlignLeft | Qt::AlignVCenter,
        detail_metrics.elidedText(detail_, Qt::ElideRight, right - left)
    );
}

touch_nav_bar::touch_nav_bar(QWidget* parent)
    : touch_panel(touch_surface::bar, parent)
    , row_(new QBoxLayout(QBoxLayout::LeftToRight, this)) {
    row_->setSpacing(4);
    set_rail(false);
}

void touch_nav_bar::set_rail(const bool rail) {
    rail_ = rail;
    // A rail stacks the items from the top along the inline start edge.
    row_->setDirection(
        rail ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight
    );
    row_->setContentsMargins(
        rail ? 6 : 8, rail ? 8 : 6, rail ? 6 : 8, rail ? 8 : 6
    );
    row_->setAlignment(rail ? Qt::AlignTop : Qt::Alignment());
    setProperty(
        "touch_edge", rail ? QStringLiteral("end") : QStringLiteral("top")
    );
    setSizePolicy(
        rail ? QSizePolicy::Fixed : QSizePolicy::Preferred,
        rail ? QSizePolicy::Preferred : QSizePolicy::Fixed
    );
    updateGeometry();
    update();
}

touch_tool_button*
touch_nav_bar::add_item(const touch_icon icon, const QString& text) {
    auto* item = new touch_tool_button(icon, text, this);
    item->setCheckable(true);
    item->setChecked(items_.isEmpty());
    const int index = int(items_.size());
    items_.append(item);
    row_->addWidget(item);
    connect(item, &QAbstractButton::clicked, this, [this, index] {
        // A tap on the current page keeps it checked and reports nothing.
        const bool changed = index != current_;
        set_current(index);
        if (changed)
            emit current_changed(index);
    });
    return item;
}

void touch_nav_bar::set_current(const int index) {
    current_ = index;
    for (int i = 0; i < items_.size(); ++i)
        items_.at(i)->setChecked(i == index);
}

int touch_nav_bar::current() const { return current_; }

touch_scroll::touch_scroll(
    QWidget* content, QWidget* parent, Qt::Orientation axis
)
    : QScrollArea(parent) {
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(
        axis == Qt::Horizontal ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff
    );
    setVerticalScrollBarPolicy(
        axis == Qt::Vertical ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff
    );
    viewport()->setAutoFillBackground(false);
    setAutoFillBackground(false);
    setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: 0; }"
        "QScrollBar:vertical { width: 4px; background: transparent; }"
        "QScrollBar:horizontal { height: 4px; background: transparent; }"
        "QScrollBar::handle:horizontal { background: rgba(128,128,128,90); "
        "border-radius: 2px; min-width: 24px; }"
        "QScrollBar::handle:vertical { background: rgba(128,128,128,90); "
        "border-radius: 2px; min-height: 24px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }"
    ));
    setWidget(content);
    // QScrollArea turns auto-fill on for its widget; the page shows through.
    content->setAutoFillBackground(false);
    // Buttons receive touch as synthesized mouse events. Recognize the drag
    // on that same stream so Qt can cancel the click when scrolling starts.
    // A separate TouchGesture can leave a release on the original button.
    QScroller::grabGesture(viewport(), QScroller::LeftMouseButtonGesture);
}

QHBoxLayout*
touch_row_layout(std::initializer_list<QWidget*> widgets, int spacing) {
    auto* row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(spacing);
    for (auto* widget : widgets)
        row->addWidget(widget);
    return row;
}
} // namespace shared_ui::qt
