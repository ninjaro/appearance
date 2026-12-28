#ifndef SHARED_UI_QT_ITEM_SCENE_HPP
#define SHARED_UI_QT_ITEM_SCENE_HPP

#include "shared_ui/qt/presentation.hpp"
#include <QImage>
#include <QPainter>
#include <QStringList>

namespace shared_ui::qt {
/// Pure, immediate-mode presentation. No resource lookup, demand or retained
/// cache.
/// deck: the touch kit's slot. Legends sit inside the top edge, marks and an
/// optional band sit over the content; see item_deck_marks.
enum class item_frame { classic, thin, piping, deck };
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

/// Rotation is the layout angle in [0, 90]; selection_offset moves the frame.
/// The safe area includes all item jitter in [-3.5, 3.5] degrees. Neither frame
/// variants nor text change this geometry or the caller's image requirements.
/// @p item_aspect is the content's own size before the layout rotation (e.g. a
/// portrait card face); when valid, the item keeps that aspect instead of the
/// frame's, so prepared images cover it exactly. Empty keeps the frame's.
[[nodiscard]] item_geometry item_geometry_for(
    const QSizeF& size, qreal rotation = 0.0,
    const QPointF& selection_offset = {}, const QSizeF& item_aspect = {}
);
/// The deck frame fills @p size; the item keeps clear of @p reserve (its
/// legends) inside it.
[[nodiscard]] item_geometry deck_geometry_for(
    const QSizeF& size, qreal rotation, const QPointF& selection_offset,
    const QMarginsF& reserve, const QSizeF& item_aspect = {}
);

/// Deck-frame marks, already localized and decided by the host. Empty fields
/// draw nothing.
struct item_deck_marks {
    QStringList tags; // beside the leading legend (e.g. TRAINING)
    QString ordinal; // question number in a circle, top end
    bool ordinal_done = false;
    QString status; // bottom start: a gold tag
    QString live; // bottom start: a dot and plain text (e.g. DEALING)
    QString figure_caption; // bottom end chip: caption and figure
    QString figure;
    /// Bottom band: a stamp, a mono line with one emphasised figure, a note.
    QString band_stamp;
    item_tone band_tone = item_tone::ordinary;
    QString band_line;
    QString band_emphasis;
    QString band_note;
    bool band_paper = false; // paper band with a caption (completed)
    int band_end_reserve = 0; // room for a host command at the band's end
    bool emphasized = false; // asked: gold edge and glow
    bool dim = false; // content faded (completed)
    QString center_tag; // e.g. FAILED, over the content
};

/// Height of the band described by @p marks at @p width; 0 without a band.
[[nodiscard]] qreal deck_band_height(const item_deck_marks& marks);

/// A transient view of visual facts. Labels are already localized; the caller
/// decides which information may be shown and supplies already prepared pixels.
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

    item_deck_marks deck;
};

/// Preserves the painter's state. Split layers let a host move content between
/// fixed frames using the same renderer; no widget or model is owned here.
void paint_item_scene(
    QPainter& painter, const item_geometry& geometry, const item_scene& scene,
    item_scene_layer layer = item_scene_layer::all
);
} // namespace shared_ui::qt
#endif
