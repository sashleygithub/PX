#include "ui/MainWindow.h"

#include "engine/TiffFile.h"
#include "platform/DisplayProfile.h"
#include "render/DisplayImage.h"
#include "render/ImageFile.h"
#include "ui/ImageView.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileOpenEvent>
#include <QMimeData>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QWindow>

#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("PX");
    m_view = new ImageView(this);
    setCentralWidget(m_view);   // the window now owns the view and deletes it
    m_status = new QLabel(tr("Open a raw file to begin."), this);
    statusBar()->addWidget(m_status);
    // connect() wires a signal to a block (here a lambda), as addObserver:usingBlock:.
    connect(m_view, &ImageView::zoomChanged, this, [this] { updateStatus(); });
    buildMenus();
    resize(1200, 800);
    setAcceptDrops(true);   // a photo dragged onto the window opens
    // On the Mac, a file double-clicked in Finder, chosen with Open With or dropped on
    // the Dock icon arrives as a FileOpen event sent to the application object, so the
    // window watches the application's events for it.
    qApp->installEventFilter(this);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::FileOpen) {
        openFile(static_cast<QFileOpenEvent *>(event)->file());   // a C cast, checked by type()
        return true;   // handled
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (!urls.isEmpty() && urls.first().isLocalFile())
        openFile(urls.first().toLocalFile());
}

void MainWindow::buildMenus()
{
    QMenu *file = menuBar()->addMenu(tr("&File"));
    QAction *openAction = file->addAction(tr("&Open…"), this, [this] { open(); });
    openAction->setShortcut(QKeySequence::Open);
    m_exportAction = file->addAction(tr("&Export TIFF…"), this, [this] { exportTiff(); });
    m_exportAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_E));
    m_exportAction->setEnabled(false);
    // QKeySequence::Quit is Command-Q on the Mac and the system's own key elsewhere.
    // On the Mac, Qt moves Quit and About into the application menu by itself.
    QAction *quit = file->addAction(tr("&Quit"), qApp, &QApplication::quit);
    quit->setShortcut(QKeySequence::Quit);
    quit->setMenuRole(QAction::QuitRole);

    QMenu *view = menuBar()->addMenu(tr("&View"));
    QAction *fit = view->addAction(tr("&Fit in Window"), m_view, &ImageView::zoomToFit);
    fit->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    QAction *actual = view->addAction(tr("&Actual Pixels"), m_view, &ImageView::zoomToActualPixels);
    actual->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_1));
    QAction *in = view->addAction(tr("Zoom &In"), m_view, &ImageView::zoomIn);
    in->setShortcuts({QKeySequence::ZoomIn, QKeySequence(Qt::CTRL | Qt::Key_Equal)});
    QAction *out = view->addAction(tr("Zoom &Out"), m_view, &ImageView::zoomOut);
    out->setShortcut(QKeySequence::ZoomOut);

    QMenu *help = menuBar()->addMenu(tr("&Help"));
    // A lambda, [this] { ... }, is a block, ^{ ... }, that captures `this`.
    QAction *aboutAction = help->addAction(tr("&About PX"), this, [this] { about(); });
    aboutAction->setMenuRole(QAction::AboutRole);
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    // Once the window exists on screen, redraw the photo for a display's own profile
    // whenever the window moves to another display.
    if (!m_watchingScreen && windowHandle()) {
        m_watchingScreen = true;
        connect(windowHandle(), &QWindow::screenChanged, this, [this] { updateDisplay(); });
    }
}

void MainWindow::open()
{
    const QString start = m_recipe.sourcePath.isEmpty()
                              ? QString()
                              : QFileInfo(m_recipe.sourcePath).absolutePath();
    const QString path = QFileDialog::getOpenFileName(this, tr("Open"), start,
                                                      ImageFile::openFilter());
    if (!path.isEmpty())
        openFile(path);
}

bool MainWindow::openFile(const QString &path)
{
    statusBar()->showMessage(tr("Opening %1…").arg(QFileInfo(path).fileName()));
    statusBar()->repaint();   // show it now: the event loop is busy until the file is read
    QApplication::setOverrideCursor(Qt::WaitCursor);   // decoding a raw file takes seconds
    Image image;
    QString error;
    const bool ok = ImageFile::load(path, image, &error);
    QApplication::restoreOverrideCursor();
    statusBar()->clearMessage();
    if (!ok) {
        QMessageBox::warning(this, tr("Open"),
                             tr("PX cannot open %1.\n\n%2").arg(QFileInfo(path).fileName(), error));
        return false;
    }
    // std::move hands the pixels over instead of copying 540 MB, as one would assign
    // a pointer in C and forget the old one.
    m_image = std::move(image);
    m_recipe = Recipe();
    m_recipe.sourcePath = path;
    setWindowTitle(QFileInfo(path).fileName());
    setWindowFilePath(path);   // the Mac shows the file's icon in the title bar
    m_exportAction->setEnabled(true);
    updateDisplay();
    return true;
}

void MainWindow::updateDisplay()
{
    if (m_image.isNull())
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    m_view->setImage(toDisplayImage(m_image, displayProfile(this)));
    QApplication::restoreOverrideCursor();
    updateStatus();
}

void MainWindow::updateStatus()
{
    if (m_image.isNull())
        return;
    m_status->setText(tr("%1 × %2 pixels    %3%")
                          .arg(m_image.width())
                          .arg(m_image.height())
                          .arg(std::lround(m_view->zoom() * 100.0)));
}

void MainWindow::exportTiff()
{
    const QFileInfo source(m_recipe.sourcePath);
    const QString suggested = source.absolutePath() + "/" + source.completeBaseName() + ".tif";
    const QString path = QFileDialog::getSaveFileName(this, tr("Export TIFF"), suggested,
                                                      tr("TIFF (*.tif *.tiff)"));
    if (path.isEmpty())
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    const bool ok = TiffFile::write16(m_image, path, &error);
    QApplication::restoreOverrideCursor();
    if (!ok)
        QMessageBox::warning(this, tr("Export TIFF"),
                             tr("PX cannot write %1.\n\n%2").arg(QFileInfo(path).fileName(), error));
    else
        statusBar()->showMessage(tr("Exported %1").arg(QFileInfo(path).fileName()), 5000);
}

void MainWindow::about()
{
    QMessageBox::about(this, tr("About PX"),
                       tr("<p><b>PX %1</b></p>"
                          "<p>A photo editor for fine-art landscape photography.</p>"
                          "<p>Free software under the GNU GPL 3.</p>"
                          "<p>Raw files are decoded by LibRaw; colour is managed by "
                          "Little CMS.</p>")
                           .arg(QApplication::applicationVersion()));
}
