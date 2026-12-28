#ifndef SHARED_UI_QT_TOUCH_ICON_HPP
#define SHARED_UI_QT_TOUCH_ICON_HPP

#include <QColor>
#include <QRectF>

class QPainter;

namespace shared_ui::qt {

enum class touch_icon {
    none,
    back,
    chevron,
    close,
    plus,
    minus,
    pause,
    play,
    sun,
    chart,
    book,
    search,
    swap,
    details,
    corrections,
    appearance,
    lock,
    timer,
    keypad,
    info,
    backspace,
    check,
    settings, // sliders: preferences
    more, // three dots: overflow menu
    sound_on,
    sound_off,
    undo,
    redo,
    hint, // bulb
    flip, // opposing arrows
    save,
    folder,
    monitor, // display: a live view
    grid, // tiles: a collection of sources
    list, // lines of text: a log or a list
    lines, // a polyline over a frame: drawn geometry
};

/// Draws @p icon on a 24-unit grid scaled into @p box.
void paint_touch_icon(
    QPainter& painter, touch_icon icon, const QRectF& box, const QColor& color
);

} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_ICON_HPP
