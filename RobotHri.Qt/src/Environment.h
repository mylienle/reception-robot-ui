#pragma once

#include <QByteArray>
#include <QString>

// qEnvironmentVariable() was added after the Qt 5.9 runtime on JetPack 4.
// qgetenv() has been available throughout Qt 5 and returns a UTF-8-compatible
// byte array for the environment values used by this application.
inline QString environmentValue(const char *name)
{
    return QString::fromLocal8Bit(qgetenv(name));
}
