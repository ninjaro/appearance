#ifndef SHARED_UI_QT_LOCALIZATION_HPP
#define SHARED_UI_QT_LOCALIZATION_HPP

#include <QLocale>
#include <QObject>
#include <QString>

#include <memory>
#include <vector>

class QMenu;
class QTranslator;
class QWidget;

namespace shared_ui::qt {

/// One owner per GUI process. The application id is both the settings scope
/// and the root of its embedded resources. No system-locale autodetection.
class localization final : public QObject {
    Q_OBJECT
public:
    explicit localization(QString application_id);
    ~localization() override;

    [[nodiscard]] QString language() const { return active_; }

    /// Read the saved preference. Unknown or absent codes resolve to English.
    [[nodiscard]] QString preference() const;
    /// Persist a supported language. On success a changed choice queues a
    /// request for the host to apply it when safe. Returns false on write
    /// failure or an unsupported code.
    bool select(const QString& code);
    /// Install catalogs for the saved preference, using English for missing
    /// strings.
    void apply();
    void defer(QWidget* parent) const;

    [[nodiscard]] static QLocale locale();
    static QWidget* picker(QWidget* parent);
    static QMenu* menu(QWidget* parent);

signals:
    /// Queued so that the host can safely rebuild its window after a selection.
    /// The host can instead defer a switch that would discard a live session.
    void change_requested();
    void preference_changed(const QString& code);

private:
    QString application_;
    QString active_;
    std::vector<std::unique_ptr<QTranslator>> catalogs_;
};

} // namespace shared_ui::qt

#endif // SHARED_UI_QT_LOCALIZATION_HPP
