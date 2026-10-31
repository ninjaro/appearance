#ifndef STUDIO_FLOW_LAYOUT_HPP
#define STUDIO_FLOW_LAYOUT_HPP

#include <QLayout>
#include <QList>

namespace studio {
// Lays items out in rows and wraps them when the row is full, so toolbars and
// check lists stay usable in narrow windows.
class flow_layout final : public QLayout {
public:
    explicit flow_layout(
        QWidget* parent = nullptr, int h_spacing = 8, int v_spacing = 8
    );
    ~flow_layout() override;

    void addItem(QLayoutItem* item) override;
    [[nodiscard]] int count() const override;
    [[nodiscard]] QLayoutItem* itemAt(int index) const override;
    QLayoutItem* takeAt(int index) override;

    [[nodiscard]] Qt::Orientations expandingDirections() const override;

    [[nodiscard]] bool hasHeightForWidth() const override { return true; }

    [[nodiscard]] int heightForWidth(int width) const override;
    [[nodiscard]] QSize minimumSize() const override;
    [[nodiscard]] QSize sizeHint() const override;
    void setGeometry(const QRect& rect) override;

    // Removes and deletes every item and its widget.
    void clear();

private:
    [[nodiscard]] int arrange(const QRect& rect, bool apply) const;

    QList<QLayoutItem*> items_;
    int h_spacing_;
    int v_spacing_;
};
} // namespace studio

#endif // STUDIO_FLOW_LAYOUT_HPP
