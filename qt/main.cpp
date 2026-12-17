#include "Window.hpp"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    QFile theme(":/theme.qss");
    if (theme.open(QIODevice::ReadOnly)) {
        app.setStyleSheet(QString::fromUtf8(theme.readAll()));
    }
    Window window;
    if (app.arguments().contains("--fullscreen")) {
        new QShortcut(Qt::Key_Escape, &window, [&window] {
            if (window.isFullScreen()) window.showNormal();
        });
        window.showFullScreen();
    } else {
        window.show();
    }
    return app.exec();
}
