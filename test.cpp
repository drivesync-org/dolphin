#include "files.h"
#include <QFile>
#include <KAbstractFileItemActionPlugin>
#include <KFileItem>
#include <KFileItemListProperties>
#include <KOverlayIconPlugin>
#include <KPluginFactory>
#include <QAction>
#include <QApplication>
#include <QPluginLoader>
#include <QTimer>
#include <QWidget>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QWidget parent;
    QPluginLoader overlay(argv[1]), actions(argv[2]);
    auto icons = qobject_cast<KOverlayIconPlugin *>(overlay.instance());
    auto factory = qobject_cast<KPluginFactory *>(actions.instance());
    if (!icons || !factory) qFatal("Plugin loading failed");
    auto menu = factory->create<KAbstractFileItemActionPlugin>(&parent);
    const auto root = QUrl::fromLocalFile(argv[3]);
    const auto file = QUrl::fromLocalFile(root.toLocalFile() + "/a");
    auto items = [&](const QUrl &url) {
        return menu->actions(KFileItemListProperties(KFileItemList{KFileItem(url)}), &parent);
    };
    if (!items(QUrl::fromLocalFile(root.toLocalFile() + "2")).isEmpty() ||
        !items(QUrl("sftp://example.org/tmp/Drive Sync")).isEmpty()) return 1;
    const auto paper = QUrl::fromLocalFile(root.toLocalFile() + "/paper.dspaper");
    const auto document = QUrl::fromLocalFile(root.toLocalFile() + "/document.dsgdoc");
    icons->getOverlays(paper);
    icons->getOverlays(document);
    icons->getOverlays(root);
    icons->getOverlays(file);
    for (int i = 0; i < 520; ++i)
        icons->getOverlays(QUrl::fromLocalFile(file.toLocalFile() + QString::number(i)));

    QTimer timeout;
    QObject::connect(&timeout, &QTimer::timeout, [] { qFatal("Timed out"); });
    timeout.start(5000);
    QFile metadata(root.toLocalFile() + "/.directory");
    int stage = 0;
    QTimer check;
    QObject::connect(&check, &QTimer::timeout, [&] {
        if (stage == 0 && icons->getOverlays(root) == QStringList{"emblem-success"} && !metadata.exists()
            && icons->getOverlays(file).contains("emblem-drivesync-remote")
            && icons->getOverlays(QUrl::fromLocalFile(file.toLocalFile() + "0")) == QStringList{"emblem-success"}
            && icons->getOverlays(QUrl::fromLocalFile(file.toLocalFile() + "519")).contains("emblem-success")) {
            auto list = items(file);
            if (list.size() != 2) qFatal("Missing actions");
            list.first()->trigger();
            ++stage;
        } else if (stage == 1 && !metadata.exists() && icons->getOverlays(root) == QStringList{"emblem-success"}
                   && icons->getOverlays(file).contains("emblem-error")
                   && icons->getOverlays(QUrl::fromLocalFile(file.toLocalFile() + "1")) == QStringList{"emblem-drivesync-download"}
                   && icons->getOverlays(QUrl::fromLocalFile(file.toLocalFile() + "0")).contains("emblem-drivesync-syncing")) {
            if (!icons->getOverlays(paper).isEmpty() || !icons->getOverlays(document).isEmpty())
                qFatal("Web links must not show cloud or download emblems");
            items(root).last()->trigger();
            ++stage;
        } else if (stage == 2 && icons->getOverlays(file).isEmpty()
                   && icons->getOverlays(root).isEmpty() && items(file).isEmpty()) {
            if (metadata.exists()) qFatal("Unexpected folder metadata");
            app.quit();
        }
    });
    check.start(20);
    return app.exec();
}
