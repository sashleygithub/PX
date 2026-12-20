// MainWindow: the window that shows one photo and its recipe.

#pragma once

#include "engine/Image.h"
#include "model/Recipe.h"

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
    void updateDisplay();      // converts m_image for the display the window is on
    void updateStatus();
    void about();

    Recipe m_recipe;
    Image m_image;             // the photo, decoded, in linear ProPhoto
    ImageView *m_view = nullptr;
    QLabel *m_status = nullptr;
    QAction *m_exportAction = nullptr;
    bool m_watchingScreen = false;
};
