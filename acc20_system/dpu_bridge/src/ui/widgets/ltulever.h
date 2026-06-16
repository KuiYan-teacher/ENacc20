/*
 * @file ltulever.h
 * @brief 车钟手柄控件
 *
 * LTU 竖直推杆控件（对标 AC C20 单手柄复合车钟）
 * 支持拖拽操作、11挡LED指示灯、挡位文本显示、启用/禁用状态
 */
#ifndef LTULEVER_H
#define LTULEVER_H

#include <QWidget>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include "engine_data.h"

/// LTU 竖直推杆控件（对标 AC C20 单手柄复合车钟）
/// 支持拖拽操作、11挡LED指示灯、挡位文本显示、启用/禁用状态
class LTULever : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(int minimum READ minimum WRITE setMinimum)
    Q_PROPERTY(int maximum READ maximum WRITE setMaximum)
    Q_PROPERTY(bool enabled READ isEnabledEx WRITE setEnabledEx)

public:
    explicit LTULever(int min = -120, int max = 120, QWidget *parent = nullptr);

    int value() const { return m_value; }
    int minimum() const { return m_min; }
    int maximum() const { return m_max; }
    bool isEnabledEx() const { return m_enabled; }
    TelegraphGear currentGear() const { return m_currentGear; }

public slots:
    void setValue(int v);
    void setMinimum(int min);
    void setMaximum(int max);
    void setRange(int min, int max);
    void setEnabledEx(bool en);
    void setGear(TelegraphGear g);

signals:
    void valueChanged(int value);
    void valueChangeStarted();
    void valueChangeFinished(int value);
    void gearChanged(TelegraphGear gear);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    QSize minimumSizeHint() const override { return QSize(130, 480); }
    QSize sizeHint() const override { return QSize(150, 520); }

private:
    void handleDragTo(const QPoint &pt);
    int posToValue(const QPoint &pt) const;

    void drawBackground(QPainter &p);
    void drawGearLeds(QPainter &p);
    void drawHandle(QPainter &p);
    void drawBottomButtons(QPainter &p);

    int m_min;
    int m_max;
    int m_value;
    bool m_pressed;
    bool m_enabled;
    TelegraphGear m_currentGear;
};

#endif // LTULEVER_H
