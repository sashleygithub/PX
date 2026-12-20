// DisplayProfile on the Mac, in Objective-C++: Objective-C and C++ in one file, so
// Cocoa can be called directly.

#include "platform/DisplayProfile.h"

#include <QWidget>

#import <AppKit/AppKit.h>

QByteArray displayProfile(QWidget *widget)
{
    // A Qt window's native id on the Mac is its NSView.
    NSView *view = reinterpret_cast<NSView *>(widget->window()->winId());
    NSScreen *screen = view.window.screen ? view.window.screen : NSScreen.mainScreen;
    NSData *icc = screen.colorSpace.ICCProfileData;
    return icc ? QByteArray::fromNSData(icc) : QByteArray();
}
