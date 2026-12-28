#ifndef SHARED_UI_QT_SCENE_TRANSITION_HPP
#define SHARED_UI_QT_SCENE_TRANSITION_HPP

#include "shared_ui/qt/item_scene.hpp"
#include <QPointer>
#include <functional>

class QVariantAnimation;

namespace shared_ui::qt {
struct scene_path {
    QRectF from;
    QRectF to;
};

/// The caller supplies approved paths in a stable order, independently of how
/// its domain identifies items. Native controls follow frame paths only.
struct scene_track {
    QPointer<QWidget> surface;
    QPointer<QWidget> canvas;
    scene_path frame;
    scene_path content;
    qreal rotation = 0.0;
};

struct scene_sample {
    QRect frame;
    QRect content;
    qreal rotation = 0.0;
    qreal target_rotation = 0.0;
};

/// A non-interactive layer below native children. Owns one visual timeline,
/// clipping, frame-before-content composition and temporary canvas suppression.
/// It owns no item images, domain model, placement algorithm or raster demands.
class scene_transition final : public QWidget {
    Q_OBJECT
public:
    using renderer = std::function<
        void(QPainter&, qsizetype, const QSize&, qreal, item_scene_layer)>;

    explicit scene_transition(QWidget& root);
    ~scene_transition() override;
    /// Replace the entire cohort, initially at its endpoints. Does not emit
    /// finished. Clear before destroying domain state captured by the renderer.
    void reset(const QList<scene_track>& tracks, renderer paint);
    /// Retarget from approved rectangles, retaining the sampled visual angle.
    /// A running content transition stays separated through a resize retarget.
    /// Rejects invalid paths/cohort changes before altering the active scene.
    void transition(const QList<scene_track>& tracks, bool move_content);
    /// Stop without discarding the cohort or emitting completion; useful before
    /// the host closes dependent views. Retargeting can still sample this pose.
    void cancel();
    void complete();
    void clear();
    void set_animation_enabled(bool enabled);

    [[nodiscard]] qreal progress() const;
    [[nodiscard]] scene_sample sample(qsizetype index) const;

    [[nodiscard]] bool active() const { return active_; }

    [[nodiscard]] bool moving_content() const { return active_ && separate_; }

    [[nodiscard]] qsizetype count() const { return tracks_.size(); }

signals:
    /// New samples are available. The host projects native boxes/orientation
    /// together, preserving its resize ordering. Never advances application
    /// time.
    void frame_changed();
    void finished();

protected:
    bool eventFilter(QObject* object, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void validate(const QList<scene_track>& tracks) const;
    void apply_frame();
    void advance();
    [[nodiscard]] int duration() const;
    QPointer<QWidget> root_;
    QVariantAnimation* animation_;
    QList<scene_track> tracks_;
    QList<qreal> rotation_from_;
    renderer renderer_;
    quint64 revision_ = 0;
    bool enabled_ = true;
    bool active_ = false;
    bool separate_ = false;
};
} // namespace shared_ui::qt
#endif
