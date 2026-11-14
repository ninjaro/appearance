#include "appearance_editor_internal.hpp"
#include "shared_ui/qt/style_sheet.hpp"
#include <QBoxLayout>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QEvent>
#include <QFrame>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QScrollArea>

namespace shared_ui::qt {
using namespace editor_detail;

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
