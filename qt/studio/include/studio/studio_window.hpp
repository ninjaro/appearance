#ifndef STUDIO_STUDIO_WINDOW_HPP
#define STUDIO_STUDIO_WINDOW_HPP

#include "shared_ui/qt/flow_layout.hpp"

#include "studio/pages.hpp"
#include "studio/scenario.hpp"

#include <QMainWindow>
#include <QString>

#include <map>
#include <memory>

class QCheckBox;
class QLabel;
class QListWidget;
class QSlider;
class QWidget;

namespace studio {

class segmented;
class host_surface;
class device_frame;

/// The standalone component Studio: exercises the real shared components with
/// synthetic content, without any host application.
class studio_window final : public QMainWindow {
    Q_OBJECT
public:
    explicit studio_window(QWidget* parent = nullptr);
    ~studio_window() override;

    void set_scenario(const scenario& value);

    [[nodiscard]] const scenario& current() const { return scenario_; }

    [[nodiscard]] component_page* page() const;

private:
    QWidget* build_toolbar();
    QWidget* build_catalogue();
    QWidget* build_stage();
    QWidget* build_inspector();
    void apply();
    void update_checks();
    void update_accessibility_summary();

    std::map<component_kind, std::unique_ptr<component_page>> pages_;
    scenario scenario_;
    bool applying_ = false;
    component_kind shown_variants_for_ = component_kind::readout;
    bool variants_rebuilt_ = false;

    segmented* profiles_ = nullptr;
    segmented* materials_ = nullptr;
    segmented* samples_ = nullptr;
    segmented* variants_ = nullptr;
    segmented* states_ = nullptr;
    segmented* lengths_ = nullptr;
    segmented* directions_ = nullptr;
    segmented* densities_ = nullptr;
    QWidget* presentation_ = nullptr;
    QListWidget* catalogue_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* code_name_ = nullptr;
    QLabel* profile_note_ = nullptr;
    QLabel* stage_caption_ = nullptr;
    QLabel* simulation_banner_ = nullptr;
    device_frame* frame_ = nullptr;
    host_surface* surface_ = nullptr;
    QWidget* checks_ = nullptr;
    shared_ui::qt::flow_layout* checks_layout_ = nullptr;
    QSlider* width_slider_ = nullptr;
    QLabel* width_label_ = nullptr;
    QCheckBox* labels_box_ = nullptr;
    QLabel* a11y_role_ = nullptr;
    QLabel* a11y_name_ = nullptr;
    QLabel* a11y_first_ = nullptr;
};
} // namespace studio

#endif // STUDIO_STUDIO_WINDOW_HPP
