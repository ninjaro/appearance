#pragma once

#include <QWidget>
#include <functional>

namespace shared_ui::qt {

/// Sits on the host's drawing surface. Only the host knows how to resolve a
/// square or a card, and only the host can decide what an activation means.
class learning_spotlight final : public QWidget {
    Q_OBJECT
public:
    struct target {
        QString name;
        std::function<QRectF()> bounds; // logical coordinates of the surface
    };

    explicit learning_spotlight(QWidget& surface);
    void point_to(QList<target> targets);
    void clear();

signals:
    void activated(qsizetype index);

protected:
    void paintEvent(QPaintEvent*) override;
    bool event(QEvent*) override;
    bool eventFilter(QObject*, QEvent*) override;

private:
    [[nodiscard]] QRectF bounds(qsizetype index) const;
    [[nodiscard]] qsizetype hit(QPointF point) const;
    void choose(qsizetype index);
    void release(QPointF point);

    QList<target> targets_;
    qsizetype current_ = 0;
    qsizetype pressed_ = -1;
};
} // namespace shared_ui::qt
