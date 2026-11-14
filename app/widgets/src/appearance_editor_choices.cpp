#include "appearance_editor_internal.hpp"
#include <QAccessible>
#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QClipboard>
#include <QLabel>
#include <algorithm>

namespace shared_ui::qt {
using namespace editor_detail;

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

} // namespace shared_ui::qt
