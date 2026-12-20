#include "ui/MainWindow.h"

#include <QApplication>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("PX");
    auto *placeholder = new QLabel(tr("Open a raw file to begin."), this);
    placeholder->setAlignment(Qt::AlignCenter);
    setCentralWidget(placeholder);   // the window now owns the label and deletes it
    buildMenus();
    resize(1200, 800);
}

void MainWindow::buildMenus()
{
    QMenu *file = menuBar()->addMenu(tr("&File"));
    // QKeySequence::Quit is Command-Q on the Mac and the system's own key elsewhere.
    // On the Mac, Qt moves Quit and About into the application menu by itself.
    QAction *quit = file->addAction(tr("&Quit"), qApp, &QApplication::quit);
    quit->setShortcut(QKeySequence::Quit);
    quit->setMenuRole(QAction::QuitRole);

    QMenu *help = menuBar()->addMenu(tr("&Help"));
    // A lambda, [this] { ... }, is a block, ^{ ... }, that captures `this`.
    QAction *aboutAction = help->addAction(tr("&About PX"), this, [this] { about(); });
    aboutAction->setMenuRole(QAction::AboutRole);
}

void MainWindow::about()
{
    QMessageBox::about(this, tr("About PX"),
                       tr("<p><b>PX %1</b></p>"
                          "<p>A photo editor for fine-art landscape photography.</p>"
                          "<p>Free software under the GNU GPL 3.</p>")
                           .arg(QApplication::applicationVersion()));
}
