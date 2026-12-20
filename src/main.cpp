// main.cpp: PX's entry point, as main() is in a C program.

#include "ui/MainWindow.h"

#include <QApplication>
#include <QStringList>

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
    // A file named on the command line opens at once: PX photo.NEF
    const QStringList args = QApplication::arguments();
    if (args.size() > 1)
        window.openFile(args.at(1));
    return app.exec();   // run the event loop until the last window closes or Quit
}
