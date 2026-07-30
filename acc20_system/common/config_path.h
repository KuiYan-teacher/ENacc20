#ifndef ACC20_CONFIG_PATH_H
#define ACC20_CONFIG_PATH_H

#include <QString>
#include <QStringList>

/// 统一解析 DPU 配置文件位置。
class ConfigPath {
public:
    static QString resolve(const QString &fileName,
                           const QStringList &arguments = QStringList());
};

#endif // ACC20_CONFIG_PATH_H
