#include "studio_window.hpp"
#include "studio_build.hpp"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {
QString readNotice(const QString& path)
{
    QFile file(u":/licenses/"_s + path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

void dialogSize(QDialog& dialog, QSize preferred)
{
    if (const auto* parent = dialog.parentWidget()) {
        preferred = preferred.boundedTo(parent->size());
    }
    dialog.resize(preferred);
}
} // namespace

void StudioWindow::helpMenu()
{
    auto* help = menuBar()->addMenu(QString{});
    auto* about = help->addAction(QString{}, this, &StudioWindow::showAbout);
    auto* licenses = help->addAction(QString{}, this, &StudioWindow::showLicenses);
    bind([this, help, about, licenses] {
        help->setTitle(tr("&Help"));
        about->setText(tr("About FLAC Studio…"));
        licenses->setText(tr("License information…"));
    });
}

void StudioWindow::showAbout()
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("About FLAC Studio"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* intro = new QHBoxLayout;
    auto* icon = new QLabel;
    icon->setPixmap(windowIcon().pixmap(QSize(48, 48), devicePixelRatioF()));
    intro->addWidget(icon, 0, Qt::AlignTop);
    auto* description = new QVBoxLayout;
    auto* product = new QLabel(u"%1 %2"_s.arg(QCoreApplication::applicationName(),
                                             QCoreApplication::applicationVersion()));
    auto titleFont = product->font();
    titleFont.setPointSize(titleFont.pointSize() + 5);
    titleFont.setBold(true);
    product->setFont(titleFont);
    description->addWidget(product);
    description->addWidget(new QLabel(u"Copyright © 2026 Kaido-MSVC · MIT License"_s));
    intro->addLayout(description, 1);
    layout->addLayout(intro);

    const auto commit = QStringLiteral(STUDIO_GIT_COMMIT);
    static_assert(sizeof(void*) == 8);
#if !defined(_M_X64)
#error FLAC Studio requires Windows x64.
#endif
    const QStringList components{
        u"Qt %1"_s.arg(QString::fromLatin1(qVersion())),
        u"libFLAC %1"_s.arg(studio::codecVersion()),
        u"C++%1 · %2"_s.arg(QStringLiteral(STUDIO_CXX_STANDARD), QStringLiteral(STUDIO_COMPILER)),
        u"Windows x64"_s
    };
    auto* details = new QLabel(components.join(u"   |   "_s));
    details->setWordWrap(true);
    details->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(details);
    const auto buildDetails = (QStringList{product->text(), u"Copyright © 2026 Kaido-MSVC"_s,
        u"MIT License"_s} + components + QStringList{
        tr("Git commit: %1").arg(commit.isEmpty() ? tr("Unavailable") : commit)}).join(u'\n');

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    auto* licenses = buttons->addButton(tr("License information…"), QDialogButtonBox::ActionRole);
    auto* copy = buttons->addButton(tr("Copy version information"), QDialogButtonBox::ActionRole);
    connect(licenses, &QPushButton::clicked, this, &StudioWindow::showLicenses);
    connect(copy, &QPushButton::clicked, &dialog, [buildDetails] { QApplication::clipboard()->setText(buildDetails); });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    layout->setContentsMargins(18, 18, 18, 14);
    layout->setSpacing(14);
    dialogSize(dialog, {520, dialog.sizeHint().height()});
    dialog.exec();
}

void StudioWindow::showLicenses()
{
    const auto catalog = QJsonDocument::fromJson(readNotice(u"catalog.json"_s).toUtf8()).array();
    QDialog dialog(this);
    dialog.setWindowTitle(tr("License information"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* split = new QSplitter;
    split->setChildrenCollapsible(false);
    auto* components = new QListWidget;
    components->setAccessibleName(tr("Software components"));
    components->setTextElideMode(Qt::ElideRight);
    auto* detail = new QPlainTextEdit;
    detail->setReadOnly(true);
    detail->setAccessibleName(tr("Component information and license text"));
    split->addWidget(components);
    split->addWidget(detail);
    split->setSizes({225, 615});
    split->setStretchFactor(1, 1);
    layout->addWidget(split, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    auto* copy = buttons->addButton(tr("Copy full license text"), QDialogButtonBox::ActionRole);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    QString fullLicense;
    connect(copy, &QPushButton::clicked, &dialog, [&fullLicense] {
        QApplication::clipboard()->setText(fullLicense);
    });
    connect(components, &QListWidget::currentRowChanged, &dialog, [&, this](int row) {
        if (row < 0 || row >= catalog.size()) {
            return;
        }
        const auto entry = catalog.at(row).toObject();
        const auto field = [&entry](QStringView key) { return entry.value(key).toString(); };
        auto version = field(u"version");
        if (version == u"studio") {
            version = QCoreApplication::applicationVersion();
        } else if (version == u"qt") {
            version = QString::fromLatin1(qVersion());
        } else if (version == u"flac") {
            version = studio::codecVersion();
        }
        if (version.isEmpty()) {
            version = tr("Included with Qt %1 (no upstream version recorded)").arg(QString::fromLatin1(qVersion()));
        }
        auto info = QStringList{field(u"name"), tr("Version: %1").arg(version),
                                tr("License: %1").arg(field(u"license"))};
        if (const auto homepage = field(u"homepage"); !homepage.isEmpty()) {
            info << tr("Project website: %1").arg(homepage);
        }
        if (const auto source = field(u"source"); source == u"studio") {
            info << tr("Source code: Source ZIP supplied with this build.");
        } else if (!source.isEmpty()) {
            info << tr("Corresponding source archive: %1").arg(source);
        }
        if (const auto url = field(u"sourceUrl"); !url.isEmpty()) {
            info << url;
        }
        if (field(u"name") == u"Qt Base") {
            info << tr("You may replace the Qt DLLs with compatible builds and reverse engineer this application to debug your modifications to the Qt libraries under the LGPL.");
        }
        fullLicense = field(u"copyright");
        const auto files = entry.value(u"files").toArray();
        for (const auto& file : files) {
            fullLicense += u"\n\n"_s + readNotice(file.toString());
        }
        detail->setPlainText(info.join(u'\n') + u"\n\n"_s + fullLicense);
    });
    for (const auto& item : catalog) {
        const auto name = item.toObject().value(u"name").toString();
        auto* listItem = new QListWidgetItem(name, components);
        listItem->setToolTip(name);
    }
    copy->setEnabled(components->count() > 0);
    components->setCurrentRow(0);
    if (components->count() == 0) {
        detail->setPlainText(tr("The embedded license catalog could not be read."));
    }
    dialogSize(dialog, {870, 570});
    dialog.exec();
}
