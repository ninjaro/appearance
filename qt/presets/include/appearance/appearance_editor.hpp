#ifndef SHARED_UI_QT_APPEARANCE_EDITOR_HPP
#define SHARED_UI_QT_APPEARANCE_EDITOR_HPP

#include "appearance/appearance_model.hpp"
#include "shared_ui/qt/material.hpp"

#include <QList>
#include <QPointer>
#include <QString>
#include <QWidget>

#include <functional>

class QAbstractButton;
class QBoxLayout;
class QButtonGroup;
class QFrame;
class QLabel;
class QVBoxLayout;

namespace shared_ui::qt {
/// Save/Cancel with an optional live trial (Kcuckoounter), or a settings
/// dialog's Defaults/Cancel/Apply/OK (Yodau, Chess Tales).
enum class commit_style { save_cancel, dialog };

enum class editor_command { reset, cancel, trial, save, defaults, apply, ok };

/// Who opened the editor, as its header shows it.
struct editor_identity {
    QString brand; // e.g. "Kcuckoounter"
    QString title; // e.g. "Appearance"
    QString note; // what the editor does not touch
};

/// Whether the host can apply edits to its live UI before they are saved.
/// Unsafe moments (a recording) are the host's call; @p unavailable says why.
struct trial_policy {
    bool offered = false;
    QString label; // e.g. "Try on table"
    QString unavailable; // shown instead of offering the trial
    QString running_note; // e.g. "Gameplay keeps running."
};

class editor_notice;

/// The host-integrated Appearance editor. It lists only the families the host
/// declared on its model, with their supported/available/visible state, the
/// presets, each family's variants and the preset default, a preview the host
/// builds from real components, and host-owned settings shown for
/// convenience. The host stores what save_requested() hands it and reports the
/// outcome; the editor never writes preferences or applies anything itself.
class appearance_editor final : public QWidget {
    Q_OBJECT
public:
    /// Builds the preview of @p option for @p family; the editor owns the
    /// returned widget until the next preview.
    using preview_factory
        = std::function<QWidget*(const QString& family, const QString& option)>;

    explicit appearance_editor(
        appearance_model* model, QWidget* parent = nullptr
    );
    ~appearance_editor() override;

    void set_identity(const editor_identity& identity);
    void set_commit_style(commit_style style);

    [[nodiscard]] commit_style style() const { return style_; }

    void set_trial(const trial_policy& policy);
    void set_preview_factory(preview_factory factory);
    /// Host state changed without a model edit. Rebuilds only the preview.
    void invalidate_preview();
    void set_preview_caption(const QString& caption);
    /// Takes ownership of an unparented panel; replacement deletes the old
    /// panel. Host retains its meaning, not its lifetime. nullptr removes the
    /// panel.
    void set_host_panel(QWidget* panel, const QString& caption);
    void set_presentation(
        material value, platform_profile profile,
        const material_context& context = {}
    );

    [[nodiscard]] const material_tokens& tokens() const { return tokens_; }

    void select_family(const QString& id);

    [[nodiscard]] QString selected_family() const { return selected_; }

    /// IDs are editor-local, monotonic, and must accompany asynchronous
    /// replies. One save may be in flight; edits remain allowed. Stale replies
    /// are ignored.
    void report_saved(quint64 id);
    void report_save_failed(
        quint64 id, const QString& message, const QString& details
    );

    [[nodiscard]] bool save_pending() const { return pending_.has_value(); }

    [[nodiscard]] bool trial_active() const { return trial_active_; }

    [[nodiscard]] QList<QAbstractButton*> preset_buttons() const;
    [[nodiscard]] QList<QAbstractButton*> family_buttons() const;
    /// The preset-default card first, then one per option.
    [[nodiscard]] QList<QAbstractButton*> option_buttons() const;
    [[nodiscard]] QAbstractButton* command(editor_command which) const;
    [[nodiscard]] QString status_text() const;
    [[nodiscard]] QStringList notices() const;

    /// Android: whether a family's detail screen is showing instead of the
    /// list.
    [[nodiscard]] bool showing_detail() const { return phone_detail_; }

signals:
    /// Apply @p state to the live UI for a trial (again on each edit).
    void trial_requested(const shared_ui::qt::appearance_state& state);
    /// Restore the saved look; edits stay in the editor.
    void trial_reverted();
    // Store @p state and apply it; answer with report_saved/failed.
    void
    save_requested(quint64 id, const shared_ui::qt::appearance_state& state);
    /// Dialog style: OK after a successful save, or Cancel.
    void finished(bool accepted);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void changeEvent(QEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void build();
    /// Desktop columns, a stacked narrow desktop, or Android's list and
    /// detail screens.
    void adapt();
    void show_detail(bool detail);
    void restyle();
    void refresh();
    void rebuild_presets();
    void rebuild_families();
    void rebuild_options();
    void rebuild_preview();
    void rebuild_notices();
    void run(editor_command which);
    void save(bool close_after);
    void revert_trial();
    void set_flash(const QString& text);
    [[nodiscard]] QString
    option_label(const QString& family, const QString& option) const;
    [[nodiscard]] QString preset_label(const QString& id) const;
    [[nodiscard]] QString trial_summary() const;
    [[nodiscard]] bool kit() const;

    QPointer<appearance_model> model_;
    editor_identity identity_;
    commit_style style_ = commit_style::save_cancel;
    trial_policy trial_;
    preview_factory preview_factory_;
    QString preview_caption_;
    material material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    material_tokens tokens_;
    material_context context_;
    QString selected_;
    QString options_for_;
    QString flash_;
    QString failure_;
    QString failure_details_;
    bool trial_active_ = false;

    struct pending_save {
        quint64 id;
        appearance_state state;
        bool close_after;
    };

    std::optional<pending_save> pending_;
    quint64 last_save_id_ = 0;
    bool preview_dirty_ = true;
    bool retry_close_ = false;
    bool refreshing_ = false;
    bool phone_detail_ = false;

    QWidget* header_ = nullptr;
    QLabel* brand_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* profile_tag_ = nullptr;
    QLabel* header_note_ = nullptr;
    QWidget* preset_bar_ = nullptr;
    QLabel* preset_caption_ = nullptr;
    QWidget* preset_cards_ = nullptr;
    QButtonGroup* preset_group_ = nullptr;
    QLabel* override_note_ = nullptr;
    QVBoxLayout* notice_column_ = nullptr;
    QList<editor_notice*> notices_;
    QBoxLayout* body_ = nullptr;
    QWidget* list_scroll_ = nullptr;
    QWidget* centre_ = nullptr;
    QWidget* side_ = nullptr;
    QAbstractButton* back_ = nullptr;
    QWidget* family_list_ = nullptr;
    QButtonGroup* family_group_ = nullptr;
    QLabel* family_title_ = nullptr;
    QLabel* family_state_ = nullptr;
    QFrame* preview_ = nullptr;
    QLabel* preview_caption_label_ = nullptr;
    QPointer<QWidget> preview_content_;
    QLabel* variant_caption_ = nullptr;
    QWidget* option_cards_ = nullptr;
    QButtonGroup* option_group_ = nullptr;
    QLabel* option_note_ = nullptr;
    QWidget* host_box_ = nullptr;
    QLabel* host_caption_ = nullptr;
    QPointer<QWidget> host_panel_;
    QWidget* footer_ = nullptr;
    QLabel* status_ = nullptr;
    QList<QAbstractButton*> commands_;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_APPEARANCE_EDITOR_HPP
