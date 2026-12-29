#include "shared_ui/qt/item_scene.hpp"
#include "shared_ui/qt/touch_kit.hpp"
#include <QFontMetricsF>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace shared_ui::qt {
QPointF item_geometry::bounded_offset(const QPointF& offset) const {
    return { std::clamp(offset.x(), -jitter_limit, jitter_limit),
             std::clamp(offset.y(), -jitter_limit, jitter_limit) };
}

item_geometry item_geometry_for(
    const QSizeF& size, qreal rotation, const QPointF& selection_offset,
    const QSizeF& item_aspect
) {
    item_geometry result;
    if (!std::isfinite(size.width()) || !std::isfinite(size.height())
        || size.width() <= 0 || size.height() <= 0 || !std::isfinite(rotation)
        || rotation < 0 || rotation > 90 || !std::isfinite(selection_offset.x())
        || !std::isfinite(selection_offset.y()))
        return result;
    const qreal outer_margin
        = std::min(3.0, std::min(size.width(), size.height()) / 8.0);
    const QRectF slot_rect
        = QRectF(QPointF(), size)
              .adjusted(
                  outer_margin, outer_margin, -outer_margin, -outer_margin
              );
    result.min_dim = std::min(slot_rect.width(), slot_rect.height());
    if (result.min_dim <= 0.0) {
        return result;
    }
    const qreal frame_margin = std::min(
        std::clamp(result.min_dim * 0.05, 4.0, 10.0), result.min_dim / 8.0
    );
    const QRectF base_frame_rect = slot_rect.adjusted(
        frame_margin, frame_margin, -frame_margin, -frame_margin
    );
    result.frame = base_frame_rect.translated(selection_offset);
    const qreal frame_short
        = std::min(result.frame.width(), result.frame.height());
    const qreal inset = std::min(
        std::clamp(result.min_dim * 0.08, 4.0, 12.0), frame_short / 4.0
    );
    result.jitter_limit = std::min(inset * 0.6, frame_short / 16.0);
    QSizeF item_size
        = result.frame.adjusted(inset, inset, -inset, -inset).size();

    // Bound all rotations in [-3.5, 3.5], not only one random draw. cos(theta)
    // <= 1 gives a conservative envelope even for very unusual aspect ratios.
    // Reserve room for the frame/card strokes and integer pixmap rounding.
    const qreal stroke_room = std::min(4.0, frame_short / 8.0);
    const qreal sine = std::sin(3.5 * std::acos(-1.0) / 180.0);
    result.rotation = rotation;
    // Fit the card plus its existing bounded jitter at every intermediate
    // orientation. At 0/90 this is exactly the endpoint calculation.
    const qreal fraction = result.rotation / 90.0;
    item_size = QSizeF(
        std::lerp(item_size.width(), item_size.height(), fraction),
        std::lerp(item_size.height(), item_size.width(), fraction)
    );
    // The frame's margins are uniform, so its inner box no longer has the
    // packed slot's aspect. Fit the content's own aspect into it; otherwise
    // the backing shape is wider or taller than the image painted on it.
    if (std::isfinite(item_aspect.width())
        && std::isfinite(item_aspect.height()) && item_aspect.width() > 0
        && item_aspect.height() > 0 && !item_size.isEmpty())
        item_size = item_aspect.scaled(item_size, Qt::KeepAspectRatio);
    const qreal radians = result.rotation * std::acos(-1.0) / 180.0;
    const qreal cosine = result.rotation == 0.0
        ? 1.0
        : (result.rotation == 90.0 ? 0.0 : std::cos(radians));
    const qreal slot_sine = result.rotation == 0.0
        ? 0.0
        : (result.rotation == 90.0 ? 1.0 : std::sin(radians));
    const qreal envelope_width
        = cosine * (item_size.width() + item_size.height() * sine)
        + slot_sine * (item_size.height() + item_size.width() * sine);
    const qreal envelope_height
        = slot_sine * (item_size.width() + item_size.height() * sine)
        + cosine * (item_size.height() + item_size.width() * sine);
    const qreal scale = std::min(
        { 1.0,
          (result.frame.width() - 2.0 * (stroke_room + result.jitter_limit))
              / envelope_width,
          (result.frame.height() - 2.0 * (stroke_room + result.jitter_limit))
              / envelope_height }
    );
    item_size *= std::max(0.0, scale);
    result.item = QRectF(
        result.frame.center()
            - QPointF(item_size.width() / 2.0, item_size.height() / 2.0),
        item_size
    );
    return result;
}

item_geometry deck_geometry_for(
    const QSizeF& size, qreal rotation, const QPointF& selection_offset,
    const QMarginsF& reserve, const QSizeF& item_aspect
) {
    const QRectF whole(QPointF(), size);
    const QRectF inner = whole.marginsRemoved(reserve);
    // Keep the item's aspect (prepared images are rastered at it) and shrink
    // the item into the area left by the legends.
    item_geometry result
        = item_geometry_for(size, rotation, selection_offset, item_aspect);
    if (result.item.isEmpty() || inner.width() <= 8 || inner.height() <= 8)
        return result;
    const qreal fraction = std::clamp(rotation / 90.0, 0.0, 1.0);
    const QSizeF local = result.item.size();
    const QSizeF shown(
        std::lerp(local.width(), local.height(), fraction),
        std::lerp(local.height(), local.width(), fraction)
    );
    const qreal room = 2.0 * result.jitter_limit + 4.0;
    const qreal scale = std::min(
        { 1.0, (inner.width() - room) / shown.width(),
          (inner.height() - room) / shown.height() }
    );
    const QSizeF item = local * std::max(0.0, scale);
    result.item = QRectF(
        inner.center() - QPointF(item.width() / 2.0, item.height() / 2.0), item
    );
    result.jitter_limit *= std::max(0.0, scale);
    result.frame = whole.adjusted(1, 1, -1, -1).translated(selection_offset);
    return result;
}

namespace {
    constexpr qreal band_min_height = 64.0;
    constexpr qreal paper_band_height = 44.0;
} // namespace

qreal deck_band_height(const item_deck_marks& marks) {
    if (marks.band_paper)
        return paper_band_height;
    return marks.band_stamp.isEmpty() && marks.band_line.isEmpty()
        ? 0.0
        : band_min_height;
}

int item_geometry::legend_clearance(item_frame variant, qreal height) const {
    if (variant != item_frame::piping || min_dim < 64.0)
        return 0;
    return static_cast<int>(std::ceil(height - frame.bottom() + 9.0));
}

namespace {
    qreal font_point_size(const QRectF& item_rect) {
        qreal point_size = item_rect.height() * 0.10;
        return std::clamp(point_size, 8.0, 20.0);
    }

    int blend_color_channel(int from, int to, qreal strength) {
        const qreal clamped = std::clamp(strength, 0.0, 1.0);
        return static_cast<int>(from + (to - from) * clamped);
    }

    QColor blend_color(const QColor& from, const QColor& to, qreal strength) {
        QColor blended(
            blend_color_channel(from.red(), to.red(), strength),
            blend_color_channel(from.green(), to.green(), strength),
            blend_color_channel(from.blue(), to.blue(), strength),
            blend_color_channel(from.alpha(), to.alpha(), strength)
        );
        return blended;
    }

    void
    paint_image(QPainter& painter, const QImage& image, const QRectF& area) {
        if (image.isNull() || area.isEmpty())
            return;
        const QSizeF extent
            = QSizeF(image.size()).scaled(area.size(), Qt::KeepAspectRatio);
        painter.drawImage(
            QRectF(
                area.center()
                    - QPointF(extent.width() / 2, extent.height() / 2),
                extent
            ),
            image
        );
    }

    class scene_painter {
    public:
        explicit scene_painter(const item_scene& value)
            : scene(value) { }

        void paint(
            QPainter& painter, const item_geometry& geometry,
            item_scene_layer layer
        ) const;

    private:
        const item_scene& scene;
        void paint_slot_frame(
            QPainter& painter, const item_geometry& geometry
        ) const;
        void paint_piping_frame(
            QPainter& painter, const item_geometry& geometry,
            const QColor& fill, const QColor& border
        ) const;
        void paint_deck_frame(
            QPainter& painter, const item_geometry& geometry
        ) const;
        void paint_deck_marks(
            QPainter& painter, const item_geometry& geometry
        ) const;
        void draw_item_mat(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            qreal rotation_deg, const QPointF& offset, bool top_item
        ) const;
        static void apply_item_transform(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            qreal rotation_deg, const QPointF& offset
        );
        void draw_table_marking(
            QPainter& painter, const QRectF& frame_rect, qreal min_dim,
            qreal scale
        ) const;
        void draw_item_index(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            const QPointF& offset
        ) const;
        static void draw_item_shape(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            qreal rotation_deg, const QPointF& offset, const QColor& fill,
            const QColor& border
        );
        static void draw_item_image(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            qreal rotation_deg, const QPointF& offset, const QImage& image
        );
        static void draw_item_text(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            qreal rotation_deg, const QPointF& offset, const QString& text
        );
        static void draw_item_center_text(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            qreal rotation_deg, const QPointF& offset, const QString& text
        );
        void draw_item_extra_lines(
            QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
            const QPointF& offset, const QStringList& extra_lines
        ) const;
    };

    void scene_painter::paint_slot_frame(
        QPainter& painter, const item_geometry& geometry
    ) const {
        if (geometry.item.isEmpty())
            return;
        if (scene.frame == item_frame::deck) {
            paint_deck_frame(painter, geometry);
            return;
        }
        const QColor slot_fill_color = scene.tone == item_tone::negative
            ? QColor(70, 70, 70)
            : scene.surface.darker(125);
        const auto accent
            = tokens_for(material::felt, scene.style.profile, scene.palette)
                  .accent;
        const QColor slot_border_color = scene.selected
            ? accent
            : (scene.tone == item_tone::negative
                   ? QColor(35, 35, 35)
                   : (scene.tone == item_tone::positive ? QColor(40, 110, 70)
                                                        : accent));
        if (scene.frame == item_frame::piping) {
            paint_piping_frame(
                painter, geometry, slot_fill_color, slot_border_color
            );
            return;
        }
        painter.setPen(
            QPen(slot_border_color, scene.frame == item_frame::thin ? 1.0 : 6.6)
        );
        painter.setBrush(QBrush(slot_fill_color));
        painter.drawRoundedRect(geometry.frame, 10.0, 10.0);
    }

    void scene_painter::paint_piping_frame(
        QPainter& painter, const item_geometry& geometry, const QColor& fill,
        const QColor& border
    ) const {
        // Gold hairline, soft outer ring and inset vignette. The caller's
        // notch and legends occupy the frame line, outside the safe area.
        const QRectF& frame = geometry.frame;
        const shared_ui::qt::material_tokens material = tokens_for(
            material::felt, scene.style.profile, scene.palette,
            scene.style.context
        );
        const qreal radius = std::clamp(geometry.min_dim * 0.045, 6.0, 16.0);
        const QColor line = scene.alert ? material.negative_fill : border;
        painter.save();
        painter.setBrush(Qt::NoBrush);
        // The outer glow widens and intensifies for corrections.
        const qreal ring = std::min(6.0, geometry.min_dim / 40.0 + 2.0);
        std::vector<std::pair<qreal, qreal>> blooms { { ring, 0.09 } };
        if (scene.alert)
            blooms
                = { { ring * 2.4, 0.10 }, { ring * 1.4, 0.22 }, { 3.0, 0.9 } };
        for (const auto& [spread, alpha] : blooms) {
            QColor bloom = line;
            bloom.setAlphaF(static_cast<float>(alpha));
            painter.setPen(QPen(bloom, spread));
            painter.drawRoundedRect(
                frame.adjusted(
                    -spread / 2.0, -spread / 2.0, spread / 2.0, spread / 2.0
                ),
                radius + spread / 2.0, radius + spread / 2.0
            );
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(fill);
        painter.drawRoundedRect(frame, radius, radius);
        // Inset shadow: darker toward the frame, clear in the middle.
        const qreal depth = std::min(40.0, geometry.min_dim * 0.12);
        constexpr int steps = 8;
        for (int i = 0; i < steps; ++i) {
            const qreal t = static_cast<qreal>(i) / steps;
            const qreal inset = depth * t;
            QColor shade(0, 0, 0);
            shade.setAlphaF(
                static_cast<float>(0.3 * (1.0 - t) * (1.0 - t) / 2.2)
            );
            painter.setPen(QPen(shade, depth / steps + 0.5));
            painter.setBrush(Qt::NoBrush);
            const qreal half = depth / steps / 2.0;
            painter.drawRoundedRect(
                frame.adjusted(
                    inset + half, inset + half, -inset - half, -inset - half
                ),
                std::max(0.0, radius - inset), std::max(0.0, radius - inset)
            );
        }
        painter.setPen(QPen(line, 1.5));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(frame, radius, radius);

        if (geometry.min_dim < 64.0) {
            painter.restore();
            return;
        }
        QFont notch_font(material.mono_family);
        const qreal font_px = std::clamp(geometry.min_dim * 0.035, 9.0, 11.0);
        notch_font.setPixelSize(static_cast<int>(font_px));
        notch_font.setLetterSpacing(QFont::AbsoluteSpacing, font_px * 0.14);
        const QFontMetricsF metrics(notch_font);
        const QColor table_fill = scene.surface;
        if (!scene.notch.isEmpty()) {
            const QString& text = scene.notch;
            const QSizeF size(
                metrics.horizontalAdvance(text) + 24.0, metrics.height() + 4.0
            );
            QRectF notch(
                QPointF(
                    frame.center().x() - size.width() / 2.0,
                    frame.top() - size.height() / 2.0
                ),
                size
            );
            notch.moveTop(std::max(0.0, notch.top()));
            painter.setPen(QPen(line, 1.5));
            painter.setBrush(table_fill);
            painter.drawRoundedRect(
                notch, size.height() / 2.0, size.height() / 2.0
            );
            painter.setFont(notch_font);
            painter.setPen(line);
            painter.drawText(notch, Qt::AlignCenter, text);
        }
        // Bottom legends cut the line like a fieldset legend.
        const auto legend = [&](const QString& text, const QFont& font,
                                const QColor& color, bool left) {
            const QFontMetricsF legend_metrics(font);
            const qreal available = frame.width() / 2.0 - radius - 12.0;
            const QString shown
                = legend_metrics.elidedText(text, Qt::ElideRight, available);
            if (shown.isEmpty())
                return;
            const qreal width = legend_metrics.horizontalAdvance(shown) + 12.0;
            const qreal height = legend_metrics.height();
            const QRectF box(
                left ? frame.left() + radius + 4.0
                     : frame.right() - radius - 4.0 - width,
                frame.bottom() - height / 2.0, width, height
            );
            painter.fillRect(
                QRectF(box.left(), box.top(), box.width(), box.height() / 2.0),
                table_fill
            );
            painter.fillRect(
                QRectF(
                    box.left(), box.center().y(), box.width(),
                    box.height() / 2.0
                ),
                fill
            );
            painter.setFont(font);
            painter.setPen(color);
            painter.drawText(box, Qt::AlignCenter, shown);
        };
        if (!scene.leading_legend.isEmpty()) {
            QColor gold = line;
            gold.setAlphaF(0.75f);
            legend(scene.leading_legend.toUpper(), notch_font, gold, true);
        }
        const QString& index = scene.trailing_legend;
        if (!index.isEmpty()) {
            QFont index_font(material.mono_family);
            index_font.setPixelSize(static_cast<int>(font_px) + 1);
            QColor paper = material.card;
            paper.setAlphaF(0.75f);
            legend(index, index_font, paper, false);
        }
        painter.restore();
    }

    void scene_painter::paint_deck_frame(
        QPainter& painter, const item_geometry& geometry
    ) const {
        const auto t = touch_tokens_for(
            scene.style.value, scene.palette, scene.style.context
        );
        const QRectF frame = geometry.frame;
        painter.save();
        const bool failed = scene.tone == item_tone::negative;
        // A correction is told by its band, not by the frame.
        const bool emphasized = scene.deck.emphasized;
        const QColor gold = t.accent;
        if (emphasized) {
            painter.setPen(QPen(touch_alpha(gold, 0.18), 4.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(frame.adjusted(-2, -2, 2, 2), 18, 18);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(
            failed ? QColor(0x2b, 0x30, 0x2d) : QColor(0, 0, 0, 36)
        );
        painter.drawRoundedRect(frame, 16, 16);
        QPen edge;
        if (failed)
            edge = QPen(QColor(0x1c, 0x1f, 0x1d), 3.0);
        else if (scene.selected)
            edge = QPen(t.accent, 2.0, Qt::DashLine);
        else if (emphasized)
            edge = QPen(gold, 2.0);
        else
            edge = QPen(touch_alpha(t.accent, 0.38), 1.0);
        painter.setPen(edge);
        painter.setBrush(Qt::NoBrush);
        const qreal inset = edge.widthF() / 2.0;
        painter.drawRoundedRect(
            frame.adjusted(inset, inset, -inset, -inset), 16 - inset, 16 - inset
        );
        painter.restore();
    }

    void scene_painter::paint_deck_marks(
        QPainter& painter, const item_geometry& geometry
    ) const {
        const auto t = touch_tokens_for(
            scene.style.value, scene.palette, scene.style.context
        );
        const auto& marks = scene.deck;
        const QRectF frame = geometry.frame;
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        const bool failed = scene.tone == item_tone::negative;
        // Header: legend and tags at the start, position or ordinal at the end.
        const QFont legend
            = touch_font(t, 11, QFont::Medium, touch_face::mono, 0.14);
        const QFontMetricsF legend_metrics(legend);
        const qreal header_y = frame.top() + 10;
        qreal right = frame.right() - 12;
        if (!marks.ordinal.isEmpty()) {
            const QRectF circle(
                frame.right() - 10 - 30, frame.top() + 8, 30, 30
            );
            painter.setPen(Qt::NoPen);
            painter.setBrush(marks.ordinal_done ? t.positive : t.accent);
            painter.drawEllipse(circle);
            painter.setPen(t.on_accent);
            painter.setFont(touch_font(t, 15, QFont::Bold, touch_face::mono));
            painter.drawText(
                circle, Qt::AlignCenter,
                marks.ordinal_done ? QStringLiteral("✓") : marks.ordinal
            );
            right = circle.left() - 8;
        } else if (!scene.trailing_legend.isEmpty()) {
            const QFont trailing
                = touch_font(t, 11, QFont::Medium, touch_face::mono);
            const qreal w = QFontMetricsF(trailing).horizontalAdvance(
                scene.trailing_legend
            );
            painter.setFont(trailing);
            painter.setPen(t.muted);
            painter.drawText(
                QRectF(right - w, header_y, w, legend_metrics.height()),
                Qt::AlignRight | Qt::AlignVCenter, scene.trailing_legend
            );
            right -= w + 10;
        }
        qreal x = frame.left() + 12;
        if (!scene.leading_legend.isEmpty()) {
            const QString text = legend_metrics.elidedText(
                scene.leading_legend.toUpper(), Qt::ElideRight,
                std::max(0.0, right - x)
            );
            painter.setFont(legend);
            painter.setPen(failed ? t.muted : t.text);
            painter.drawText(
                QRectF(x, header_y, right - x, legend_metrics.height()),
                Qt::AlignLeft | Qt::AlignVCenter, text
            );
            x += legend_metrics.horizontalAdvance(text) + 8;
        }
        for (const auto& tag : marks.tags) {
            const QSizeF size = touch_tag_size(t, tag, touch_tag_style::solid);
            if (x + size.width() > right)
                break;
            paint_touch_tag(
                painter, t,
                QPointF(
                    x,
                    header_y + (legend_metrics.height() - size.height()) / 2.0
                ),
                tag, touch_tag_style::solid
            );
            x += size.width() + 6;
        }
        if (!marks.center_tag.isEmpty()) {
            const QFont font
                = touch_font(t, 12, QFont::Bold, touch_face::mono, 0.2);
            const QFontMetricsF metrics(font);
            const QSizeF size(
                metrics.horizontalAdvance(marks.center_tag) + 20,
                metrics.height() + 10
            );
            const QRectF box(
                geometry.item.center()
                    - QPointF(size.width() / 2, size.height() / 2),
                size
            );
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0x1c, 0x1f, 0x1d));
            painter.drawRoundedRect(box, 5, 5);
            painter.setFont(font);
            painter.setPen(t.text);
            painter.drawText(
                box.adjusted(2, 0, 0, 0), Qt::AlignCenter, marks.center_tag
            );
        }
        const qreal band = deck_band_height(marks);
        const qreal bottom = frame.bottom() - (band > 0 ? band : 0);
        if (band == 0 && !marks.status.isEmpty()) {
            const QSizeF size
                = touch_tag_size(t, marks.status, touch_tag_style::accent);
            paint_touch_tag(
                painter, t,
                QPointF(frame.left() + 12, bottom - 10 - size.height()),
                marks.status, touch_tag_style::accent
            );
        } else if (band == 0 && !marks.live.isEmpty()) {
            const QFont font
                = touch_font(t, 11, QFont::Medium, touch_face::mono, 0.14);
            const QFontMetricsF metrics(font);
            const qreal y = bottom - 10 - metrics.height();
            painter.setPen(Qt::NoPen);
            painter.setBrush(t.positive);
            painter.drawEllipse(
                QRectF(frame.left() + 12, y + metrics.height() / 2.0 - 4, 8, 8)
            );
            painter.setFont(font);
            painter.setPen(t.text);
            painter.drawText(
                QRectF(
                    frame.left() + 26, y, frame.width() / 2.0, metrics.height()
                ),
                Qt::AlignLeft | Qt::AlignVCenter, marks.live
            );
        }
        if (band == 0 && !marks.figure.isEmpty()) {
            const QFont caption
                = touch_font(t, 10, QFont::Medium, touch_face::mono, 0.14);
            const QFont figure
                = touch_font(t, 20, QFont::DemiBold, touch_face::mono);
            const QFontMetricsF caption_metrics(caption);
            const QFontMetricsF figure_metrics(figure);
            const qreal caption_width = marks.figure_caption.isEmpty()
                ? 0
                : caption_metrics.horizontalAdvance(marks.figure_caption) + 8;
            const QSizeF size(
                caption_width + figure_metrics.horizontalAdvance(marks.figure)
                    + 20,
                figure_metrics.height() + 10
            );
            const QRectF box(
                frame.right() - 12 - size.width(), bottom - 10 - size.height(),
                size.width(), size.height()
            );
            painter.setPen(QPen(touch_alpha(t.accent, 0.5), 1));
            painter.setBrush(touch_alpha(t.ground, 0.88));
            painter.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);
            const qreal baseline
                = box.center().y() + figure_metrics.capHeight() / 2.0;
            painter.setFont(caption);
            painter.setPen(t.muted);
            painter.drawText(
                QPointF(box.left() + 10, baseline), marks.figure_caption
            );
            painter.setFont(figure);
            painter.setPen(t.accent);
            painter.drawText(
                QPointF(box.left() + 10 + caption_width, baseline), marks.figure
            );
        }
        if (band > 0) {
            const QRectF strip(
                frame.left(), frame.bottom() - band, frame.width(), band
            );
            QPainterPath clip;
            clip.addRoundedRect(frame, 16, 16);
            painter.setClipPath(clip);
            if (marks.band_paper) {
                painter.fillRect(strip, t.surface);
                const QFont caption
                    = touch_font(t, 9, QFont::DemiBold, touch_face::mono, 0.14);
                const QFont line
                    = touch_font(t, 12, QFont::Normal, touch_face::mono);
                const QFontMetricsF caption_metrics(caption);
                const QFontMetricsF line_metrics(line);
                const qreal block
                    = caption_metrics.height() + line_metrics.height();
                const qreal top = strip.center().y() - block / 2.0;
                painter.setFont(caption);
                painter.setPen(t.text);
                painter.drawText(
                    QRectF(
                        strip.left() + 12, top, strip.width() - 24,
                        caption_metrics.height()
                    ),
                    Qt::AlignLeft | Qt::AlignVCenter, marks.band_stamp
                );
                painter.setFont(line);
                painter.drawText(
                    QRectF(
                        strip.left() + 12, top + caption_metrics.height(),
                        strip.width() - 24, line_metrics.height()
                    ),
                    Qt::AlignLeft | Qt::AlignVCenter,
                    line_metrics.elidedText(
                        marks.band_line, Qt::ElideRight, strip.width() - 24
                    )
                );
            } else {
                painter.fillRect(strip, touch_alpha(t.ground, 0.94));
                painter.fillRect(
                    QRectF(strip.left(), strip.top(), strip.width(), 1),
                    touch_alpha(t.text, 0.14)
                );
                qreal bx = strip.left() + 14;
                if (!marks.band_stamp.isEmpty()) {
                    const auto style = marks.band_tone == item_tone::positive
                        ? touch_tag_style::positive
                        : touch_tag_style::negative;
                    const QSizeF size
                        = touch_tag_size(t, marks.band_stamp, style);
                    paint_touch_tag(
                        painter, t,
                        QPointF(bx, strip.center().y() - size.height() / 2.0),
                        marks.band_stamp, style
                    );
                    bx += size.width() + 12;
                }
                const qreal end
                    = strip.right() - std::max(12, marks.band_end_reserve);
                const QFont line
                    = touch_font(t, 15, QFont::Normal, touch_face::mono);
                const QFont emphasis
                    = touch_font(t, 18, QFont::Bold, touch_face::mono);
                const QFont note = touch_font(t, 12);
                const QFontMetricsF line_metrics(line);
                const QFontMetricsF note_metrics(note);
                const bool has_note = !marks.band_note.isEmpty();
                const qreal block = line_metrics.height()
                    + (has_note ? 2 + note_metrics.height() : 0);
                const qreal top = strip.center().y() - block / 2.0;
                const qreal baseline = top + line_metrics.ascent();
                painter.setFont(line);
                painter.setPen(t.text);
                const QString shown = line_metrics.elidedText(
                    marks.band_line, Qt::ElideRight, std::max(0.0, end - bx)
                );
                painter.drawText(QPointF(bx, baseline), shown);
                if (!marks.band_emphasis.isEmpty()
                    && shown == marks.band_line) {
                    painter.setFont(emphasis);
                    painter.setPen(t.accent);
                    painter.drawText(
                        QPointF(
                            bx + line_metrics.horizontalAdvance(shown) + 8,
                            baseline
                        ),
                        marks.band_emphasis
                    );
                }
                if (has_note) {
                    painter.setFont(note);
                    painter.setPen(t.muted);
                    painter.drawText(
                        QRectF(
                            bx, top + line_metrics.height() + 2,
                            std::max(0.0, end - bx), note_metrics.height()
                        ),
                        Qt::AlignLeft | Qt::AlignVCenter,
                        note_metrics.elidedText(
                            marks.band_note, Qt::ElideRight,
                            std::max(0.0, end - bx)
                        )
                    );
                }
            }
        }
        painter.restore();
    }

    void scene_painter::draw_item_mat(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        qreal rotation_deg, const QPointF& offset, bool top_item
    ) const {
        if (scene.style.value != shared_ui::qt::material::felt)
            return;
        const qreal short_side
            = std::min(item_rect.width(), item_rect.height());
        // Shadow falls down the screen whatever the card's orientation.
        const qreal drop
            = std::min(10.0, short_side * 0.05) * (top_item ? 1.0 : 0.5);
        const qreal blur = std::min(24.0, short_side * 0.1);
        painter.save();
        painter.translate(0.0, drop);
        apply_item_transform(
            painter, item_rect, layout_rotation, rotation_deg, offset
        );
        painter.setPen(Qt::NoPen);
        constexpr int layers = 6;
        for (int i = 0; i < layers; ++i) {
            const qreal spread
                = blur * (1.0 - static_cast<qreal>(i) / layers) / 2.0;
            painter.setBrush(QColor(0, 0, 0, top_item ? 20 : 10));
            painter.drawRoundedRect(
                item_rect.adjusted(-spread, -spread, spread, spread),
                9.0 + spread, 9.0 + spread
            );
        }
        painter.restore();
        if (!top_item || scene.frame != item_frame::piping)
            return;
        const qreal mat = std::clamp(short_side * 0.025, 1.5, 4.0);
        painter.save();
        apply_item_transform(
            painter, item_rect, layout_rotation, rotation_deg, offset
        );
        painter.setPen(Qt::NoPen);
        painter.setBrush(tokens_for(
                             material::felt, scene.style.profile, scene.palette,
                             scene.style.context
        )
                             .card);
        painter.drawRoundedRect(
            item_rect.adjusted(-mat, -mat, mat, mat), 9.0 + mat, 9.0 + mat
        );
        painter.restore();
    }

    void scene_painter::apply_item_transform(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        qreal rotation_deg, const QPointF& offset
    ) {
        const QPointF transform_center = item_rect.center() + offset;
        painter.translate(transform_center);
        painter.rotate(rotation_deg + layout_rotation);
        painter.translate(-item_rect.center());
    }

    void scene_painter::draw_table_marking(
        QPainter& painter, const QRectF& frame_rect, qreal min_dim, qreal scale
    ) const {
        const auto& marking = scene.marking;
        if (!marking.isNull()) {
            const QSizeF extent = scene.marking_size * scale;
            paint_image(
                painter, marking,
                QRectF(
                    frame_rect.center()
                        - QPointF(extent.width() / 2, extent.height() / 2),
                    extent
                )
            );
            return;
        }

        if (scene.marking_fallback.isEmpty())
            return;
        QColor marking_color(QStringLiteral("#D4AF37"));
        marking_color.setAlpha(150);
        QFont marking_font = painter.font();
        marking_font.setBold(true);
        marking_font.setPointSizeF(std::clamp(min_dim * 0.09, 9.0, 18.0));
        painter.setFont(marking_font);

        painter.save();
        painter.setPen(marking_color);
        const bool long_side_horizontal
            = frame_rect.width() >= frame_rect.height();
        const QPointF marking_center = frame_rect.center();
        if (!long_side_horizontal) {
            painter.translate(marking_center);
            painter.rotate(90.0);
            painter.translate(-marking_center);
        }

        const QRectF marking_rect = frame_rect.adjusted(
            frame_rect.width() * 0.08, frame_rect.height() * 0.08,
            -frame_rect.width() * 0.08, -frame_rect.height() * 0.08
        );
        painter.drawText(marking_rect, Qt::AlignCenter, scene.marking_fallback);
        painter.restore();
    }

    void scene_painter::draw_item_index(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        const QPointF& offset
    ) const {
        const QString& index_text = scene.index;
        if (index_text.isEmpty() || scene.frame == item_frame::piping) {
            return;
        }

        QFont index_font = painter.font();
        index_font.setBold(true);
        index_font.setPointSizeF(
            std::clamp(font_point_size(item_rect) * 0.6, 6.0, 12.0)
        );
        painter.setFont(index_font);
        painter.setPen(QColor(40, 80, 50));

        painter.save();
        apply_item_transform(
            painter, item_rect, layout_rotation, scene.transform.rotation,
            offset
        );
        const QRectF index_rect
            = item_rect.adjusted(8.0, 8.0, -8.0, -item_rect.height() * 0.7);
        painter.drawText(index_rect, Qt::AlignRight | Qt::AlignTop, index_text);
        painter.restore();
    }

    void scene_painter::draw_item_shape(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        qreal rotation_deg, const QPointF& offset, const QColor& fill,
        const QColor& border
    ) {
        painter.save();
        apply_item_transform(
            painter, item_rect, layout_rotation, rotation_deg, offset
        );
        painter.setPen(QPen(border, 1.6));
        painter.setBrush(QBrush(fill));
        painter.drawRoundedRect(item_rect, 9.0, 9.0);
        painter.restore();
    }

    void scene_painter::draw_item_image(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        qreal rotation_deg, const QPointF& offset, const QImage& image
    ) {
        painter.save();
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        apply_item_transform(
            painter, item_rect, layout_rotation, rotation_deg, offset
        );
        paint_image(painter, image, item_rect);
        painter.restore();
    }

    void scene_painter::draw_item_text(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        qreal rotation_deg, const QPointF& offset, const QString& text
    ) {
        QFont font = painter.font();
        font.setBold(true);
        font.setPointSizeF(font_point_size(item_rect));
        painter.setFont(font);
        painter.setPen(QColor(20, 60, 35));

        painter.save();
        apply_item_transform(
            painter, item_rect, layout_rotation, rotation_deg, offset
        );

        const qreal bottom_margin = item_rect.height() * 0.45;
        const QRectF text_rect
            = item_rect.adjusted(8.0, 8.0, -8.0, -bottom_margin);
        painter.drawText(
            text_rect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, text
        );
        painter.restore();
    }

    void scene_painter::draw_item_center_text(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        qreal rotation_deg, const QPointF& offset, const QString& text
    ) {
        QFont font = painter.font();
        font.setBold(true);
        font.setPointSizeF(font_point_size(item_rect));
        painter.setFont(font);
        painter.setPen(QColor(20, 60, 35));

        painter.save();
        apply_item_transform(
            painter, item_rect, layout_rotation, rotation_deg, offset
        );
        painter.drawText(item_rect, Qt::AlignCenter, text);
        painter.restore();
    }

    void scene_painter::draw_item_extra_lines(
        QPainter& painter, const QRectF& item_rect, qreal layout_rotation,
        const QPointF& offset, const QStringList& extra_lines
    ) const {
        QFont extra_font = painter.font();
        extra_font.setBold(false);
        extra_font.setPointSizeF(
            std::clamp(font_point_size(item_rect) * 0.75, 7.0, 14.0)
        );
        painter.setFont(extra_font);
        painter.setPen(QColor(30, 70, 40));

        painter.save();
        apply_item_transform(
            painter, item_rect, layout_rotation, scene.transform.rotation,
            offset
        );

        const QRectF extra_rect
            = item_rect.adjusted(8.0, item_rect.height() * 0.58, -8.0, -8.0);
        if (!extra_lines.isEmpty()) {
            // Annotation contrast remains independent of surface and image.
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(250, 250, 250, 245));
            painter.drawRoundedRect(extra_rect, 4.0, 4.0);
            painter.setPen(QColor(30, 70, 40));
        }
        painter.drawText(
            extra_rect, Qt::AlignHCenter | Qt::AlignBottom | Qt::TextWordWrap,
            extra_lines.join('\n')
        );
        painter.restore();
    }

    void scene_painter::paint(
        QPainter& painter, const item_geometry& geometry, item_scene_layer layer
    ) const {
        if (geometry.item.isEmpty())
            return;
        if (layer != item_scene_layer::content)
            paint_slot_frame(painter, geometry);
        if (layer == item_scene_layer::frame)
            return;
        const auto& rect = geometry.item;
        const qreal rotation = geometry.rotation;
        const QPointF offset = geometry.bounded_offset(scene.transform.offset);
        const qreal jitter = scene.transform.rotation;
        const bool annotations_only
            = scene.content == item_content::annotations;
        const bool docked
            = annotations_only && scene.style.value == material::felt;
        const bool deck = scene.frame == item_frame::deck;
        if (!deck || scene.content == item_content::empty)
            draw_table_marking(
                painter,
                docked ? geometry.frame.adjusted(
                             0, 0, 0, -geometry.frame.height() * 0.42
                         )
                       : geometry.frame,
                geometry.min_dim, docked ? 0.72 : 1.0
            );
        if (scene.content == item_content::empty) {
            if (deck)
                paint_deck_marks(painter, geometry);
            return;
        }
        painter.save();
        if (deck && scene.deck.dim)
            painter.setOpacity(0.55);
        if (annotations_only) {
            if (!deck)
                draw_item_index(painter, rect, rotation, offset);
        } else {
            for (const auto& underlay : scene.underlays) {
                const auto delta = geometry.bounded_offset(underlay.offset);
                draw_item_mat(
                    painter, rect, rotation, underlay.rotation, delta, false
                );
                draw_item_shape(
                    painter, rect, rotation, underlay.rotation, delta,
                    QColor(248, 248, 248, 235), QColor(220, 220, 220, 210)
                );
            }
            draw_item_mat(painter, rect, rotation, jitter, offset, true);
            draw_item_shape(
                painter, rect, rotation, jitter, offset,
                blend_color(
                    QColor(250, 250, 250), QColor(214, 232, 255, 250),
                    scene.highlight
                ),
                blend_color(
                    QColor(210, 210, 210, 220), QColor(120, 170, 235, 235),
                    scene.highlight
                )
            );
            if (!scene.image.isNull())
                draw_item_image(
                    painter, rect, rotation, jitter, offset, scene.image
                );
            else if (scene.centered_fallback)
                draw_item_center_text(
                    painter, rect, rotation, jitter, offset, scene.fallback
                );
            else if (!scene.fallback.isEmpty())
                draw_item_text(
                    painter, rect, rotation, jitter, offset, scene.fallback
                );
        }
        if (!scene.annotations.isEmpty() && !deck)
            draw_item_extra_lines(
                painter, rect, rotation, offset, scene.annotations
            );
        if (!annotations_only && !deck)
            draw_item_index(painter, rect, rotation, offset);
        painter.restore();
        if (deck)
            paint_deck_marks(painter, geometry);
    }
} // namespace

void paint_item_scene(
    QPainter& painter, const item_geometry& geometry, const item_scene& scene,
    item_scene_layer layer
) {
    if (scene.frame == item_frame::piping)
        register_material_fonts();
    painter.save();
    scene_painter(scene).paint(painter, geometry, layer);
    painter.restore();
}
} // namespace shared_ui::qt
