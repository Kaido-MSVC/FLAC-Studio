#include "studio_window.hpp"
#include <QApplication>
#include <QIcon>

using namespace Qt::StringLiterals;

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(u"Kaido-MSVC"_s);
    QCoreApplication::setApplicationName(u"FLAC Studio"_s);
    QCoreApplication::setApplicationVersion(QStringLiteral(STUDIO_VERSION));
    QIcon icon;
    for (const auto size : {16, 32, 256}) {
        icon.addFile(u":/studio/studio-%1.png"_s.arg(size), QSize(size, size));
    }
    QApplication::setWindowIcon(icon);
    QSettings preferences;
    studio::Translators translators;
    translators.select(studio::parseLanguage(preferences.value(u"language"_s).toString())
                           .value_or(studio::Language::system));
    StudioWindow window(translators, preferences);
    window.show();
    return app.exec();
}
