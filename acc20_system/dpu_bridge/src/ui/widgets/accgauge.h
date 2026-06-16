/*
 * @file accgauge.h
 * @brief 仪表盘控件
 *
 * 半圆形仪表盘控件
 * 模拟 AC C20 面板上的转速表、空气压力表、燃油指数表等
 */
#ifndef ACCGAUGE_H
#define ACCGAUGE_H

#include <QWidget>
#include <QPainter>
#include <QPainterPath>

/// 半圆形仪表盘控件
/// 模拟 AC C20 面板上的转速表、空气压力表、燃油指数表等
class AccGauge : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(QString status READ status WRITE setStatus)
    Q_PROPERTY(QString title READ title WRITE setTitle)
    Q_PROPERTY(QString unit READ unit WRITE setUnit)
    Q_PROPERTY(QColor activeColor READ activeColor WRITE setActiveColor)
    Q_PROPERTY(QColor backgroundColor READ backgroundColor WRITE setBackgroundColor)

public:
    explicit AccGauge(const QString &title = "",
                      const QString &unit = "",
                      int min = 0, int max = 100,
                      QWidget *parent = nullptr);

    int value() const { return m_value; }
    QString status() const { return m_status; }
    QString title() const { return m_title; }
    QString unit() const { return m_unit; }
    QColor activeColor() const { return m_activeColor; }
    QColor backgroundColor() const { return m_bgColor; }
    int minimum() const { return m_min; }
    int maximum() const { return m_max; }

public slots:
    void setValue(int val);
    void setStatus(const QString &status);
    void setTitle(const QString &title);
    void setUnit(const QString &unit);
    void setActiveColor(const QColor &color);
    void setBackgroundColor(const QColor &color);
    void setRange(int min, int max);

signals:
    void valueChanged(int value);

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize minimumSizeHint() const override { return QSize(200, 160); }
    QSize sizeHint() const override { return QSize(240, 180); }

private:
    void drawBackground(QPainter &painter, int radius);
    void drawArc(QPainter &painter, int radius);
    void drawNeedle(QPainter &painter, int radius);
    void drawLabels(QPainter &painter, int radius);

    QString m_title;
    QString m_unit;
    QString m_status;
    int m_min;
    int m_max;
    int m_value;
    QColor m_activeColor;
    QColor m_bgColor;
};

#endif // ACCGAUGE_H
