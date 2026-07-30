/*
 * @file test_runner.h
 * @brief 测试运行器
 *
 * 管理所有测试用例的注册和执行
 * 提供统一的测试结果汇总和报告
 */
#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <QObject>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariant>

class CanBusSimulator;
class QSettings;

/// 测试用例信息
struct TestCase {
    QString name;        ///< 测试名称
    QString description;  ///< 测试描述
    QString category;     ///< 测试分类
};

/// 测试运行器
/// 管理所有测试用例的注册、执行和结果汇总
class TestRunner : public QObject {
    Q_OBJECT

public:
    explicit TestRunner(QObject *parent = nullptr);
    ~TestRunner();

    /// 加载测试配置
    /// @param configPath 配置文件路径
    void loadConfig(const QString &configPath);

    /// 执行所有测试
    /// @return 失败的测试数量
    int runAll();

    /// 执行指定分类的测试
    /// @param category 测试分类
    /// @return 失败的测试数量
    int runCategory(const QString &category);

    /// 获取CAN总线模拟器
    CanBusSimulator *canSimulator() const { return m_canSimulator; }

    /// 获取测试配置值
    QVariant configValue(const QString &key,
                          const QVariant &defaultValue = QVariant()) const;

    /// 注册测试用例
    void registerTest(const QString &category, const QString &name,
                      const QString &description);

    /// 获取所有已注册的测试用例
    QList<TestCase> testCases() const { return m_testCases; }

signals:
    /// 测试开始信号
    void testStarted(const QString &name);

    /// 测试完成信号
    /// @param name    测试名称
    /// @param passed  是否通过
    /// @param message 结果消息
    void testFinished(const QString &name, bool passed, const QString &message);

    /// 所有测试完成信号
    void allTestsFinished(int total, int passed, int failed);

private:
    /// 初始化CAN总线模拟器
    void initCanSimulator();

    /// 创建DPU节点模拟实例
    void initDpuNodes();

    /// 运行单个测试
    /// @param tc 测试用例
    /// @return 是否通过
    bool runTest(const TestCase &tc);

    // ---- 成员变量 ----
    CanBusSimulator *m_canSimulator;  ///< CAN总线模拟器
    QSettings *m_settings;            ///< 测试配置

    QList<TestCase> m_testCases;      ///< 所有测试用例
    QMap<QString, int> m_results;      ///< 测试结果 (分类 -> 失败数)
};

#endif // TEST_RUNNER_H
