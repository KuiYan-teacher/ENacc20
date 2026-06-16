/*
 * @file segmentbar.h
 * @brief 条形指示器控件
 *
 * 分段式柱状图控件
 * 用于显示 SETP（设定值）和 LEVER（手柄值）
 */
#ifndef SEGMENTBAR_H
#define SEGMENTBAR_H

#include <QWidget>
#include <QPainter>
#include <QPainterPath>

/// 分段式柱状图控件
/// 用于显示 SETP（设定值）和 LEVER（手柄值）
class SegmentBar : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(QString title READ title WRITE setTitle)
    Q_PROPERTY(int segmentCount READ segmentCount WRITE setSegmentCount)

public:
    explicit SegmentBar(const QString &title = "",
                        int min = -120, int max = 120,
                        QWidget *parent = nullptr);

    int value() const { return m_value; }
    QString title() const { return m_title; }
    int segmentCount() const { return m_segments; }
    int minimum() const { return m_min; }
    int maximum() const { return m_max; }

public slots:
    void setValue(int val);
    void setTitle(const QString &title);
    void setSegmentCount(int count);
    void setRange(int min, int max);

signals:
    void valueChanged(int value);

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize minimumSizeHint() const override { return QSize(60, 250); }
    QSize sizeHint() const override { return QSize(80, 300); }

private:
    void drawTitle(QPainter &painter);
    void drawSegments(QPainter &painter);
    void drawValue(QPainter &painter);

    QString m_title;
    int m_min;
    int m_max;
    int m_value;
    int m_segments;
};

#endif // SEGMENTBAR_H
