#include "config_path.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

QString ConfigPath::resolve(const QString &fileName,
                            const QStringList &arguments)
{
    for (int i = 0; i < arguments.size(); ++i) {
        const QString argument = arguments.at(i);
        if (argument == QStringLiteral("--config") && i + 1 < arguments.size()) {
            return QFileInfo(arguments.at(i + 1)).absoluteFilePath();
        }
        if (argument.startsWith(QStringLiteral("--config="))) {
            return QFileInfo(argument.mid(9)).absoluteFilePath();
        }
    }

    const QStringList candidates = {
        QDir(QStringLiteral("/opt/acc20/etc")).filePath(fileName),
        QDir(QCoreApplication::applicationDirPath()).filePath(fileName),
        QDir(QCoreApplication::applicationDirPath()).filePath(
            QStringLiteral("../etc/") + fileName),
        QDir::current().filePath(fileName)
    };
    for (const QString &candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            return QFileInfo(candidate).absoluteFilePath();
        }
    }
    return QFileInfo(candidates.constLast()).absoluteFilePath();
}
