// MainWindow: the window that shows one photo and its recipe.

#pragma once

#include <QMainWindow>

// C++ idiom: `: public QMainWindow` is subclassing, like @interface MainWindow :
// NSWindowController. Q_OBJECT lets Qt's moc tool add signals, slots and run-time type
// information, much as the Objective-C runtime does for every class.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void buildMenus();
    void about();
};
