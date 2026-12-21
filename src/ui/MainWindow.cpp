#include "ui/MainWindow.h"

#include "engine/CameraProfile.h"
#include "engine/ColorChecker.h"
#include "engine/TiffFile.h"
#include "model/ProfileFile.h"
#include "platform/DisplayProfile.h"
#include "render/DisplayImage.h"
#include "ui/CalibrationDialog.h"
#include "ui/ImageView.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileOpenEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWindow>

#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("PX");

    // The calibration bar, shown above the photo while the card grid is placed.
    m_calibrationBar = new QWidget;
    auto *barLayout = new QHBoxLayout(m_calibrationBar);
    auto *instructions = new QLabel(
        tr("Drag the four handles onto the centres of the card's corner patches: dark skin, "
           "bluish green, black and white. Each small square should sit inside its patch."));
    instructions->setWordWrap(true);
    auto *measure = new QPushButton(tr("Measure"));
    auto *cancel = new QPushButton(tr("Cancel"));
    measure->setDefault(true);
    barLayout->addWidget(instructions, 1);
    barLayout->addWidget(cancel);
    barLayout->addWidget(measure);
    connect(measure, &QPushButton::clicked, this, [this] { measureCard(); });
    connect(cancel, &QPushButton::clicked, this, [this] { endCalibration(); });
    m_calibrationBar->hide();

    m_view = new ImageView;
    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_calibrationBar);
    layout->addWidget(m_view, 1);
    setCentralWidget(central);   // the window now owns these and deletes them

    m_status = new QLabel(tr("Open a raw file to begin."), this);
    statusBar()->addWidget(m_status);
    // connect() wires a signal to a block (here a lambda), as addObserver:usingBlock:.
    connect(m_view, &ImageView::zoomChanged, this, [this] { updateStatus(); });
    buildMenus();
    updateActions();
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

    QMenu *color = menuBar()->addMenu(tr("&Color"));
    m_calibrateAction = color->addAction(tr("&Calibrate from ColorChecker…"), this,
                                         [this] { startCalibration(); });
    m_applyProfileAction = color->addAction(tr("&Apply Profile…"), this,
                                            [this] { applyProfileFile(); });
    m_cameraProfileAction = color->addAction(tr("Use the Camera's &Own Profile"), this,
                                             [this] { useCameraProfile(); });
    color->addSeparator();
    // Before and after: the backslash key, as in Lightroom.
    m_compareAction = color->addAction(tr("&Show Camera's Own Profile"));
    m_compareAction->setCheckable(true);
    m_compareAction->setShortcut(QKeySequence(Qt::Key_Backslash));
    connect(m_compareAction, &QAction::toggled, this, [this](bool on) {
        m_showCameraProfile = on;
        updateWorking();
    });

    QMenu *help = menuBar()->addMenu(tr("&Help"));
    // A lambda, [this] { ... }, is a block, ^{ ... }, that captures `this`.
    QAction *aboutAction = help->addAction(tr("&About PX"), this, [this] { about(); });
    aboutAction->setMenuRole(QAction::AboutRole);
}

void MainWindow::updateActions()
{
    const bool open = !m_working.isNull();
    const bool raw = open && m_source.isRaw;
    m_exportAction->setEnabled(open);
    m_calibrateAction->setEnabled(raw);
    m_applyProfileAction->setEnabled(raw);
    m_cameraProfileAction->setEnabled(raw && m_recipe.hasProfile);
    m_compareAction->setEnabled(raw && m_recipe.hasProfile);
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
    SourceImage source;
    QString error;
    const bool ok = ImageFile::load(path, source, &error);
    QApplication::restoreOverrideCursor();
    statusBar()->clearMessage();
    if (!ok) {
        QMessageBox::warning(this, tr("Open"),
                             tr("PX cannot open %1.\n\n%2").arg(QFileInfo(path).fileName(), error));
        return false;
    }
    endCalibration();
    // std::move hands the pixels over instead of copying hundreds of megabytes, as one
    // would assign a pointer in C and forget the old one.
    m_source = std::move(source);
    m_recipe = Recipe();
    m_recipe.sourcePath = path;
    m_compareAction->setChecked(false);
    setWindowTitle(QFileInfo(path).fileName());
    setWindowFilePath(path);   // the Mac shows the file's icon in the title bar
    updateWorking();
    return true;
}

void MainWindow::updateWorking()
{
    if (!m_source.isRaw && m_source.image.isNull())
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    ImageFile::workingImage(m_source, m_recipe, m_showCameraProfile, m_working);
    QApplication::restoreOverrideCursor();
    updateDisplay();
    updateActions();
}

void MainWindow::updateDisplay()
{
    if (m_working.isNull())
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    m_view->setImage(toDisplayImage(m_working, displayProfile(this)));
    QApplication::restoreOverrideCursor();
    updateStatus();
}

void MainWindow::updateStatus()
{
    if (m_working.isNull())
        return;
    QString profile;
    if (m_source.isRaw) {
        if (!m_recipe.hasProfile)
            profile = tr("Camera's own profile");
        else if (m_showCameraProfile)
            profile = tr("Showing the camera's own profile (\\ to switch back)");
        else
            profile = tr("Profile: %1").arg(m_recipe.profileName);
    }
    m_status->setText(tr("%1 × %2 pixels    %3%    %4")
                          .arg(m_working.width())
                          .arg(m_working.height())
                          .arg(std::lround(m_view->zoom() * 100.0))
                          .arg(profile));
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
    // Export is always the recipe's result, even while comparing with the camera profile.
    Image exported;
    const Image *image = &m_working;
    if (m_showCameraProfile) {
        ImageFile::workingImage(m_source, m_recipe, false, exported);
        image = &exported;
    }
    QString error;
    const bool ok = TiffFile::write16(*image, path, &error);
    QApplication::restoreOverrideCursor();
    if (!ok)
        QMessageBox::warning(this, tr("Export TIFF"),
                             tr("PX cannot write %1.\n\n%2").arg(QFileInfo(path).fileName(), error));
    else
        statusBar()->showMessage(tr("Exported %1").arg(QFileInfo(path).fileName()), 5000);
}

// ---- Calibration ----------------------------------------------------------------

void MainWindow::startCalibration()
{
    if (!m_source.isRaw)
        return;
    m_view->showCardGrid(true);
    m_calibrationBar->show();
}

void MainWindow::endCalibration()
{
    m_view->showCardGrid(false);
    m_calibrationBar->hide();
}

void MainWindow::measureCard()
{
    ColorChecker::Sample samples[ColorChecker::kPatches];
    if (!ColorChecker::sample(m_source.raw.camera, m_view->cardCorners(), samples)) {
        QMessageBox::warning(this, tr("Calibrate"),
                             tr("Part of the grid is outside the photo. Move the handles "
                                "onto the card's corner patches."));
        return;
    }
    const QString camera = m_source.raw.cameraProfile.camera;
    const ProfileFit fit = fitProfile(samples, camera);
    if (!fit.ok) {
        QMessageBox::warning(this, tr("Calibrate"), fit.problem);
        return;
    }
    const ProfileFit cameraFit = evaluateProfile(samples, m_source.raw.cameraProfile);

    const QFileInfo source(m_recipe.sourcePath);
    const QString suggested = source.absolutePath() + "/" + source.completeBaseName() + "."
                              + ProfileFile::kSuffix;
    CalibrationDialog dialog(fit, cameraFit, samples, displayProfile(this), suggested, this);
    const bool apply = dialog.exec() == QDialog::Accepted;   // runs until the dialog closes
    if (apply) {
        const QString name = dialog.savedPath().isEmpty()
                                 ? tr("from %1").arg(source.fileName())
                                 : QFileInfo(dialog.savedPath()).fileName();
        endCalibration();
        setProfile(fit.profile, name);
    }
}

void MainWindow::applyProfileFile()
{
    const QString start = QFileInfo(m_recipe.sourcePath).absolutePath();
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Apply Profile"), start, tr("PX camera profile (*.%1)").arg(ProfileFile::kSuffix));
    if (path.isEmpty())
        return;
    CameraProfile profile;
    QString error;
    if (!ProfileFile::load(path, profile, &error)) {
        QMessageBox::warning(this, tr("Apply Profile"), error);
        return;
    }
    const QString camera = m_source.raw.cameraProfile.camera;
    if (profile.camera != camera
        && QMessageBox::question(this, tr("Apply Profile"),
                                 tr("This profile was made for a %1, but the photo is from a %2. "
                                    "Apply it anyway?").arg(profile.camera, camera))
               != QMessageBox::Yes)
        return;
    setProfile(profile, QFileInfo(path).fileName());
}

void MainWindow::useCameraProfile()
{
    m_recipe.hasProfile = false;
    m_recipe.profileName.clear();
    m_compareAction->setChecked(false);
    updateWorking();
}

void MainWindow::setProfile(const CameraProfile &profile, const QString &name)
{
    m_recipe.hasProfile = true;
    m_recipe.profile = profile;
    m_recipe.profileName = name;
    m_compareAction->setChecked(false);   // also updates, if it was on
    updateWorking();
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
