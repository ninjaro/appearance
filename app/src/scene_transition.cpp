#include "shared_ui/qt/scene_transition.hpp"
#include <QEvent>
#include <QPainter>
#include <QSignalBlocker>
#include <QStyle>
#include <QVariantAnimation>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace shared_ui::qt {
namespace {
    bool valid_box(const QRectF& box) {
        constexpr auto limit = std::numeric_limits<int>::max() / 2;
        return std::isfinite(box.x()) && std::isfinite(box.y())
            && std::isfinite(box.width()) && std::isfinite(box.height())
            && box.width() >= 1 && box.height() >= 1
            && std::abs(box.x()) < limit && std::abs(box.y()) < limit
            && box.width() < limit && box.height() < limit;
    }

    QRect sample_box(const scene_path& path, qreal progress) {
        // Match native logical-pixel truncation, including both endpoints.
        return {
            static_cast<int>(std::lerp(path.from.x(), path.to.x(), progress)),
            static_cast<int>(std::lerp(path.from.y(), path.to.y(), progress)),
            static_cast<int>(
                std::lerp(path.from.width(), path.to.width(), progress)
            ),
            static_cast<int>(
                std::lerp(path.from.height(), path.to.height(), progress)
            )
        };
    }
}

scene_transition::scene_transition(QWidget& root)
    : QWidget(&root)
    , root_(&root)
    , animation_(new QVariantAnimation(this)) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setFocusPolicy(Qt::NoFocus);
    hide();
    root.installEventFilter(this);
    connect(&root, &QObject::destroyed, this, &scene_transition::clear);
    enabled_ = presentation_for(root).profile != platform_profile::android;
    animation_->setStartValue(0.0);
    animation_->setEndValue(1.0);
    animation_->setEasingCurve(QEasingCurve::InOutCubic);
    animation_->setCurrentTime(animation_->duration());
    connect(animation_, &QVariantAnimation::valueChanged, this, [this] {
        advance();
    });
    connect(
        animation_, &QVariantAnimation::finished, this,
        &scene_transition::complete
    );
}

scene_transition::~scene_transition() { clear(); }

void scene_transition::validate(const QList<scene_track>& tracks) const {
    QList<QWidget*> surfaces;
    QList<QWidget*> canvases;
    for (const auto& track : tracks) {
        if (!root_ || !track.surface || !track.canvas || track.surface == this
            || !root_->isAncestorOf(track.surface)
            || (track.surface != track.canvas
                && !track.surface->isAncestorOf(track.canvas))
            || surfaces.contains(track.surface)
            || canvases.contains(track.canvas) || !valid_box(track.frame.from)
            || !valid_box(track.frame.to) || !valid_box(track.content.from)
            || !valid_box(track.content.to) || !std::isfinite(track.rotation)
            || track.rotation < 0 || track.rotation > 90)
            throw std::invalid_argument("invalid scene track");
        surfaces.append(track.surface);
        canvases.append(track.canvas);
    }
}

void scene_transition::reset(const QList<scene_track>& tracks, renderer paint) {
    validate(tracks);
    if (!tracks.isEmpty() && !paint)
        throw std::invalid_argument("missing scene renderer");
    // Allocate the new cohort before touching the old one.
    auto next = tracks;
    QList<qreal> rotations;
    for (const auto& track : tracks)
        rotations.append(track.rotation);
    clear();
    tracks_ = std::move(next);
    rotation_from_ = std::move(rotations);
    renderer_ = std::move(paint);
    for (const auto& track : tracks_)
        track.canvas->installEventFilter(this);
    apply_frame();
}

void scene_transition::transition(
    const QList<scene_track>& tracks, bool move_content
) {
    validate(tracks);
    if (tracks.size() != tracks_.size())
        throw std::invalid_argument("scene cohort changed");
    QList<qreal> rotations;
    for (qsizetype i = 0; i < tracks.size(); ++i) {
        if (tracks[i].surface != tracks_[i].surface
            || tracks[i].canvas != tracks_[i].canvas)
            throw std::invalid_argument("scene cohort changed");
        rotations.append(sample(i).rotation);
    }
    auto next = tracks;
    const bool separate = move_content || moving_content();
    const int milliseconds = duration();
    {
        const QSignalBlocker block(animation_);
        animation_->stop();
        animation_->setCurrentTime(0);
        animation_->setDuration(std::max(1, milliseconds));
    }
    tracks_ = std::move(next);
    rotation_from_ = std::move(rotations);
    active_ = true;
    separate_ = separate;
    const auto revision = ++revision_;
    const QPointer<scene_transition> guard(this);
    if (!milliseconds) {
        complete();
        return;
    }
    apply_frame();
    if (guard && revision == revision_ && active_)
        animation_->start();
}

qreal scene_transition::progress() const {
    return animation_->currentValue().toReal();
}

scene_sample scene_transition::sample(qsizetype index) const {
    if (index < 0 || index >= tracks_.size())
        throw std::out_of_range("scene track index");
    const auto& track = tracks_[index];
    return { sample_box(track.frame, progress()),
             sample_box(track.content, progress()),
             std::lerp(rotation_from_[index], track.rotation, progress()),
             track.rotation };
}

int scene_transition::duration() const {
    return !enabled_ || !root_ || !root_->isVisible()
        ? 0
        : std::clamp(
              root_->style()->styleHint(
                  QStyle::SH_Widget_Animation_Duration, nullptr, root_
              ),
              0, 250
          );
}

void scene_transition::set_animation_enabled(bool enabled) {
    enabled_ = enabled;
    if (!enabled)
        complete();
}

void scene_transition::advance() {
    if (!active_)
        return;
    if (progress() == 1.0)
        complete();
    else
        apply_frame();
}

void scene_transition::cancel() {
    ++revision_;
    animation_->stop();
    active_ = false;
    separate_ = false;
    for (const auto& track : tracks_)
        if (track.canvas)
            track.canvas->update();
    hide();
}

void scene_transition::complete() {
    if (!active_ && progress() == 1.0)
        return;
    {
        const QSignalBlocker block(animation_);
        animation_->stop();
        animation_->setCurrentTime(animation_->duration());
    }
    active_ = false;
    separate_ = false;
    const QPointer<scene_transition> guard(this);
    const auto revision = ++revision_;
    apply_frame();
    if (guard && revision == revision_)
        emit finished();
}

void scene_transition::clear() {
    ++revision_;
    {
        const QSignalBlocker block(animation_);
        animation_->stop();
        animation_->setCurrentTime(animation_->duration());
    }
    active_ = false;
    separate_ = false;
    auto tracks = std::exchange(tracks_, {});
    renderer_ = {};
    rotation_from_.clear();
    for (const auto& track : tracks)
        if (track.canvas) {
            track.canvas->removeEventFilter(this);
            track.canvas->update();
        }
    hide();
}

void scene_transition::apply_frame() {
    const QPointer<scene_transition> guard(this);
    const auto revision = revision_;
    emit frame_changed();
    if (!guard || revision != revision_)
        return;
    if (moving_content() && root_) {
        setGeometry(root_->rect());
        if (!guard || revision != revision_)
            return;
        lower();
        if (!guard || revision != revision_)
            return;
        show();
        if (!guard || revision != revision_)
            return;
        update();
    } else {
        hide();
        if (!guard || revision != revision_)
            return;
        for (const auto& track : tracks_)
            if (track.canvas)
                track.canvas->update();
    }
}

bool scene_transition::eventFilter(QObject* object, QEvent* event) {
    if (object == root_) {
        if (event->type() == QEvent::Resize && root_)
            setGeometry(root_->rect());
        if (event->type() == QEvent::Hide
            || (event->type() == QEvent::StyleChange && duration() == 0))
            complete();
    } else if (event->type() == QEvent::Paint && moving_content())
        return true;
    return QWidget::eventFilter(object, event);
}

void scene_transition::paintEvent(QPaintEvent*) {
    if (!moving_content() || !renderer_)
        return;
    const auto paint = renderer_;
    const auto revision = revision_;
    const QPointer<scene_transition> guard(this);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    for (const auto layer :
         { item_scene_layer::frame, item_scene_layer::content }) {
        for (qsizetype i = 0; i < tracks_.size(); ++i) {
            const auto canvas = tracks_[i].canvas;
            const auto surface = tracks_[i].surface;
            if (!canvas || !surface
                || (canvas != surface && !surface->isAncestorOf(canvas)))
                continue;
            const auto pose = sample(i);
            const auto box
                = layer == item_scene_layer::frame ? pose.frame : pose.content;
            painter.save();
            painter.translate(box.topLeft());
            painter.setClipRect(QRect(QPoint(), box.size()), Qt::IntersectClip);
            painter.setFont(canvas->font());
            paint(painter, i, box.size(), pose.rotation, layer);
            painter.restore();
            if (!guard || revision != revision_)
                return;
        }
    }
}
} // namespace shared_ui::qt
