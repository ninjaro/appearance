#include "shared_ui/qt/localization.hpp"

#include <QActionGroup>
#include <QApplication>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QStyledItemDelegate>
#include <QThread>
#include <QTimer>
#include <QTranslator>

#include <algorithm>

namespace shared_ui::qt {
namespace {
    struct language_choice {
        const char* code;
        const char* name;
    };

    // Autonyms stay recognizable even after an accidental selection.
    constexpr language_choice languages[] { { "en", "English" },
                                            { "ru", "Русский" },
                                            { "de", "Deutsch" } };

    bool supported(const QString& code) {
        return std::ranges::any_of(languages, [&code](const auto& language) {
            return code == QLatin1String(language.code);
        });
    }

    QSettings settings(const QString& application) {
        return { QSettings::IniFormat, QSettings::UserScope,
                 QStringLiteral("ninjaro"), application };
    }

    localization* current() {
        return qApp ? qApp->findChild<localization*>(
                          QString(), Qt::FindDirectChildrenOnly
                      )
                    : nullptr;
    }
} // namespace

localization::localization(QString application_id)
    : QObject(qApp)
    , application_(std::move(application_id)) {
    apply();
}

localization::~localization() = default;

QLocale localization::locale() {
    const auto* owner = current();
    return QLocale(owner ? owner->language() : QStringLiteral("en"));
}

QString localization::preference() const {
    auto storage = settings(application_);
    storage.setFallbacksEnabled(false);
    const auto code = storage.value(QStringLiteral("ui/language")).toString();
    return supported(code) ? code : QStringLiteral("en");
}

bool localization::select(const QString& code) {
    if (!supported(code))
        return false;
    auto storage = settings(application_);
    storage.setValue(QStringLiteral("ui/language"), code);
    storage.sync();
    if (storage.status() != QSettings::NoError)
        return false;
    emit preference_changed(code);
    if (code != active_) {
        QTimer::singleShot(0, this, [this, code] {
            if (code != active_ && code == preference())
                emit change_requested();
        });
    }
    return true;
}

void localization::apply() {
    const auto code = preference();
    if (code == active_)
        return;
    catalogs_.clear();
    active_ = code;
    // Load only exact resource names. English source text backs missing
    // translations. English also supplies plurals and overrides KDE actions
    // that would otherwise inherit the system language.
    const auto load = [this](const QString& root, const QString& language) {
        const auto path
            = QStringLiteral(":/%1/brand/i18n/%2.qm").arg(root, language);
        auto catalog = std::make_unique<QTranslator>();
        if (catalog->load(path)
            && QCoreApplication::installTranslator(catalog.get()))
            catalogs_.push_back(std::move(catalog));
    };
    const auto install = [&](const QString& language) {
        load(QStringLiteral("shared_ui"), language);
        if (application_ != QStringLiteral("shared_ui"))
            load(application_, language);
    };
    install(QStringLiteral("en"));
    if (code != QStringLiteral("en"))
        install(code);
}

void localization::defer(QWidget* parent) const {
    Q_ASSERT(QThread::currentThread() == thread());
    QMessageBox::information(
        parent, tr("Language"),
        tr("Language saved. Reopen the application to use it without "
           "interrupting your current session.")
    );
}

QWidget* localization::picker(QWidget* parent) {
    auto* row = new QWidget(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* label = new QLabel(tr("Language"), row);
    auto* box = new QComboBox(row);
    box->setObjectName(QStringLiteral("ui_language"));
    label->setBuddy(box);
    box->setAccessibleName(label->text());
    for (const auto& language : languages)
        box->addItem(
            QString::fromUtf8(language.name), QString::fromLatin1(language.code)
        );
#ifdef Q_OS_ANDROID
    box->setMinimumHeight(48);
    box->setItemDelegate(new QStyledItemDelegate(box));
    for (int i = 0; i < box->count(); ++i)
        box->setItemData(
            i, QSize(box->sizeHint().width(), 48), Qt::SizeHintRole
        );
#endif
    layout->addWidget(label);
    layout->addWidget(box, 1);
    if (auto* owner = current()) {
        box->setCurrentIndex(box->findData(owner->preference()));
        connect(
            owner, &localization::preference_changed, box,
            [box](const QString& code) {
                box->setCurrentIndex(box->findData(code));
            }
        );
        connect(box, &QComboBox::activated, owner, [owner, box](int index) {
            if (!owner->select(box->itemData(index).toString())) {
                box->setCurrentIndex(box->findData(owner->language()));
                QMessageBox::warning(
                    box, tr("Language"),
                    tr("Could not save the selected language.")
                );
            }
        });
    }
    return row;
}

QMenu* localization::menu(QWidget* parent) {
    auto* menu = new QMenu(tr("Language"), parent);
    menu->setObjectName(QStringLiteral("ui_language_menu"));
    auto* group = new QActionGroup(menu);
    auto* owner = current();
    for (const auto& language : languages) {
        auto* action = menu->addAction(QString::fromUtf8(language.name));
        group->addAction(action);
        action->setCheckable(true);
        const auto code = QString::fromLatin1(language.code);
        action->setData(code);
        action->setChecked(owner && owner->preference() == code);
        if (owner)
            connect(
                owner, &localization::preference_changed, action,
                [action, code](const QString& selected) {
                    action->setChecked(code == selected);
                }
            );
    }
    if (owner)
        connect(
            group, &QActionGroup::triggered, owner,
            [owner, menu](QAction* action) {
                if (!owner->select(action->data().toString()))
                    QMessageBox::warning(
                        menu, tr("Language"),
                        tr("Could not save the selected language.")
                    );
            }
        );
    return menu;
}
} // namespace shared_ui::qt
