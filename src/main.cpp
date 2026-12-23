#include "mainwindow.h"

#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    const QLocale locale = QLocale::system();

    // Переводы стандартных диалогов Qt (qtbase_<lang>.qm из поставки Qt)
    QTranslator qtTranslator;
    if (qtTranslator.load(locale, QStringLiteral("qtbase"), QStringLiteral("_"),
                          QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        QCoreApplication::installTranslator(&qtTranslator);
    }

    // Переводы приложения (встроены в ресурс :/i18n при сборке)
    QTranslator appTranslator;
    bool appLoaded = false;
    for (const QString &uiLang : locale.uiLanguages()) {
        QString lang = uiLang;
        lang.replace(QLatin1Char('-'), QLatin1Char('_'));

        if (appTranslator.load(QStringLiteral(":/i18n/explayer_%1").arg(lang))) {
            appLoaded = true;
            break;
        }

        const QString baseLang = lang.section(QLatin1Char('_'), 0, 0);
        if (baseLang != lang
            && appTranslator.load(QStringLiteral(":/i18n/explayer_%1").arg(baseLang))) {
            appLoaded = true;
            break;
        }
    }
    if (appLoaded) {
        QCoreApplication::installTranslator(&appTranslator);
    }

    MainWindow w;
    w.show();
    return QCoreApplication::exec();
}
