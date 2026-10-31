#include "shared_ui/qt/answer_panel.hpp"
#include "shared_ui/qt/presentation.hpp"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedLayout>
#include <algorithm>
#include <stdexcept>

namespace shared_ui::qt {
answer_panel::answer_panel(QWidget* parent)
    : QFrame(parent)
    , prompt_(new QWidget(this))
    , feedback_(new QWidget(this))
    , steps_(new QWidget(prompt_))
    , band_(new QLabel(feedback_))
    , pages_(new QStackedLayout(this))
    , prompt_layout_(new QBoxLayout(QBoxLayout::TopToBottom, prompt_))
    , row_(new QBoxLayout(QBoxLayout::LeftToRight))
    , step_row_(new QBoxLayout(QBoxLayout::LeftToRight, steps_))
    , commands_(new QBoxLayout(QBoxLayout::LeftToRight))
    , feedback_layout_(new QBoxLayout(QBoxLayout::TopToBottom, feedback_)) {
    set_presentation_role(*this, QStringLiteral("transparent"));
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    pages_->setContentsMargins(4, 4, 4, 4);
    pages_->setSpacing(2);
    for (auto* layout :
         { prompt_layout_, row_, step_row_, commands_, feedback_layout_ }) {
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(2);
    }
    step_row_->setSpacing(6);
    row_->addStretch();
    step_row_->addStretch();
    step_row_->addStretch();
    commands_->addStretch();
    commands_->addStretch();
    prompt_layout_->addLayout(row_);
    prompt_layout_->addWidget(steps_);
    prompt_layout_->addLayout(commands_);
    set_presentation_role(*band_, QStringLiteral("negative-band"));
    band_->setTextFormat(Qt::RichText);
    band_->hide();
    pages_->addWidget(prompt_);
    pages_->addWidget(feedback_);
    steps_->hide();
}

void answer_panel::set_widgets(const answer_widgets& widgets) {
    if (configured_)
        throw std::logic_error("answer_panel widgets are already configured");
    configured_ = true;
    caption_ = widgets.caption;
    heading_ = widgets.feedback_heading;
    message_ = widgets.feedback;
    proceed_ = widgets.proceed;
    if (caption_) {
        set_presentation_role(*caption_, QStringLiteral("caption"));
        row_->insertWidget(0, caption_);
    }
    for (auto* command : widgets.commands) {
        command_widgets_.append(command);
        commands_->insertWidget(commands_->count() - 1, command);
    }
    if (heading_) {
        set_presentation_role(*heading_, QStringLiteral("caption"));
        heading_->setWordWrap(true);
        heading_->setAlignment(Qt::AlignCenter);
        feedback_layout_->addWidget(heading_);
    }
    feedback_layout_->addWidget(band_);
    if (message_) {
        set_presentation_role(*message_, QStringLiteral("note"));
        message_->setWordWrap(true);
        feedback_layout_->addWidget(message_);
    }
    if (proceed_)
        feedback_layout_->addWidget(proceed_, 0, Qt::AlignCenter);
    set_editor(widgets.editor);
    restyle();
}

void answer_panel::set_editor(QWidget* editor) {
    if (editor_ == editor)
        return;
    if (editor_) {
        row_->removeWidget(editor_);
        step_row_->removeWidget(editor_);
        editor_->hide(); // remains owned, with its value/connections intact
    }
    editor_ = editor;
    if (editor_) {
        set_presentation_role(*editor_, QStringLiteral("figure"));
        row_->insertWidget(caption_ ? 1 : 0, editor_);
        editor_->show();
        if (caption_)
            caption_->setBuddy(editor_);
    }
    restyle();
    tab_order();
}

void answer_panel::set_steps(const QList<answer_step>& steps) {
    for (const auto& step : step_buttons_) {
        if (step.button) {
            step_row_->removeWidget(step.button);
            step.button->removeEventFilter(this);
            step.button->hide();
        }
    }
    step_buttons_ = steps;
    for (const auto& step : step_buttons_) {
        if (!step.button)
            continue;
        step_row_->insertWidget(step_row_->count() - 1, step.button);
        if (auto* button = qobject_cast<QPushButton*>(step.button))
            button->setAutoDefault(false);
        step.button->installEventFilter(this);
        step.button->show();
    }
    restyle();
    tab_order();
}

void answer_panel::add_notice(QWidget* notice) {
    prompt_layout_->insertWidget(1 + notices_, notice);
    ++notices_;
}

void answer_panel::tab_order() {
    QWidget* previous = editor_;
    const auto append = [&previous](QWidget* next) {
        if (previous && next)
            QWidget::setTabOrder(previous, next);
        if (next)
            previous = next;
    };
    for (const auto& step : step_buttons_)
        append(step.button);
    for (const auto& command : command_widgets_)
        append(command);
    append(proceed_);
}

void answer_panel::set_variants(
    const answer_variant answer, const answer_feedback_variant feedback
) {
    variant_ = answer;
    feedback_variant_ = feedback;
    restyle();
}

void answer_panel::show_feedback(const bool visible) {
    pages_->setCurrentWidget(visible ? feedback_ : prompt_);
    prompt_->setVisible(!visible);
    feedback_->setVisible(visible);
    updateGeometry();
}

void answer_panel::set_available_area(const QSize& area) {
    if (area_ == area)
        return;
    area_ = area;
    restyle();
}

void answer_panel::set_feedback_fields(
    const QList<answer_feedback_field>& fields
) {
    fields_ = fields;
    refresh_band();
}

void answer_panel::refresh_band() {
    const auto presentation = presentation_for(*this);
    const bool show = presentation.value == material::felt
        && presentation.profile != platform_profile::android
        && feedback_variant_ == answer_feedback_variant::stamp
        && fields_.size() == 2;
    band_->setVisible(show);
    if (!show)
        return;
    const auto t = material_for(*this, material::felt);
    band_->setText(
        QStringLiteral(
            "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>"
            "<td valign=\"bottom\" style=\"font-family:'%1'; font-size:10px; "
            "letter-spacing:1px; color:rgba(255,255,255,0.8);\">%2 %3</td>"
            "<td align=\"right\" valign=\"bottom\" style=\"font-family:'%1'; "
            "font-size:10px; letter-spacing:1px; "
            "color:rgba(255,255,255,0.8);\">%4 <span style=\"font-size:24px; "
            "font-weight:700; color:#ffffff; letter-spacing:0px;\">%5</span>"
            "</td></tr></table>"
        )
            .arg(
                t.mono_family.toHtmlEscaped(), fields_[0].label.toHtmlEscaped(),
                fields_[0].value.toHtmlEscaped(),
                fields_[1].label.toHtmlEscaped(),
                fields_[1].value.toHtmlEscaped()
            )
    );
}

void answer_panel::restyle() {
    if (restyling_ || !configured_)
        return;
    restyling_ = true;
    const auto presentation = presentation_for(*this);
    bool scoped = false;
    for (auto* at = static_cast<QWidget*>(this); at; at = at->parentWidget()) {
        if (at->property("appearance_scope_object").isValid()) {
            scoped = true;
            break;
        }
    }
    if (scoped && presentation.profile != platform_profile::android)
        had_desktop_scope_ = true;
    const bool decorated = scoped || had_desktop_scope_;
    const bool felt = presentation.value == material::felt
        && presentation.profile != platform_profile::android;
    const bool chips = variant_ == answer_variant::chips
        && presentation.profile != platform_profile::android;
    const bool ring = felt && chips;
    const bool inline_figure = felt && !chips;
    QPointer<QWidget> focused = QApplication::focusWidget();
    const bool step_focus = focused && steps_->isAncestorOf(focused);
    prompt_layout_->setDirection(
        inline_figure ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom
    );
    prompt_layout_->setSpacing(inline_figure ? 20 : (felt ? 12 : 2));
    row_->setDirection(
        felt ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight
    );
    row_->setSpacing(felt ? 8 : 2);
    const Qt::Alignment align
        = inline_figure ? Qt::AlignLeft : Qt::AlignHCenter;
    if (caption_) {
        row_->setAlignment(caption_, felt ? align : Qt::Alignment());
        caption_->setMaximumHeight(ring ? 0 : QWIDGETSIZE_MAX);
    }
    if (editor_) {
        const bool shown = !editor_->isHidden()
            || !editor_->testAttribute(Qt::WA_WState_ExplicitShowHide);
        if (ring && step_row_->indexOf(editor_) < 0) {
            row_->removeWidget(editor_);
            step_row_->insertWidget(step_row_->count() / 2, editor_);
            editor_->setVisible(shown);
        } else if (!ring && step_row_->indexOf(editor_) >= 0) {
            step_row_->removeWidget(editor_);
            row_->insertWidget(caption_ ? 1 : 0, editor_);
            editor_->setVisible(shown);
        }
        row_->setAlignment(editor_, felt ? align : Qt::Alignment());
        const auto alignment
            = ring ? Qt::AlignCenter : Qt::AlignLeft | Qt::AlignVCenter;
        if (auto* spin = qobject_cast<QAbstractSpinBox*>(editor_)) {
            spin->setButtonSymbols(
                chips || felt ? QAbstractSpinBox::NoButtons
                              : QAbstractSpinBox::UpDownArrows
            );
            spin->setAlignment(alignment);
        } else if (auto* line = qobject_cast<QLineEdit*>(editor_)) {
            line->setAlignment(alignment);
        }
        const int extent = chips
            ? std::clamp(
                  static_cast<int>(
                      std::min(area_.width(), area_.height()) * 0.26
                  ),
                  56, 88
              )
            : std::clamp(
                  static_cast<int>(
                      std::min(area_.width(), area_.height()) * 0.15
                  ),
                  22, 54
              );
        // Preserve host decoration until the actual scope is applied, rather
        // than temporarily treating an Android editor as desktop Qt.
        if (decorated)
            decorate_numeric_figure(*editor_, extent, chips);
    }
    steps_->setVisible(chips);
    step_row_->setSpacing(ring ? 8 : 6);
    commands_->setSpacing(felt ? 8 : 2);
    commands_->setContentsMargins(0, 0, 0, inline_figure ? 12 : 0);
    prompt_layout_->setAlignment(
        commands_, inline_figure ? Qt::AlignBottom : Qt::Alignment()
    );
    for (auto* layout : { prompt_layout_, feedback_layout_ })
        layout->setContentsMargins(
            felt ? QMargins(20, 14, 20, 14) : QMargins()
        );
    for (const auto& step : step_buttons_)
        if (decorated && step.button)
            decorate_step_button(*step.button, step.direction, step.emphasized);
    const bool stamp = feedback_variant_ == answer_feedback_variant::stamp
        && presentation.profile != platform_profile::android;
    if (heading_) {
        heading_->setVisible(stamp);
        const auto sheet
            = felt ? QString() : QStringLiteral("font-weight: 700;");
        if (heading_->styleSheet() != sheet)
            heading_->setStyleSheet(sheet);
    }
    if (message_) {
        const auto sheet = stamp && !felt
            ? QStringLiteral(
                  "QLabel { font-weight: 600; border: 2px solid %1; "
                  "border-radius: 4px; padding: 8px; }"
              )
                  .arg(tokens_for(
                           material::felt, presentation.profile, palette()
                  )
                           .accent.name())
            : QString();
        if (message_->styleSheet() != sheet)
            message_->setStyleSheet(sheet);
    }
    refresh_band();
    tab_order();
    prompt_->updateGeometry();
    feedback_->updateGeometry();
    updateGeometry();
    if (step_focus && !chips && editor_ && editor_->isVisible()
        && editor_->isEnabled())
        editor_->setFocus(Qt::OtherFocusReason);
    else if (
        focused && focused->isVisible() && focused->isEnabled()
        && !focused->hasFocus()
    )
        focused->setFocus(Qt::OtherFocusReason);
    restyling_ = false;
}

void answer_panel::changeEvent(QEvent* event) {
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::StyleChange)
        restyle();
}

bool answer_panel::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::KeyPress) {
        const auto* key = dynamic_cast<QKeyEvent*>(event);
        if (key
            && (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)) {
            if (auto* button = qobject_cast<QAbstractButton*>(watched)) {
                if (!key->isAutoRepeat())
                    button->click();
                return true;
            }
        }
    }
    return QFrame::eventFilter(watched, event);
}
} // namespace shared_ui::qt
