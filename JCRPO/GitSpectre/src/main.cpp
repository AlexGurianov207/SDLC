#include "core/Models.h"
#include "ui/MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("GitSpectre"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    qRegisterMetaType<gitspectre::SourceConfig>();
    qRegisterMetaType<gitspectre::CommitMetadata>();
    qRegisterMetaType<gitspectre::RepositoryMetrics>();

    gitspectre::MainWindow window;
    window.show();

    return app.exec();
}
