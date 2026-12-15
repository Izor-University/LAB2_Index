#include "Window.hpp"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    QFile theme(":/theme.qss");
    if (theme.open(QIODevice::ReadOnly)) {
        app.setStyleSheet(QString::fromUtf8(theme.readAll()));
    }
    Window window;
    window.show();
    return app.exec();
}
