#include "shared_ui/qt/learning_guide.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/touch_layouts.hpp"

#include <QBoxLayout>
#include <QScrollBar>
#include <QShortcut>
#include <QStackedWidget>

namespace shared_ui::qt {
namespace {
    using style = touch_button_style;

    auto*
    action(const char* id, const QString& text, style look = style::secondary) {
        auto* button = new touch_button(text, look);
        button->setObjectName(QString::fromLatin1(id));
        // A scroll can begin on a button. Keep the exercise's keyboard
        // target until the reader deliberately tabs to navigation.
        button->setFocusPolicy(Qt::TabFocus);
        button->setMinimumHeight(44);
        return button;
    }

    auto* words(const QString& text, touch_type type = touch_type::body) {
        auto* label = new touch_label(text, type);
        label->setWordWrap(true);
        label->setTextFormat(Qt::PlainText);
        label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        return label;
    }

    QVBoxLayout* column(QWidget* page) {
        auto* box = new QVBoxLayout(page);
        box->setContentsMargins(12, 8, 12, 8);
        box->setSpacing(8);
        return box;
    }

    // Exit and Back stay within reach even if the body needs to scroll.
    QWidget*
    sheet(std::initializer_list<QWidget*> controls, QScrollArea* body) {
        // A dialog has its own native palette. Paint the same material as
        // our labels even in a light desktop hosting a dark preview.
        auto* page = new touch_panel(touch_surface::ground);
        auto* layout = column(page);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        auto* navigation = touch_row_layout(controls);
        navigation->setContentsMargins(12, 8, 12, 0);
        layout->addLayout(navigation);
        layout->addWidget(body, 1);
        return page;
    }
}

learning_guide::learning_guide(const QString& title, QWidget* parent)
    : QDialog(parent)
    , pages_(new QStackedWidget(this))
    , exercise_(new QWidget)
    , split_(new QBoxLayout(QBoxLayout::TopToBottom, exercise_)) {
    setObjectName(QStringLiteral("learning_guide"));
    setWindowTitle(title);
    setModal(true);
    if (parent)
        apply_presentation(*this, presentation_for(*parent));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(pages_);

    auto* menu = new QWidget;
    auto* choices = column(menu);
    auto* close = action("learning_exit", tr("Exit"), style::ghost);
    auto* rules = action("learning_rules", tr("Rules"));
    auto* skip = action("learning_skip", tr("Skip"), style::ghost);
    choices->addSpacing(12);
    choices->addWidget(words(title, touch_type::heading));
    objective_ = words({});
    choices->addWidget(objective_);
    choices->addSpacing(12);
    start_ = action("learning_start", tr("Start tutorial"), style::primary);
    reset_ = action("learning_reset", tr("Restart tutorial"));
    auto* practice = action("learning_practice", tr("Practice"));
    choices->addWidget(start_);
    choices->addWidget(reset_);
    choices->addWidget(practice);
    choices->addStretch();
    pages_->addWidget(sheet({ close, rules, skip }, new touch_scroll(menu)));
    connect(close, &QAbstractButton::clicked, this, &learning_guide::reject);
    connect(skip, &QAbstractButton::clicked, this, &learning_guide::skipped);
    connect(
        rules, &QAbstractButton::clicked, this, &learning_guide::open_rules
    );
    connect(
        start_, &QAbstractButton::clicked, this,
        &learning_guide::tutorial_requested
    );
    connect(
        reset_, &QAbstractButton::clicked, this,
        &learning_guide::restart_requested
    );
    connect(
        practice, &QAbstractButton::clicked, this,
        &learning_guide::practice_requested
    );

    auto* reader = new QWidget;
    auto* book = column(reader);
    back_ = action("learning_rules_back", tr("Back"));
    book->addWidget(words(title, touch_type::heading));
    rule_text_ = words({});
    rule_text_->setObjectName(QStringLiteral("learning_rulebook"));
    book->addWidget(rule_text_);
    book->addStretch();
    rules_ = sheet({ back_ }, new touch_scroll(reader));
    pages_->addWidget(rules_);
    connect(back_, &QAbstractButton::clicked, this, &learning_guide::reject);

    auto* instructions = new QWidget;
    panel_ = column(instructions);
    auto* exit = action("learning_leave", tr("Exit"), style::ghost);
    auto* help = action("learning_help", tr("Rules"));
    skip_ = action("learning_skip_steps", tr("Skip"), style::ghost);
    progress_ = words({}, touch_type::item);
    progress_->setObjectName(QStringLiteral("learning_progress"));
    details_ = words({});
    details_->setObjectName(QStringLiteral("learning_instructions"));
    panel_->addWidget(progress_);
    panel_->addWidget(details_);
    previous_ = action("learning_previous", tr("Previous"));
    auto* restart = action("learning_restart", tr("Restart"));
    practice_ = action("learning_try", tr("Practice"), style::primary);
    panel_->addLayout(touch_row_layout({ previous_, restart, practice_ }));
    panel_->addStretch();
    split_->setContentsMargins(0, 0, 0, 0);
    split_->setSpacing(0);
    instructions_ = new touch_scroll(instructions);
    instructions_->setFocusPolicy(Qt::TabFocus);
    split_->addWidget(sheet({ exit, help, skip_ }, instructions_));
    pages_->addWidget(exercise_);
    connect(exit, &QAbstractButton::clicked, this, &learning_guide::reject);
    connect(help, &QAbstractButton::clicked, this, &learning_guide::open_rules);
    connect(skip_, &QAbstractButton::clicked, this, &learning_guide::skipped);
    connect(
        previous_, &QAbstractButton::clicked, this,
        &learning_guide::previous_requested
    );
    connect(
        restart, &QAbstractButton::clicked, this,
        &learning_guide::restart_requested
    );
    connect(
        practice_, &QAbstractButton::clicked, this,
        &learning_guide::practice_requested
    );
    new QShortcut(QKeySequence(Qt::Key_Back), this, [this] { reject(); });
    new QShortcut(QKeySequence(Qt::Key_Escape), this, [this] { reject(); });
    resize(560, 700);
}

void learning_guide::introduce(
    const QString& objective, const QString& rules, bool resumable
) {
    objective_->setText(objective);
    rule_text_->setText(rules);
    reset_->setVisible(resumable);
    start_->setText(resumable ? tr("Resume tutorial") : tr("Start tutorial"));
    start_->setFocus(Qt::OtherFocusReason);
}

void learning_guide::set_exercise(QWidget& surface, QWidget* actions) {
    surface_ = &surface;
    surface.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    split_->insertWidget(0, &surface);
    if (actions)
        panel_->insertWidget(panel_->indexOf(details_) + 1, actions);
    arrange();
}

void learning_guide::arrange() {
    const bool wide = width() > height() && width() >= 500;
    split_->setDirection(
        wide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom
    );
    // Keep instructions scrollable at large type sizes, with a square area
    // for the active surface even on short landscape screens.
    if (surface_) {
        const int space = wide ? width() : height();
        const int side = wide ? height() : width();
        const int stage = std::min(side, std::max(space / 2, space - 270));
        split_->setStretch(0, stage);
        split_->setStretch(1, space - stage);
    }
}

void learning_guide::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);
    arrange();
}

void learning_guide::present(const QString& title, const QString& text) {
    progress_->setText(title);
    details_->setText(text);
    pages_->setCurrentWidget(exercise_);
    instructions_->verticalScrollBar()->setValue(0);
}

void learning_guide::show_step(
    int step, int total, const QString& instructions
) {
    previous_->show();
    previous_->setEnabled(step > 1);
    skip_->show();
    practice_->hide();
    present(tr("Step %1 of %2").arg(step).arg(total), instructions);
}

void learning_guide::show_practice(const QString& instructions) {
    previous_->hide();
    skip_->hide();
    practice_->hide();
    present(tr("Practice"), instructions);
}

void learning_guide::show_result(const QString& feedback) {
    previous_->hide();
    skip_->hide();
    practice_->show();
    present(tr("Complete"), feedback);
    practice_->setFocus(Qt::OtherFocusReason);
}

void learning_guide::open_rules() {
    return_focus_ = focusWidget();
    return_page_ = pages_->currentWidget();
    pages_->setCurrentWidget(rules_);
    back_->setFocus(Qt::OtherFocusReason);
}

void learning_guide::reject() {
    if (pages_->currentWidget() == rules_) {
        pages_->setCurrentWidget(return_page_);
        if (return_focus_)
            return_focus_->setFocus(Qt::OtherFocusReason);
        return;
    }
    QDialog::reject();
}
} // namespace shared_ui::qt
