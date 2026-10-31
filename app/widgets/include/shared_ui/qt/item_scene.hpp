#ifndef SHARED_UI_QT_ITEM_SCENE_HPP
#define SHARED_UI_QT_ITEM_SCENE_HPP

#include "shared_ui/qt/presentation.hpp"
#include <QImage>
#include <QPainter>
#include <QStringList>

namespace shared_ui::qt {
// Pure, immediate-mode presentation. No resource lookup, demand or retained
// cache.
enum class item_frame { classic, thin, piping };
enum class item_tone { ordinary, negative, positive };
enum class item_content { empty, annotations, image };
enum class item_scene_layer { all, frame, content };

struct item_transform {
    qreal rotation = 0.0;
    QPointF offset;
};

struct item_geometry {
    QRectF frame;
    QRectF item;
    qreal rotation = 0.0;
    qreal min_dim = 0.0;
    qreal jitter_limit = 0.0;
    [[nodiscard]] QPointF bounded_offset(const QPointF& offset) const;
    [[nodiscard]] int legend_clearance(item_frame variant, qreal height) const;
};

// Rotation is the layout angle in [0, 90]; selection_offset moves the frame.
// The safe area includes all item jitter in [-3.5, 3.5] degrees. Neither frame
// variants nor text change this geometry or the caller's image requirements.
[[nodiscard]] item_geometry item_geometry_for(
    const QSizeF& size, qreal rotation = 0.0,
    const QPointF& selection_offset = {}
);

// A transient view of visual facts. Labels are already localized; the caller
// decides which information may be shown and supplies already prepared pixels.
struct item_scene {
    presentation style;
    QPalette palette;
    QColor surface;
    item_frame frame = item_frame::classic;
    item_tone tone = item_tone::ordinary;
    bool selected = false;
    bool alert = false;
    QString notch;
    QString leading_legend;
    QString trailing_legend;

    item_content content = item_content::empty;
    item_transform transform;
    QList<item_transform> underlays;
    QImage image;
    QString fallback;
    bool centered_fallback = false;
    qreal highlight = 0.0;
    QStringList annotations;
    QString index;

    QImage marking;
    QSizeF marking_size;
    QString marking_fallback;
};

// Preserves the painter's state. Split layers let a host move content between
// fixed frames using the same renderer; no widget or model is owned here.
void paint_item_scene(
    QPainter& painter, const item_geometry& geometry, const item_scene& scene,
    item_scene_layer layer = item_scene_layer::all
);
} // namespace shared_ui::qt
#endif
