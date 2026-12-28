#include "appearance_editor_internal.hpp"
#include "shared_ui/qt/style_sheet.hpp"
#include <QBoxLayout>
#include <QButtonGroup>
#include <QLabel>
#include <limits>
#include <utility>

namespace shared_ui::qt {
using namespace editor_detail;

appearance_editor::appearance_editor(appearance_model* model, QWidget* parent)
    : QWidget(parent)
    , model_(model) {
    setProperty("shared_ui_independent_preview", true);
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

} // namespace shared_ui::qt
