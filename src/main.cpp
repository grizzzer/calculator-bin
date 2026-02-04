#include "mainwindow.h"
#include <QApplication>
#include <QStyleFactory>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Advanced Calculator");
    app.setStyle(QStyleFactory::create("Fusion"));
    
    calc::MainWindow window;
    window.show();
    
    return app.exec();
}
