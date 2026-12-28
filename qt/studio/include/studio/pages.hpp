#ifndef STUDIO_PAGES_HPP
#define STUDIO_PAGES_HPP

#include "studio/scenario.hpp"
#include "studio/widgets.hpp"

#include <QList>
#include <QString>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

class QWidget;

namespace studio {
struct variant_choice {
    variant_choice(
        const int id_, QString title_, QString note_,
        const bool available_ = true, QString reason_ = {}
    )
        : id(id_)
        , title(std::move(title_))
        , note(std::move(note_))
        , available(available_)
        , reason(std::move(reason_)) { }

    int id;
    QString title;
    QString note;
    bool available;
    QString reason;
};

struct accessibility_summary {
    QString role;
    QString name;
    QString first;
};

/// One catalogue entry: the real component on the stage plus what the Studio
/// reports about it. Pages own their component widgets.
class component_page {
public:
    virtual ~component_page();

    [[nodiscard]] virtual QString title() const = 0;
    [[nodiscard]] virtual QString code_name() const = 0;
    [[nodiscard]] virtual QString caption(const scenario& s) const = 0;

    [[nodiscard]] virtual QList<variant_choice>
    variants(const scenario&) const {
        return {};
    }

    [[nodiscard]] virtual int current_variant(const scenario&) const {
        return -1;
    }

    virtual void pick_variant(scenario&, int) const { }

    [[nodiscard]] virtual std::optional<shared_ui::qt::material>
    selected_material() const {
        return std::nullopt;
    }

    [[nodiscard]] virtual QList<scenario_state> states() const = 0;

    [[nodiscard]] virtual bool uses_sample() const { return true; }

    /// Label visibility and density belong to the readout.
    [[nodiscard]] virtual bool uses_presentation() const { return false; }

    [[nodiscard]] virtual QWidget* content() const = 0;
    virtual void apply(const scenario& s) = 0;
    [[nodiscard]] virtual QList<check> checks(const scenario& s) const = 0;
    [[nodiscard]] virtual accessibility_summary accessibility() const = 0;
    /// The widget the Focused state puts focus on.
    [[nodiscard]] virtual QWidget* focus_target() const = 0;

    /// Called when the component changes on its own (a resize elides a label
    /// or moves actions into overflow), so checks can follow.
    std::function<void()> changed;
};

[[nodiscard]] std::unique_ptr<component_page> make_readout_page();
[[nodiscard]] std::unique_ptr<component_page> make_action_page();
[[nodiscard]] std::unique_ptr<component_page> make_settings_page();
[[nodiscard]] std::unique_ptr<component_page> make_status_page();
[[nodiscard]] std::unique_ptr<component_page> make_controls_page();
[[nodiscard]] std::unique_ptr<component_page> make_editor_page();
[[nodiscard]] std::unique_ptr<component_page> make_phone_kit_page();
[[nodiscard]] std::unique_ptr<component_page> make_phone_forms_page();

/// Contrast of @p ink on @p ground as a check chip line.
[[nodiscard]] check
contrast_check(const QString& what, const QColor& ink, const QColor& ground);
} // namespace studio

#endif // STUDIO_PAGES_HPP
