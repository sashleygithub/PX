// DisplayProfile on Linux and Windows: not yet read from the system, so sRGB is used.

#include "platform/DisplayProfile.h"

QByteArray displayProfile(QWidget *)
{
    return QByteArray();
}
