// main.cpp: PX's entry point, as main() is in a C program.

#include "ui/MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    // `app` is an object on the stack, like a C struct variable, but with a constructor
    // that runs here and a destructor that runs when main returns. Qt programs make
    // exactly one application object, first.
    QApplication app(argc, argv);
    QApplication::setApplicationName("PX");
    QApplication::setApplicationVersion(PX_VERSION);

    MainWindow window;
    window.show();
    return app.exec();   // run the event loop until the last window closes or Quit
}
