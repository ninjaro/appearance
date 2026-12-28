#pragma once

#include <QDialog>
#include <QPointer>

class QAbstractButton;
class QBoxLayout;
class QLabel;
class QScrollArea;
class QStackedWidget;

namespace shared_ui::qt {

/// A modal reader and a host-supplied exercise. Hosts own all progression,
/// including what to restore and when a step or an attempt is complete.
class learning_guide : public QDialog {
    Q_OBJECT
public:
    explicit learning_guide(const QString& title, QWidget* parent);

    void
    introduce(const QString& objective, const QString& rules, bool resumable);
    void set_exercise(QWidget& surface, QWidget* actions = nullptr);
    void show_step(int step, int total, const QString& instructions);
    void show_practice(const QString& instructions);
    void show_result(const QString& feedback);

signals:
    void tutorial_requested();
    void practice_requested();
    void restart_requested();
    void previous_requested();
    void skipped();

protected:
    void reject() override;
    void resizeEvent(QResizeEvent*) override;

private:
    void open_rules();
    void present(const QString& title, const QString& text);
    void arrange();

    QStackedWidget* pages_;
    QWidget* exercise_;
    QWidget* rules_;
    QBoxLayout* split_;
    QBoxLayout* panel_;
    QScrollArea* instructions_;
    QWidget* surface_ = nullptr;
    QLabel* objective_;
    QLabel* rule_text_;
    QLabel* progress_;
    QLabel* details_;
    QAbstractButton* start_;
    QAbstractButton* reset_;
    QAbstractButton* previous_;
    QAbstractButton* skip_;
    QAbstractButton* practice_;
    QAbstractButton* back_;
    QPointer<QWidget> return_focus_;
    QPointer<QWidget> return_page_;
};

} // namespace shared_ui::qt
