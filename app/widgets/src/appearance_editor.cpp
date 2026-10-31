#include "shared_ui/qt/appearance_editor.hpp"

#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/status_badge.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QAccessible>
#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QClipboard>
#include <QCloseEvent>
#include <QEvent>
#include <QFrame>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QStyleOptionButton>
#include <limits>

#include <algorithm>
#include <utility>

namespace shared_ui::qt {
namespace {
    // Grounds of the editor's regions. Felt's body is its deep green with a
    // darker bar; Slate's bars are its panel; System stays on the palette.
    struct grounds {
        QColor body;
        QColor bar;
        QColor preview;
        QColor rule;
    };

    grounds grounds_of(
        const material shown, const material_tokens& t, const QPalette& p
    ) {
        switch (shown) {
        case material::felt: {
            QColor rule = t.accent;
            rule.setAlphaF(0.22f);
            return { t.panel, mix_colors(t.panel, Qt::black, 0.35), t.surface,
                     rule };
        }
        case material::slate:
            return { t.surface, t.panel, t.panel,
                     mix_colors(t.panel, t.line, 0.5) };
        case material::system:
            break;
        }
        return { p.color(QPalette::Window), p.color(QPalette::Window),
                 p.color(QPalette::Base), p.color(QPalette::Mid) };
    }

    void ink(QWidget* widget, const QColor& color) {
        QPalette palette = widget->palette();
        palette.setColor(QPalette::WindowText, color);
        palette.setColor(QPalette::Text, color);
        widget->setPalette(palette);
    }

    QFont sized(
        QFont font, const int pixels, const int weight = -1,
        const bool native = false
    ) {
        // 13 is the existing body role. Native roles scale with the host font,
        // rather than freezing the system's size preference at 13 pixels.
        if (native && font.pointSizeF() > 0)
            font.setPointSizeF(font.pointSizeF() * pixels / 13.0);
        else if (native && font.pixelSize() > 0)
            font.setPixelSize(qRound(font.pixelSize() * pixels / 13.0));
        else
            font.setPixelSize(pixels);
        if (weight > 0)
            font.setWeight(static_cast<QFont::Weight>(weight));
        return font;
    }

    int leading_flags(const Qt::LayoutDirection direction, const int extra) {
        return static_cast<int>(
                   QStyle::visualAlignment(direction, Qt::AlignLeft).toInt()
               )
            | extra;
    }
} // namespace

// A selectable card or list row. It is a radio button, so arrow keys move
// within its group and assistive technology hears a radio button.
class option_card final : public QRadioButton {
public:
    enum class shape { card, plain_card, row };

    option_card(const shape form, QWidget* parent)
        : QRadioButton(parent)
        , shape_(form) {
        // Preset cards keep their full text; list cards fill the column.
        setSizePolicy(
            form == shape::plain_card ? QSizePolicy::Minimum
                                      : QSizePolicy::Expanding,
            QSizePolicy::Fixed
        );
    }

    void set_content(
        const QString& title, const QString& note, const QString& badge = {},
        const bool badge_strong = false, const QString& trailing = {},
        const bool trailing_live = true
    ) {
        setText(title);
        note_ = note;
        badge_ = badge;
        badge_strong_ = badge_strong;
        trailing_ = trailing;
        trailing_live_ = trailing_live;
        QStringList spoken { title };
        for (const QString& part : { note, badge, trailing })
            if (!part.isEmpty())
                spoken.append(part);
        setAccessibleName(spoken.join(QStringLiteral(", ")));
        setMinimumWidth(
            shape_ == shape::plain_card && !touch_ ? sizeHint().width() : 0
        );
        updateGeometry();
        update();
    }

    void set_look(
        const material_tokens& tokens, const material shown, const bool touch,
        const QColor& ground
    ) {
        tokens_ = tokens;
        shown_ = shown;
        touch_ = touch;
        ground_ = ground;
        setMinimumWidth(
            shape_ == shape::plain_card && !touch_ ? sizeHint().width() : 0
        );
        updateGeometry();
        update();
    }

    [[nodiscard]] QSize sizeHint() const override {
        const QMargins p = padding();
        const QFontMetrics title(title_font());
        const QFontMetrics note(note_font());
        int w = std::max(
            title.horizontalAdvance(text())
                + (badge_.isEmpty() ? 0 : note.horizontalAdvance(badge_) + 24),
            note.horizontalAdvance(note_)
                + (trailing_.isEmpty() ? 0
                                       : note.horizontalAdvance(trailing_) + 16)
        );
        // Integer advances round fractional text widths down; the slack keeps
        // eliding from cutting text sized exactly to the hint.
        w += p.left() + p.right() + dot_space() + 4;
        int h = p.top() + p.bottom() + title.height();
        if (!note_.isEmpty() || !trailing_.isEmpty())
            h += 2 + note.height();
        const int least
            = shape_ == shape::row ? (touch_ ? 64 : 0) : (touch_ ? 56 : 44);
        return { std::min(w, 420), std::max(h, least) };
    }

    [[nodiscard]] QSize minimumSizeHint() const override {
        return shape_ == shape::plain_card && !touch_
            ? sizeHint()
            : QSize(120, sizeHint().height());
    }

protected:
    [[nodiscard]] bool hitButton(const QPoint& pos) const override {
        return rect().contains(pos);
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setLayoutDirection(layoutDirection());
        const bool native = shown_ == material::system;
        const bool on = isChecked();
        const bool enabled = isEnabled();
        const auto dim = [&](const QColor& c) {
            return enabled ? c : mix_colors(c, ground_, 0.5);
        };
        QColor text
            = native ? palette().color(QPalette::WindowText) : tokens_.text;
        QColor muted = native
            ? mix_colors(text, palette().color(QPalette::Window), 0.35)
            : tokens_.muted;
        const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal r = shown_ == material::felt ? (touch_ ? 12 : 6) : 3;

        if (native && shape_ == shape::row && on) {
            p.setPen(Qt::NoPen);
            p.setBrush(palette().color(QPalette::Highlight));
            p.drawRoundedRect(box, 3, 3);
            text = muted = palette().color(QPalette::HighlightedText);
        } else if (!native) {
            QColor edge = on ? tokens_.accent : flatten(tokens_.line, ground_);
            if (!on && shape_ == shape::row)
                edge = Qt::transparent;
            if (!on && shape_ != shape::row) {
                edge = tokens_.text;
                edge.setAlphaF(0.25f);
            }
            p.setPen(QPen(dim(edge), on && touch_ ? 2 : 1));
            p.setBrush(
                on ? mix_colors(ground_, tokens_.accent, 0.1)
                   : QColor(Qt::transparent)
            );
            p.drawRoundedRect(box, r, r);
        }

        const QMargins pad = padding();
        int x = pad.left();
        if (shape_ == shape::card) {
            const int d = touch_ ? 18 : 12;
            const QRect dot(x, pad.top() + 3, d, d);
            const QRect visual
                = QStyle::visualRect(layoutDirection(), rect(), dot);
            if (native) {
                QStyleOptionButton option;
                option.initFrom(this);
                option.rect = visual.adjusted(-2, -2, 2, 2);
                option.state |= on ? QStyle::State_On : QStyle::State_Off;
                style()->drawPrimitive(
                    QStyle::PE_IndicatorRadioButton, &option, &p, this
                );
            } else {
                p.setBrush(Qt::NoBrush);
                if (on) {
                    p.setPen(QPen(dim(tokens_.accent), d / 3.0));
                    p.drawEllipse(QRectF(visual).adjusted(
                        d / 6.0, d / 6.0, -d / 6.0, -d / 6.0
                    ));
                } else {
                    p.setPen(QPen(dim(muted), 1.5));
                    p.drawEllipse(QRectF(visual).adjusted(1, 1, -1, -1));
                }
            }
            x += d + 10;
        }
        const int right = width() - pad.right();
        const QFontMetrics tm(title_font());
        const QFontMetrics nm(note_font());
        int badge_w = 0;
        if (!badge_.isEmpty()) {
            QFont bf = badge_font();
            const QFontMetrics bm(bf);
            badge_w = bm.horizontalAdvance(badge_) + 12;
            const QRect logical(
                right - badge_w, pad.top() + 1, badge_w, bm.height() + 2
            );
            const QRect b
                = QStyle::visualRect(layoutDirection(), rect(), logical);
            const QColor strong = native ? palette().color(QPalette::Highlight)
                                         : tokens_.accent;
            p.setPen(badge_strong_ ? Qt::NoPen : QPen(dim(muted), 1));
            p.setBrush(badge_strong_ ? dim(strong) : QColor(Qt::transparent));
            p.drawRoundedRect(QRectF(b).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
            p.setFont(bf);
            p.setPen(
                badge_strong_
                    ? (native ? palette().color(QPalette::HighlightedText)
                              : tokens_.on_primary)
                    : dim(muted)
            );
            p.drawText(b, Qt::AlignCenter, badge_);
            badge_w += 8;
        }
        p.setFont(title_font());
        p.setPen(dim(text));
        const QRect title_box(x, pad.top(), right - x - badge_w, tm.height());
        p.drawText(
            QStyle::visualRect(layoutDirection(), rect(), title_box),
            leading_flags(
                layoutDirection(), Qt::AlignVCenter | Qt::TextSingleLine
            ),
            tm.elidedText(
                QRadioButton::text(), Qt::ElideRight, title_box.width()
            )
        );
        const int y = pad.top() + tm.height() + 2;
        int trailing_w = 0;
        p.setFont(note_font());
        if (!trailing_.isEmpty()) {
            trailing_w = nm.horizontalAdvance(trailing_);
            QFont f = note_font();
            f.setItalic(!trailing_live_);
            p.setFont(f);
            const QColor live = native ? text : tokens_.positive;
            p.setPen(dim(trailing_live_ && !(native && on) ? live : muted));
            const QRect logical(right - trailing_w, y, trailing_w, nm.height());
            p.drawText(
                QStyle::visualRect(layoutDirection(), rect(), logical),
                Qt::AlignVCenter | Qt::TextSingleLine, trailing_
            );
            p.setFont(note_font());
            trailing_w += 12;
        }
        if (!note_.isEmpty()) {
            p.setPen(dim(
                shape_ == shape::row && !native ? mix_colors(muted, text, 0.4)
                                                : muted
            ));
            const QRect note_box(x, y, right - x - trailing_w, nm.height());
            p.drawText(
                QStyle::visualRect(layoutDirection(), rect(), note_box),
                leading_flags(
                    layoutDirection(), Qt::AlignVCenter | Qt::TextSingleLine
                ),
                nm.elidedText(note_, Qt::ElideRight, note_box.width())
            );
        }
        if (hasFocus()) {
            if (native) {
                QStyleOptionFocusRect option;
                option.initFrom(this);
                style()->drawPrimitive(
                    QStyle::PE_FrameFocusRect, &option, &p, this
                );
            } else {
                p.setPen(QPen(tokens_.focus, 2));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), r, r);
            }
        }
    }

private:
    [[nodiscard]] QMargins padding() const {
        if (shape_ == shape::row)
            return touch_ ? QMargins(14, 12, 14, 12) : QMargins(11, 9, 11, 9);
        return touch_ ? QMargins(14, 12, 14, 12) : QMargins(12, 9, 12, 9);
    }

    [[nodiscard]] int dot_space() const {
        return shape_ == shape::card ? (touch_ ? 28 : 22) : 0;
    }

    [[nodiscard]] QFont base_font() const {
        return shown_ == material::system ? font() : QFont(tokens_.font_family);
    }

    [[nodiscard]] QFont title_font() const {
        return sized(
            base_font(), touch_ ? 16 : 13, QFont::DemiBold,
            shown_ == material::system
        );
    }

    [[nodiscard]] QFont note_font() const {
        return sized(
            base_font(), touch_ ? 13 : 12, -1, shown_ == material::system
        );
    }

    [[nodiscard]] QFont badge_font() const {
        QFont f = shown_ == material::system
            ? sized(font(), 10, QFont::DemiBold, true)
            : sized(QFont(tokens_.mono_family), 10);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
        return f;
    }

    shape shape_;
    QString note_;
    QString badge_;
    bool badge_strong_ = false;
    QString trailing_;
    bool trailing_live_ = true;
    material_tokens tokens_;
    material shown_ = material::system;
    bool touch_ = false;
    QColor ground_;
};

namespace {
    enum class button_kind { primary, secondary, accent };

    // A command button: the platform's own on System, drawn from the kit
    // otherwise.
    class command_button final : public QPushButton {
    public:
        command_button(
            const QString& text, const button_kind kind, QWidget* parent
        )
            : QPushButton(text, parent)
            , kind_(kind) {
            setAutoDefault(false);
        }

        void set_look(
            const material_tokens& tokens, const material shown,
            const bool touch, const QColor& ground
        ) {
            tokens_ = tokens;
            shown_ = shown;
            touch_ = touch;
            ground_ = ground;
            setDefault(
                kind_ == button_kind::primary && shown == material::system
            );
            setMinimumHeight(touch ? 48 : 0);
            updateGeometry();
            update();
        }

        [[nodiscard]] QSize sizeHint() const override {
            if (shown_ == material::system)
                return QPushButton::sizeHint();
            const QFontMetrics fm(kit_font());
            return { fm.horizontalAdvance(text()) + (touch_ ? 40 : 32),
                     std::max(fm.height() + 16, touch_ ? 48 : 34) };
        }

    protected:
        void paintEvent(QPaintEvent* event) override {
            if (shown_ == material::system)
                return QPushButton::paintEvent(event);
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            const bool enabled = isEnabled();
            const auto dim = [&](const QColor& c) {
                return enabled ? c : mix_colors(c, ground_, 0.55);
            };
            const qreal r
                = touch_ ? height() / 2.0 : (shown_ == material::felt ? 4 : 3);
            const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
            QColor fill = Qt::transparent;
            QColor edge;
            QColor ink_color;
            switch (kind_) {
            case button_kind::primary:
                fill = tokens_.primary;
                edge = tokens_.primary;
                ink_color = tokens_.on_primary;
                break;
            case button_kind::secondary:
                edge = tokens_.text;
                edge.setAlphaF(0.4f);
                edge = flatten(edge, ground_);
                ink_color = tokens_.text;
                if (shown_ == material::slate)
                    fill = tokens_.control;
                break;
            case button_kind::accent:
                edge = tokens_.accent == tokens_.text ? tokens_.focus
                                                      : tokens_.accent;
                ink_color = edge;
                break;
            }
            if (isDown())
                fill = fill.alpha() ? fill.darker(115)
                                    : mix_colors(ground_, tokens_.text, 0.12);
            else if (underMouse() && enabled)
                fill = fill.alpha() ? fill.lighter(108)
                                    : mix_colors(ground_, tokens_.text, 0.06);
            p.setPen(QPen(dim(edge), 1));
            p.setBrush(fill.alpha() ? dim(fill) : fill);
            p.drawRoundedRect(box, r, r);
            p.setFont(kit_font());
            p.setPen(dim(ink_color));
            p.drawText(rect(), Qt::AlignCenter | Qt::TextShowMnemonic, text());
            if (hasFocus()) {
                p.setPen(QPen(tokens_.focus, 2));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), r, r);
            }
        }

    private:
        [[nodiscard]] QFont kit_font() const {
            return sized(
                QFont(tokens_.font_family), touch_ ? 16 : 13,
                kind_ == button_kind::primary ? QFont::DemiBold : QFont::Normal
            );
        }

        button_kind kind_;
        material_tokens tokens_;
        material shown_ = material::system;
        bool touch_ = false;
        QColor ground_;
    };
} // namespace

// A strip in the notice column: a preset change to undo, a saved choice that
// fell back, a live trial, a failed save, a trial that is not offered.
class editor_notice final : public QWidget {
public:
    struct command {
        QString label;
        std::function<void()> run;
        bool primary = false;
    };

    editor_notice(
        const status_kind kind, const QString& heading, const QString& text,
        const QList<command>& commands, QWidget* parent
    )
        : QWidget(parent)
        , kind_(kind) {
        auto* row = new QHBoxLayout(this);
        row->setContentsMargins(36, 10, 12, 10);
        row->setSpacing(10);
        auto* column = new QVBoxLayout;
        column->setSpacing(2);
        if (!heading.isEmpty()) {
            heading_ = new QLabel(heading, this);
            column->addWidget(heading_);
        }
        text_ = new QLabel(text, this);
        text_->setWordWrap(true);
        column->addWidget(text_);
        row->addLayout(column, 1);
        for (const command& c : commands) {
            auto* button = new command_button(
                c.label,
                c.primary ? button_kind::primary : button_kind::secondary, this
            );
            QObject::connect(button, &QPushButton::clicked, this, c.run);
            buttons_.append(button);
            row->addWidget(button, 0, Qt::AlignVCenter);
        }
        setAccessibleName(heading.isEmpty() ? text : heading + u". " + text);
    }

    [[nodiscard]] QString text() const { return accessibleName(); }

    void set_look(
        const material_tokens& tokens, const material shown, const bool touch
    ) {
        tokens_ = tokens;
        shown_ = shown;
        colors_ = status_colors_for(kind_, tokens);
        const QFont base
            = shown == material::system ? font() : QFont(tokens.font_family);
        if (heading_) {
            heading_->setFont(
                sized(base, 13, QFont::DemiBold, shown == material::system)
            );
            ink(heading_, colors_.ink);
        }
        text_->setFont(sized(base, 13, -1, shown == material::system));
        ink(text_,
            shown == material::system ? palette().color(QPalette::WindowText)
                                      : tokens.text);
        if (kind_ != status_kind::neutral && kind_ != status_kind::progress)
            ink(text_, colors_.ink);
        for (command_button* button : buttons_)
            button->set_look(tokens, shown, touch, colors_.fill);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(
            QPen(colors_.edge, 1, colors_.dashed ? Qt::DashLine : Qt::SolidLine)
        );
        p.setBrush(colors_.fill);
        const qreal r = shown_ == material::felt ? 6 : 3;
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
        const glyph shape = kind_ == status_kind::negative ? glyph::info
            : kind_ == status_kind::warning                ? glyph::warning
            : kind_ == status_kind::positive               ? glyph::check
                                                           : glyph::info;
        const QRect icon(12, 12, 16, 16);
        paint_glyph(
            p, shape, QStyle::visualRect(layoutDirection(), rect(), icon),
            colors_.ink
        );
    }

private:
    status_kind kind_;
    QLabel* heading_ = nullptr;
    QLabel* text_ = nullptr;
    QList<command_button*> buttons_;
    material_tokens tokens_;
    material shown_ = material::system;
    status_colors colors_;
};

appearance_editor::appearance_editor(appearance_model* model, QWidget* parent)
    : QWidget(parent)
    , model_(model) {
    if (model_)
        profile_ = model_->profile();
    tokens_ = tokens_for(
        model_ ? model_->presentation_material() : material_, profile_,
        palette(), context_
    );
    build();
    if (model_)
        connect(model_, &appearance_model::changed, this, [this] {
            flash_.clear();
            const bool profile_changed
                = model_ && profile_ != model_->profile();
            if (model_)
                profile_ = model_->profile();
            preview_dirty_ = true;
            if (trial_active_ && model_)
                emit trial_requested(model_->state());
            refresh();
            if (profile_changed)
                adapt();
        });
    if (model_)
        connect(model_, &QObject::destroyed, this, [this] {
            revert_trial();
            pending_.reset();
            setEnabled(false);
        });
    if (model_ && !model_->families().isEmpty())
        selected_ = model_->families().constFirst().id;
    restyle();
    refresh();
}

appearance_editor::~appearance_editor() { revert_trial(); }

void appearance_editor::revert_trial() {
    if (!trial_active_)
        return;
    trial_active_ = false;
    emit trial_reverted();
}

void appearance_editor::build() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    header_ = new QWidget(this);
    auto* header = new QHBoxLayout(header_);
    header->setContentsMargins(18, 10, 18, 10);
    header->setSpacing(18);
    brand_ = new QLabel(header_);
    title_ = new QLabel(header_);
    profile_tag_ = new QLabel(header_);
    profile_tag_->setMargin(3);
    header_note_ = new QLabel(header_);
    header_note_->setWordWrap(true);
    header_note_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    header->addWidget(brand_);
    header->addWidget(title_);
    header->addWidget(profile_tag_);
    header->addWidget(header_note_, 1);
    root->addWidget(header_);

    preset_bar_ = new QWidget(this);
    auto* presets = new QHBoxLayout(preset_bar_);
    presets->setContentsMargins(18, 14, 18, 14);
    presets->setSpacing(20);
    preset_caption_ = new QLabel(tr("Preset"), preset_bar_);
    preset_cards_ = new QWidget(preset_bar_);
    preset_cards_->setAccessibleName(tr("Preset"));
    auto* cards = new QHBoxLayout(preset_cards_);
    cards->setContentsMargins(0, 0, 0, 0);
    cards->setSpacing(6);
    preset_group_ = new QButtonGroup(this);
    override_note_ = new QLabel(preset_bar_);
    override_note_->setWordWrap(true);
    presets->addWidget(preset_caption_);
    presets->addWidget(preset_cards_);
    presets->addWidget(override_note_, 1);
    root->addWidget(preset_bar_);

    auto* notices = new QWidget(this);
    notice_column_ = new QVBoxLayout(notices);
    notice_column_->setContentsMargins(18, 10, 18, 0);
    notice_column_->setSpacing(8);
    root->addWidget(notices);

    auto* body = new QWidget(this);
    body_ = new QBoxLayout(QBoxLayout::LeftToRight, body);
    body_->setContentsMargins(0, 0, 0, 0);
    body_->setSpacing(0);

    auto* list_scroll = new QScrollArea(body);
    list_scroll->setObjectName(QStringLiteral("shared_ui_families"));
    list_scroll->setWidgetResizable(true);
    list_scroll->setFrameShape(QFrame::NoFrame);
    list_scroll->viewport()->setAutoFillBackground(false);
    list_scroll->setMinimumWidth(260);
    list_scroll->setMaximumWidth(340);
    family_list_ = new QWidget(list_scroll);
    family_list_->setAccessibleName(tr("Components"));
    auto* families = new QVBoxLayout(family_list_);
    families->setContentsMargins(12, 12, 12, 12);
    families->setSpacing(4);
    families->addStretch(1);
    family_group_ = new QButtonGroup(this);
    list_scroll->setWidget(family_list_);
    list_scroll_ = list_scroll;
    // setWidget() turns auto-fill on; the editor paints the ground itself.
    family_list_->setAutoFillBackground(false);
    body_->addWidget(list_scroll);

    auto* centre = new QWidget(body);
    auto* centre_column = new QVBoxLayout(centre);
    centre_column->setContentsMargins(20, 16, 20, 16);
    centre_column->setSpacing(12);
    centre_ = centre;
    auto* title_row = new QHBoxLayout;
    title_row->setSpacing(14);
    // Android's detail screen returns to the component list.
    auto* back = new command_button(tr("Back"), button_kind::secondary, centre);
    back->setAccessibleName(tr("Back to components"));
    connect(back, &QPushButton::clicked, this, [this] { show_detail(false); });
    back_ = back;
    title_row->addWidget(back, 0, Qt::AlignVCenter);
    family_title_ = new QLabel(centre);
    family_state_ = new QLabel(centre);
    family_state_->setWordWrap(true);
    title_row->addWidget(family_title_, 0, Qt::AlignBaseline);
    title_row->addWidget(family_state_, 1, Qt::AlignBaseline);
    centre_column->addLayout(title_row);
    preview_ = new QFrame(centre);
    preview_->setMinimumHeight(300);
    auto* preview = new QVBoxLayout(preview_);
    preview->setContentsMargins(24, 12, 24, 24);
    preview->setSpacing(14);
    preview_caption_label_ = new QLabel(preview_);
    preview->addWidget(preview_caption_label_);
    preview->addStretch(1);
    // The host's preview goes between the stretches of this row: centred by
    // stretches, so wrapping previews get the height of their real width.
    auto* preview_row = new QHBoxLayout;
    preview_row->addStretch(1);
    preview_row->addStretch(1);
    preview->addLayout(preview_row);
    preview->addStretch(1);
    centre_column->addWidget(preview_, 1);
    body_->addWidget(centre, 1);

    auto* side = new QWidget(body);
    side_ = side;
    side->setObjectName(QStringLiteral("shared_ui_variants"));
    side->setMinimumWidth(260);
    side->setMaximumWidth(380);
    auto* side_column = new QVBoxLayout(side);
    side_column->setContentsMargins(18, 16, 18, 16);
    side_column->setSpacing(12);
    variant_caption_ = new QLabel(tr("Variant"), side);
    option_cards_ = new QWidget(side);
    auto* options = new QVBoxLayout(option_cards_);
    options->setContentsMargins(0, 0, 0, 0);
    options->setSpacing(6);
    option_group_ = new QButtonGroup(this);
    option_note_ = new QLabel(side);
    option_note_->setWordWrap(true);
    host_box_ = new QWidget(side);
    auto* host = new QVBoxLayout(host_box_);
    host->setContentsMargins(14, 12, 14, 12);
    host->setSpacing(8);
    host_caption_ = new QLabel(host_box_);
    host_caption_->setWordWrap(true);
    host->addWidget(host_caption_);
    host_box_->hide();
    side_column->addWidget(variant_caption_);
    side_column->addWidget(option_cards_);
    side_column->addWidget(option_note_);
    side_column->addSpacing(10);
    side_column->addWidget(host_box_);
    side_column->addStretch(1);
    body_->addWidget(side);
    root->addWidget(body, 1);

    footer_ = new QWidget(this);
    auto* footer = new QHBoxLayout(footer_);
    footer->setContentsMargins(18, 12, 18, 12);
    footer->setSpacing(10);
    const auto add = [&](const editor_command which, const QString& text,
                         const button_kind kind) {
        auto* button = new command_button(text, kind, footer_);
        connect(button, &QPushButton::clicked, this, [this, which] {
            run(which);
        });
        commands_.append(button);
        button->setProperty("shared_ui_command", static_cast<int>(which));
        return button;
    };
    footer->addWidget(
        add(editor_command::reset, tr("Reset components to preset"),
            button_kind::secondary)
    );
    footer->addWidget(
        add(editor_command::defaults, tr("Defaults"), button_kind::secondary)
    );
    status_ = new QLabel(footer_);
    status_->setWordWrap(true);
    status_->setAccessibleName(tr("Status"));
    footer->addWidget(status_, 1);
    footer->addWidget(
        add(editor_command::cancel, tr("Cancel"), button_kind::secondary)
    );
    footer->addWidget(
        add(editor_command::trial, tr("Try"), button_kind::accent)
    );
    footer->addWidget(
        add(editor_command::apply, tr("Apply"), button_kind::secondary)
    );
    footer->addWidget(
        add(editor_command::save, tr("Save"), button_kind::primary)
    );
    footer->addWidget(add(editor_command::ok, tr("OK"), button_kind::primary));
    root->addWidget(footer_);
}

void appearance_editor::set_identity(const editor_identity& identity) {
    identity_ = identity;
    brand_->setText(identity.brand.toUpper());
    brand_->setAccessibleName(identity.brand);
    brand_->setVisible(!identity.brand.isEmpty());
    title_->setText(
        identity.title.isEmpty() ? tr("Appearance") : identity.title
    );
    header_note_->setText(identity.note);
    setAccessibleName(
        identity.brand.isEmpty() ? title_->text()
                                 : title_->text() + u" — " + identity.brand
    );
}

void appearance_editor::set_commit_style(const commit_style style) {
    style_ = style;
    refresh();
}

void appearance_editor::set_trial(const trial_policy& policy) {
    trial_ = policy;
    if (!policy.label.isEmpty())
        command(editor_command::trial)->setText(policy.label);
    if (!policy.offered || !policy.unavailable.isEmpty())
        revert_trial();
    refresh();
}

void appearance_editor::set_preview_factory(preview_factory factory) {
    preview_factory_ = std::move(factory);
    // A new factory may draw the same option differently.
    invalidate_preview();
}

void appearance_editor::set_preview_caption(const QString& caption) {
    preview_caption_ = caption;
    preview_caption_label_->setText(caption.toUpper());
    preview_caption_label_->setVisible(!caption.isEmpty());
}

void appearance_editor::invalidate_preview() {
    preview_dirty_ = true;
    rebuild_preview();
}

void appearance_editor::set_host_panel(QWidget* panel, const QString& caption) {
    if (panel && panel != host_panel_ && panel->parentWidget())
        return;
    if (panel == this || (panel && panel->isAncestorOf(this)))
        return;
    if (host_panel_ != panel) {
        delete host_panel_.data();
        host_panel_ = panel;
        if (panel) {
            panel->setParent(host_box_);
            host_box_->layout()->addWidget(panel);
            panel->show();
        }
    }
    host_caption_->setText(caption.toUpper());
    host_caption_->setAccessibleName(caption);
    host_box_->setVisible(panel != nullptr);
    restyle();
}

void appearance_editor::set_presentation(
    const material value, const platform_profile profile,
    const material_context& context
) {
    material_ = value;
    profile_ = profile;
    context_ = context;
    preview_dirty_ = true;
    if (model_)
        model_->set_presentation(value, profile);
    tokens_ = tokens_for(
        model_ ? model_->presentation_material() : material_, profile_,
        palette(), context_
    );
    restyle();
    refresh();
    adapt();
}

bool appearance_editor::kit() const {
    return (model_ ? model_->presentation_material()
                   : resolve_material(material_, profile_))
        != material::system;
}

void appearance_editor::select_family(const QString& id) {
    if (!model_ || !model_->family(id))
        return;
    selected_ = id;
    refresh();
}

QString appearance_editor::preset_label(const QString& id) const {
    const appearance_preset* p = model_ ? model_->preset_info(id) : nullptr;
    return p ? p->label : id;
}

QString appearance_editor::option_label(
    const QString& family, const QString& option
) const {
    if (const component_family* f = model_ ? model_->family(family) : nullptr)
        for (const appearance_option& o : f->options)
            if (o.id == option)
                return o.label;
    return option;
}

QString appearance_editor::trial_summary() const {
    QStringList changes;
    for (const component_family& f : model_->families())
        if (model_->is_override(f.id))
            changes.append(
                option_label(f.id, model_->effective(f.id)) + u' '
                + f.label.toLower()
            );
    QString summary = tr("Trying %1").arg(preset_label(model_->preset()));
    if (!changes.isEmpty())
        summary += tr(" with %1").arg(changes.join(QStringLiteral(", ")));
    return summary;
}

void appearance_editor::restyle() {
    const material shown = model_ ? model_->presentation_material()
                                  : resolve_material(material_, profile_);
    const material_tokens& t = tokens_;
    const grounds g = grounds_of(shown, t, palette());
    const bool touch = profile_ == platform_profile::android;
    const QColor text = shown == material::system
        ? palette().color(QPalette::WindowText)
        : t.text;
    const QColor muted = shown == material::system
        ? mix_colors(text, palette().color(QPalette::Window), 0.35)
        : t.muted;
    const QFont base
        = shown == material::system ? font() : QFont(t.font_family);
    QFont caps = shown == material::system
        ? sized(base, 11, QFont::DemiBold, shown == material::system)
        : sized(QFont(t.mono_family), 11);
    caps.setLetterSpacing(
        QFont::AbsoluteSpacing, shown == material::system ? 0.8 : 2.0
    );
    caps.setCapitalization(QFont::AllUppercase);

    brand_->setFont(caps);
    ink(brand_, shown == material::felt ? t.accent : muted);
    title_->setFont(
        sized(base, 16, QFont::DemiBold, shown == material::system)
    );
    ink(title_, text);
    QFont tag = shown == material::system
        ? sized(base, 10, QFont::DemiBold, true)
        : caps;
    if (shown != material::system)
        tag.setPixelSize(10);
    profile_tag_->setFont(tag);
    ink(profile_tag_, text);
    profile_tag_->setText(
        profile_ == platform_profile::android           ? tr("Android")
            : profile_ == platform_profile::desktop_kde ? tr("Desktop · KDE")
                                                        : tr("Desktop · Qt")
    );
    profile_tag_->setFrameShape(QFrame::NoFrame);
    header_note_->setFont(sized(base, 12, -1, shown == material::system));
    ink(header_note_, muted);
    preset_caption_->setFont(caps);
    ink(preset_caption_, muted);
    override_note_->setFont(sized(base, 12, -1, shown == material::system));
    ink(override_note_, muted);
    family_title_->setFont(
        sized(base, touch ? 19 : 20, QFont::DemiBold, shown == material::system)
    );
    ink(family_title_, text);
    family_state_->setFont(sized(base, 12, -1, shown == material::system));
    ink(family_state_, muted);
    QFont small_caps = caps;
    small_caps.setPixelSize(10);
    preview_caption_label_->setFont(small_caps);
    ink(preview_caption_label_,
        shown == material::felt ? readable_on(muted, g.preview) : muted);
    variant_caption_->setFont(caps);
    ink(variant_caption_, muted);
    option_note_->setFont(sized(base, 12, -1, shown == material::system));
    ink(option_note_, muted);
    host_caption_->setFont(small_caps);
    ink(host_caption_, muted);
    status_->setFont(sized(base, 12, -1, shown == material::system));
    if (host_panel_) {
        // The host's fields read on the kit's ground; System keeps the
        // platform palette.
        QPalette panel = palette();
        if (shown != material::system) {
            for (const QPalette::ColorRole role :
                 { QPalette::WindowText, QPalette::Text, QPalette::ButtonText })
                panel.setColor(role, text);
            panel.setColor(
                QPalette::Link, t.accent == t.text ? t.focus : t.accent
            );
        }
        host_panel_->setPalette(panel);
        host_panel_->setFont(sized(base, 13, -1, shown == material::system));
    }

    for (QAbstractButton* button : commands_)
        dynamic_cast<command_button*>(button)->set_look(t, shown, touch, g.bar);
    for (QAbstractButton* button : preset_group_->buttons())
        dynamic_cast<option_card*>(button)->set_look(t, shown, touch, g.bar);
    for (QAbstractButton* button : family_group_->buttons())
        dynamic_cast<option_card*>(button)->set_look(t, shown, touch, g.body);
    for (QAbstractButton* button : option_group_->buttons())
        dynamic_cast<option_card*>(button)->set_look(t, shown, touch, g.body);
    for (editor_notice* notice : notices_)
        notice->set_look(t, shown, touch);
    update();
}

void appearance_editor::refresh() {
    if (refreshing_ || !model_)
        return;
    refreshing_ = true;
    tokens_ = tokens_for(
        model_->presentation_material(), profile_, palette(), context_
    );
    if (!model_->family(selected_) && !model_->families().isEmpty())
        selected_ = model_->families().constFirst().id;
    const int overrides = model_->override_count();
    override_note_->setText(
        overrides == 0       ? tr("All components follow the preset.")
            : overrides == 1 ? tr("1 component overrides the preset. Choosing "
                                  "a preset clears it.")
                             : tr("%1 components override the preset. Choosing "
                                  "a preset clears them.")
                                   .arg(overrides)
    );
    rebuild_presets();
    rebuild_families();
    rebuild_options();
    rebuild_preview();
    rebuild_notices();

    const bool dialog = style_ == commit_style::dialog;
    const bool phone = profile_ == platform_profile::android;
    const bool trial_possible = trial_.offered && trial_.unavailable.isEmpty();
    // A phone footer holds only Cancel and Apply, as touch-sized pills.
    command(editor_command::reset)->setVisible(!dialog && !phone);
    command(editor_command::reset)->setEnabled(overrides > 0);
    command(editor_command::defaults)->setVisible(dialog && !phone);
    command(editor_command::trial)
        ->setVisible(!dialog && !phone && trial_.offered);
    command(editor_command::save)->setText(phone ? tr("Apply") : tr("Save"));
    status_->setVisible(!phone);
    command(editor_command::trial)
        ->setEnabled(trial_possible && !trial_active_);
    command(editor_command::trial)->setToolTip(trial_.unavailable);
    command(editor_command::save)->setVisible(!dialog);
    command(editor_command::save)
        ->setEnabled(!pending_ && (model_->dirty() || !failure_.isEmpty()));
    command(editor_command::apply)->setVisible(dialog);
    // Without a safe live trial, Apply would reach the live UI too early;
    // OK still saves and closes.
    command(editor_command::apply)
        ->setEnabled(
            !pending_ && model_->dirty() && trial_.unavailable.isEmpty()
        );
    command(editor_command::apply)->setToolTip(trial_.unavailable);
    command(editor_command::ok)->setVisible(dialog);
    command(editor_command::ok)->setEnabled(!pending_);
    command(editor_command::cancel)
        ->setEnabled(!pending_ && (dialog || model_->dirty() || trial_active_));

    QString status = flash_;
    QColor tone = kit() ? tokens_.muted
                        : mix_colors(
                              palette().color(QPalette::WindowText),
                              palette().color(QPalette::Window), 0.35
                          );
    if (!flash_.isEmpty())
        tone = kit() ? tokens_.positive : palette().color(QPalette::WindowText);
    else if (model_->dirty()) {
        status = trial_possible && !dialog
            ? tr("Unsaved changes. Nothing outside this window changes until "
                 "you "
                 "save or try them.")
            : tr("Unsaved changes. Nothing outside this window changes until "
                 "you save.");
        tone = kit() ? tokens_.warning : palette().color(QPalette::WindowText);
    } else
        status = tr("Matches the saved appearance.");
    if (dialog && model_->override_count() > 0 && flash_.isEmpty()
        && !model_->dirty())
        status = model_->override_count() == 1
            ? tr("1 override")
            : tr("%1 overrides").arg(model_->override_count());
    if (pending_)
        status
            = tr("Saving the submitted appearance… Edits are kept separately.");
    status_->setText(status);
    ink(status_, tone);
    refreshing_ = false;
    restyle();
}

void appearance_editor::rebuild_presets() {
    const QList<appearance_preset>& presets = model_->presets();
    auto* layout = dynamic_cast<QHBoxLayout*>(preset_cards_->layout());
    if (preset_group_->buttons().size() != presets.size()) {
        for (QAbstractButton* b : preset_group_->buttons()) {
            preset_group_->removeButton(b);
            delete b;
        }
        for (qsizetype i = 0; i < presets.size(); ++i) {
            auto* card = new option_card(
                option_card::shape::plain_card, preset_cards_
            );
            preset_group_->addButton(card, static_cast<int>(i));
            layout->addWidget(card);
            connect(card, &QAbstractButton::clicked, this, [this, i] {
                const QString id = model_->presets().value(i).id;
                if (id != model_->preset() || model_->override_count() > 0)
                    model_->choose_preset(id);
            });
        }
    }
    for (qsizetype i = 0; i < presets.size(); ++i) {
        auto* card = dynamic_cast<option_card*>(
            preset_group_->button(static_cast<int>(i))
        );
        card->set_content(presets[i].label, presets[i].note);
        card->setChecked(presets[i].id == model_->preset());
        card->setEnabled(model_->preset_available(presets[i].id));
    }
}

void appearance_editor::rebuild_families() {
    const QList<component_family>& families = model_->families();
    auto* layout = dynamic_cast<QVBoxLayout*>(family_list_->layout());
    if (family_group_->buttons().size() != families.size()) {
        for (QAbstractButton* b : family_group_->buttons()) {
            family_group_->removeButton(b);
            delete b;
        }
        for (qsizetype i = 0; i < families.size(); ++i) {
            auto* row = new option_card(option_card::shape::row, family_list_);
            family_group_->addButton(row, static_cast<int>(i));
            layout->insertWidget(static_cast<int>(i), row);
            connect(row, &QAbstractButton::clicked, this, [this, i] {
                select_family(model_->families().value(i).id);
                if (profile_ == platform_profile::android)
                    show_detail(true);
            });
        }
    }
    for (qsizetype i = 0; i < families.size(); ++i) {
        const component_family& f = families[i];
        auto* row = dynamic_cast<option_card*>(
            family_group_->button(static_cast<int>(i))
        );
        const bool overridden = model_->is_override(f.id);
        const QString where = f.available
            ? f.visibility
            : tr("Not available · %1").arg(f.unavailable_reason);
        row->set_content(
            f.label, option_label(f.id, model_->effective(f.id)),
            overridden ? tr("OVERRIDE") : tr("PRESET"), overridden, where,
            f.available && f.visible
        );
        row->setChecked(f.id == selected_);
    }
}

void appearance_editor::rebuild_options() {
    const component_family* f = model_->family(selected_);
    auto* layout = dynamic_cast<QVBoxLayout*>(option_cards_->layout());
    // Cards are kept while the family stays, so keyboard focus survives an
    // edit; a family change retires them later, as a card's own click may
    // have caused it.
    const qsizetype wanted = f ? f->options.size() + 1 : 0;
    if (options_for_ != selected_
        || option_group_->buttons().size() != wanted) {
        for (QAbstractButton* b : option_group_->buttons()) {
            option_group_->removeButton(b);
            layout->removeWidget(b);
            b->hide();
            b->deleteLater();
        }
        options_for_ = selected_;
        // Id 0 is the preset default; QButtonGroup reserves -1.
        for (qsizetype i = 0; i < wanted; ++i) {
            const int id = static_cast<int>(i);
            auto* card
                = new option_card(option_card::shape::card, option_cards_);
            option_group_->addButton(card, id);
            layout->addWidget(card);
            connect(card, &QAbstractButton::clicked, this, [this, id] {
                const component_family* family = model_->family(selected_);
                if (!family)
                    return;
                if (id == 0)
                    model_->clear_override(family->id);
                else
                    model_->set_override(
                        family->id, family->options.value(id - 1).id
                    );
            });
        }
    }
    family_title_->setText(f ? f->label : QString());
    option_cards_->setAccessibleName(f ? f->label : QString());
    if (!f) {
        family_state_->clear();
        option_note_->hide();
        return;
    }
    family_state_->setText(
        f->available
            ? tr("Supported · %1").arg(f->visibility)
            : tr("Supported · not available: %1").arg(f->unavailable_reason)
    );
    const QString preset_choice = model_->preset_default(f->id);
    const QString chosen = model_->state().overrides.value(f->id);
    const auto add = [&](const int id, const QString& title,
                         const QString& note, const bool checked) {
        auto* card = dynamic_cast<option_card*>(option_group_->button(id));
        card->set_content(title, note);
        card->setChecked(checked);
        card->setEnabled(
            f->available
            && (id == 0
                || model_->option_available(f->id, f->options[id - 1].id))
        );
    };
    add(0, tr("Preset default"),
        tr("%1 from %2")
            .arg(
                option_label(f->id, preset_choice),
                preset_label(model_->preset())
            ),
        !model_->is_override(f->id));
    for (qsizetype i = 0; i < f->options.size(); ++i)
        add(static_cast<int>(i + 1), f->options[i].label, f->options[i].note,
            model_->is_override(f->id) && chosen == f->options[i].id);

    QString note;
    if (!f->available)
        note = tr("Not available: %1. The saved choice is kept.")
                   .arg(f->unavailable_reason);
    else if (!f->visible)
        note = tr("%1. You can still change it here.").arg(f->visibility);
    option_note_->setText(note);
    option_note_->setVisible(!note.isEmpty());
}

void appearance_editor::rebuild_preview() {
    if (!model_ || !preview_)
        return;
    const QString option = model_->effective(selected_);
    const QString key = selected_ + u'/' + option + u'/'
        + QString::number(static_cast<int>(model_->presentation_material()))
        + u'/' + QString::number(static_cast<int>(profile_));
    if (!preview_dirty_ && preview_content_
        && preview_content_->property("shared_ui_preview").toString() == key)
        return;
    QWidget* content
        = preview_factory_ ? preview_factory_(selected_, option) : nullptr;
    // A factory may reuse the current preview, but must not steal a live
    // host widget or introduce a parent cycle.
    if (content && content != preview_content_
        && (content->parentWidget() || content == this
            || content->isAncestorOf(this)))
        content = nullptr;
    if (preview_content_ != content)
        delete preview_content_.data();
    preview_dirty_ = false;
    if (!content) {
        auto* label = new QLabel(tr("No preview supplied by the host."));
        label->setAlignment(Qt::AlignCenter);
        content = label;
    }
    content->setProperty("shared_ui_preview", key);
    content->setParent(preview_);
    auto* row
        = dynamic_cast<QHBoxLayout*>(preview_->layout()->itemAt(2)->layout());
    row->insertWidget(1, content);
    content->show();
    preview_content_ = content;
}

void appearance_editor::rebuild_notices() {
    // A notice's own button (Undo, Retry) may have caused this rebuild.
    for (editor_notice* notice : notices_) {
        notice_column_->removeWidget(notice);
        notice->hide();
        notice->deleteLater();
    }
    notices_.clear();
    QWidget* column = notice_column_->parentWidget();
    const auto add = [&](const status_kind kind, const QString& heading,
                         const QString& text,
                         const QList<editor_notice::command>& commands = {}) {
        auto* notice = new editor_notice(kind, heading, text, commands, column);
        notice_column_->addWidget(notice);
        notices_.append(notice);
        if (kind == status_kind::negative) {
            QAccessibleEvent alert(notice, QAccessible::Alert);
            QAccessible::updateAccessibility(&alert);
        }
    };
    if (!failure_.isEmpty()) {
        QList<editor_notice::command> commands;
        if (!failure_details_.isEmpty())
            commands.append(
                { tr("Copy details"), [this] {
                     QApplication::clipboard()->setText(failure_details_);
                 } }
            );
        commands.append({ tr("Cancel"), [this] {
                             run(editor_command::cancel);
                         } });
        commands.append({ tr("Retry"), [this] { save(retry_close_); }, true });
        add(status_kind::negative, tr("Appearance was not saved"),
            tr("%1 Your edits are kept in this window.").arg(failure_),
            commands);
    }
    if (trial_active_)
        add(status_kind::positive, {},
            trial_summary()
                + (trial_.running_note.isEmpty() ? QString()
                                                 : u". " + trial_.running_note),
            { { tr("Revert"),
                [this] {
                    trial_active_ = false;
                    emit trial_reverted();
                    refresh();
                    set_flash(tr("Trial reverted. Your edits are kept here."));
                } },
              { tr("Keep"), [this] { save(false); }, true } });
    if (!trial_.unavailable.isEmpty())
        add(status_kind::neutral, {}, trial_.unavailable);
    if (const auto change = model_->last_preset_change();
        change && !change->cleared.isEmpty()) {
        auto message = (change->cleared.size() == 1
                            ? tr("%1 applied. 1 override cleared: %2.")
                            : tr("%1 applied. %3 overrides cleared: %2."))
                           .arg(
                               preset_label(change->to),
                               change->cleared.join(QStringLiteral(", "))
                           );
        if (change->cleared.size() != 1)
            message = message.arg(change->cleared.size());
        add(status_kind::neutral, {}, message,
            { { tr("Undo"), [this] { model_->undo_preset(); } } });
    }
    for (const appearance_fallback& f : model_->fallbacks()) {
        if (f.family.isEmpty())
            add(status_kind::warning, {},
                tr("The saved preset “%1” isn't offered here. Showing %2 "
                   "instead.")
                    .arg(f.saved, preset_label(f.shown)));
        else
            add(status_kind::warning, {},
                tr("Your saved %1 choice “%2” isn't offered here. Showing %3 "
                   "instead. The saved value stays until you pick another.")
                    .arg(
                        model_->family(f.family)->label.toLower(), f.saved,
                        option_label(f.family, f.shown)
                    ));
    }
    column->setVisible(!notices_.isEmpty());
}

void appearance_editor::run(const editor_command which) {
    if (!model_
        || (pending_
            && (which == editor_command::cancel
                || which == editor_command::ok)))
        return;
    switch (which) {
    case editor_command::reset:
        model_->reset_overrides();
        break;
    case editor_command::defaults:
        if (!model_->presets().isEmpty())
            model_->choose_preset(model_->presets().constFirst().id);
        break;
    case editor_command::cancel: {
        const bool was_trial = trial_active_;
        trial_active_ = false;
        failure_.clear();
        failure_details_.clear();
        if (was_trial)
            emit trial_reverted();
        model_->revert();
        if (style_ == commit_style::dialog)
            emit finished(false);
        else
            set_flash(tr("Restored the saved appearance."));
        break;
    }
    case editor_command::trial:
        if (trial_.offered && trial_.unavailable.isEmpty()) {
            trial_active_ = true;
            emit trial_requested(model_->state());
            refresh();
        }
        break;
    case editor_command::save:
    case editor_command::apply:
        save(false);
        break;
    case editor_command::ok:
        if (model_->dirty())
            save(true);
        else
            emit finished(true);
        break;
    }
}

void appearance_editor::save(const bool close_after) {
    if (!model_ || pending_
        || last_save_id_ == std::numeric_limits<quint64>::max())
        return;
    retry_close_ = close_after;
    const quint64 id = ++last_save_id_;
    const appearance_state submitted = model_->state();
    pending_ = pending_save { id, submitted, close_after };
    failure_.clear();
    failure_details_.clear();
    refresh();
    emit save_requested(id, submitted);
}

void appearance_editor::report_saved(const quint64 id) {
    if (!pending_ || pending_->id != id || !model_)
        return;
    const auto submitted = *pending_;
    pending_.reset();
    // The host accepted and applied this exact state. New edits stay local.
    trial_active_ = false;
    failure_.clear();
    failure_details_.clear();
    model_->mark_saved(submitted.state);
    if (!model_->dirty())
        set_flash(
            style_ == commit_style::dialog ? tr("Applied.")
                                           : tr("Saved and applied.")
        );
    if (submitted.close_after && !model_->dirty())
        emit finished(true);
}

void appearance_editor::report_save_failed(
    const quint64 id, const QString& message, const QString& details
) {
    if (!pending_ || pending_->id != id)
        return;
    pending_.reset();
    revert_trial();
    failure_ = message;
    failure_details_ = details;
    refresh();
}

void appearance_editor::set_flash(const QString& text) {
    flash_ = text;
    refresh();
}

QList<QAbstractButton*> appearance_editor::preset_buttons() const {
    return preset_group_->buttons();
}

QList<QAbstractButton*> appearance_editor::family_buttons() const {
    return family_group_->buttons();
}

QList<QAbstractButton*> appearance_editor::option_buttons() const {
    QList<QAbstractButton*> buttons = option_group_->buttons();
    std::sort(
        buttons.begin(), buttons.end(),
        [this](QAbstractButton* a, QAbstractButton* b) {
            return option_group_->id(a) < option_group_->id(b);
        }
    );
    return buttons;
}

QAbstractButton* appearance_editor::command(const editor_command which) const {
    for (QAbstractButton* button : commands_)
        if (button->property("shared_ui_command").toInt()
            == static_cast<int>(which))
            return button;
    return nullptr;
}

QString appearance_editor::status_text() const { return status_->text(); }

QStringList appearance_editor::notices() const {
    QStringList out;
    for (const editor_notice* notice : notices_)
        out.append(notice->text());
    return out;
}

void appearance_editor::paintEvent(QPaintEvent*) {
    const material shown = model_ ? model_->presentation_material()
                                  : resolve_material(material_, profile_);
    const grounds g = grounds_of(shown, tokens_, palette());
    QPainter p(this);
    p.fillRect(rect(), g.body);
    for (QWidget* bar : { header_, footer_ })
        p.fillRect(bar->geometry(), g.bar);
    p.setPen(g.rule);
    p.drawLine(
        header_->geometry().bottomLeft(), header_->geometry().bottomRight()
    );
    p.drawLine(
        preset_bar_->geometry().bottomLeft(),
        preset_bar_->geometry().bottomRight()
    );
    p.drawLine(footer_->geometry().topLeft(), footer_->geometry().topRight());
    // Column rules and the preview ground, mapped from the body.
    if (auto* list
        = findChild<QWidget*>(QStringLiteral("shared_ui_families"))) {
        const QRect r(list->mapTo(this, QPoint()), list->size());
        if (body_->direction() == QBoxLayout::LeftToRight)
            p.drawLine(r.topRight(), r.bottomRight());
    }
    if (auto* side
        = findChild<QWidget*>(QStringLiteral("shared_ui_variants"))) {
        const QRect r(side->mapTo(this, QPoint()), side->size());
        if (body_->direction() == QBoxLayout::LeftToRight)
            p.drawLine(r.topLeft(), r.bottomLeft());
        if (host_box_->isVisible()) {
            const QRect h(host_box_->mapTo(this, QPoint()), host_box_->size());
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(
                g.rule.alpha() < 128 ? tokens_.accent : g.rule, 1, Qt::DashLine
            ));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(QRectF(h).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
        }
    }
    p.setRenderHint(QPainter::Antialiasing);
    const QRect preview(preview_->mapTo(this, QPoint()), preview_->size());
    if (preview_->isVisibleTo(this)) {
        p.setPen(g.rule);
        p.setBrush(g.preview);
        p.drawRoundedRect(QRectF(preview).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
    }
    if (shown == material::felt && preview_->isVisibleTo(this)) {
        // The felt's faint weave.
        QColor dot(255, 255, 255, 9);
        p.setPen(Qt::NoPen);
        p.setBrush(dot);
        for (int y = preview.top() + 4; y < preview.bottom() - 2; y += 4)
            for (int x = preview.left() + 4; x < preview.right() - 2; x += 4)
                p.drawRect(x, y, 1, 1);
    }
    if (!profile_tag_->isVisibleTo(this))
        return;
    const QRect tag(profile_tag_->mapTo(this, QPoint()), profile_tag_->size());
    QColor edge = shown == material::felt ? tokens_.accent : g.rule;
    edge.setAlphaF(shown == material::felt ? 0.45f : 1.0f);
    p.setPen(QPen(edge, 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(tag).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
}

void appearance_editor::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    adapt();
}

void appearance_editor::adapt() {
    const bool phone = profile_ == platform_profile::android;
    // Narrow windows stack the list, preview and variants.
    const bool narrow = phone || width() < 900;
    const auto flow = [](QWidget* w, const bool stacked) {
        dynamic_cast<QBoxLayout*>(w->layout())
            ->setDirection(
                stacked ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight
            );
    };
    body_->setDirection(
        narrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight
    );
    list_scroll_->setMaximumWidth(narrow ? QWIDGETSIZE_MAX : 340);
    side_->setMaximumWidth(narrow ? QWIDGETSIZE_MAX : 380);
    // A phone gets a title with its note under it, stacked presets, and a
    // component list whose rows open a detail screen.
    flow(header_, phone);
    flow(preset_bar_, phone);
    flow(preset_cards_, phone);
    header_note_->setAlignment(
        (phone ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter
    );
    brand_->setVisible(!phone && !identity_.brand.isEmpty());
    profile_tag_->setVisible(!phone);
    if (!phone)
        phone_detail_ = false;
    list_scroll_->setVisible(!phone || !phone_detail_);
    centre_->setVisible(!phone || phone_detail_);
    side_->setVisible(!phone || phone_detail_);
    preset_bar_->setVisible(!phone || !phone_detail_);
    back_->setVisible(phone && phone_detail_);
    update();
}

void appearance_editor::show_detail(const bool detail) {
    phone_detail_ = detail && profile_ == platform_profile::android;
    adapt();
    if (phone_detail_) {
        const QList<QAbstractButton*> options = option_buttons();
        for (QAbstractButton* card : options)
            if (card->isChecked())
                card->setFocus(Qt::OtherFocusReason);
    } else if (QAbstractButton* row = family_group_->checkedButton())
        row->setFocus(Qt::OtherFocusReason);
}

void appearance_editor::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        if (trial_active_) {
            trial_active_ = false;
            emit trial_reverted();
            refresh();
            set_flash(tr("Trial reverted. Your edits are kept here."));
            return event->accept();
        }
        if (phone_detail_) {
            show_detail(false);
            return event->accept();
        }
        if (style_ == commit_style::dialog) {
            run(editor_command::cancel);
            return event->accept();
        }
    }
    QWidget::keyPressEvent(event);
}

void appearance_editor::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        tokens_ = tokens_for(
            model_ ? model_->presentation_material() : material_, profile_,
            palette(), context_
        );
        preview_dirty_ = true;
        refresh();
    } else if (
        event->type() == QEvent::FontChange
        || event->type() == QEvent::StyleChange
    ) {
        preview_dirty_ = true;
        refresh();
    }
}

void appearance_editor::hideEvent(QHideEvent* event) {
    revert_trial();
    refresh();
    QWidget::hideEvent(event);
}

void appearance_editor::closeEvent(QCloseEvent* event) {
    revert_trial();
    if (pending_) {
        event->ignore();
        return;
    }
    run(editor_command::cancel);
    QWidget::closeEvent(event);
}
} // namespace shared_ui::qt
