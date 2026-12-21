// MainWindow: the window that shows one photo and its recipe.

#pragma once

#include "engine/Image.h"
#include "model/Recipe.h"
#include "render/ImageFile.h"

#include <QMainWindow>

class ImageView;
class QLabel;

// C++ idiom: `: public QMainWindow` is subclassing, like @interface MainWindow :
// NSWindowController. Q_OBJECT lets Qt's moc tool add signals, slots and run-time type
// information, much as the Objective-C runtime does for every class.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    bool openFile(const QString &path);

protected:
    void showEvent(QShowEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    // Sees the application's events before it does, to catch files sent from Finder.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildMenus();
    void open();
    void exportTiff();
    void updateWorking();      // runs the recipe over the source into m_working
    void updateDisplay();      // converts m_working for the display the window is on
    void updateStatus();
    void updateActions();
    void about();

    // Calibration from a ColorChecker shot.
    void startCalibration();
    void endCalibration();
    void measureCard();
    void applyProfileFile();
    void useCameraProfile();
    void setProfile(const CameraProfile &profile, const QString &name);

    Recipe m_recipe;
    SourceImage m_source;      // the file as opened
    Image m_working;           // the recipe applied to it, linear ProPhoto
    bool m_showCameraProfile = false;   // compare: the camera's own profile, not the recipe's

    ImageView *m_view = nullptr;
    QWidget *m_calibrationBar = nullptr;
    QLabel *m_status = nullptr;
    QAction *m_exportAction = nullptr;
    QAction *m_calibrateAction = nullptr;
    QAction *m_applyProfileAction = nullptr;
    QAction *m_cameraProfileAction = nullptr;
    QAction *m_compareAction = nullptr;
    bool m_watchingScreen = false;
};
