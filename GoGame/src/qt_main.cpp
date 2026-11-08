#include <QtWidgets>
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("GoGame");
    window.resize(640, 480);
    window.show();
    return app.exec();
}