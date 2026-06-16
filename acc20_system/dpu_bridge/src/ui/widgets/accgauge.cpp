/*
 * @file accgauge.cpp
 * @brief 仪表盘控件实现
 *
 * 半圆形仪表盘绘制，支持指针、刻度弧、数值显示
 */
#include "accgauge.h"
#include <QDebug>

AccGauge::AccGauge(const QString &title, const QString &unit,
                   int min, int max, QWidget *parent)
    : QWidget(parent)
    , m_title(title)
    , m_unit(unit)
    , m_min(min)
    , m_max(max)
    , m_value(min)
    , m_activeColor("#e0e0e0")
    , m_bgColor("#7b868c")
{
    setMinimumSize(200, 160);
}

void AccGauge::setValue(int val)
{
    int nv = qBound(m_min, val, m_max);
    if (nv != m_value) {
        m_value = nv;
        update();
        emit valueChanged(m_value);
    }
}

void AccGauge::setStatus(const QString &status)
{
    if (m_status != status) {
        m_status = status;
        update();
    }
}

void AccGauge::setTitle(const QString &title)
{
    m_title = title;
    update();
}

void AccGauge::setUnit(const QString &unit)
{
    m_unit = unit;
    update();
}

void AccGauge::setActiveColor(const QColor &color)
{
    m_activeColor = color;
    update();
}

void AccGauge::setBackgroundColor(const QColor &color)
{
    m_bgColor = color;
    update();
}

void AccGauge::setRange(int min, int max)
{
    m_min = min;
    m_max = max;
    m_value = qBound(m_min, m_value, m_max);
    update();
}

void AccGauge::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(width() / 2.0, height() * 0.7);

    int radius = qMin(width(), height()) * 0.45;

    drawBackground(painter, radius);
    drawArc(painter, radius);
    drawNeedle(painter, radius);
    drawLabels(painter, radius);
}

void AccGauge::drawBackground(QPainter &painter, int radius)
{
    painter.setPen(QPen(m_bgColor, 15, Qt::SolidLine, Qt::FlatCap));
    painter.drawArc(-radius, -radius, radius * 2, radius * 2, 0, 180 * 16);
}

void AccGauge::drawArc(QPainter &painter, int radius)
{
    double ratio = static_cast<double>(m_value - m_min) / (m_max - m_min);
    int spanAngle = static_cast<int>(-180 * ratio * 16);
    painter.setPen(QPen(m_activeColor, 15, Qt::SolidLine, Qt::FlatCap));
    painter.drawArc(-radius, -radius, radius * 2, radius * 2, 180 * 16, spanAngle);
}

void AccGauge::drawNeedle(QPainter &painter, int radius)
{
    painter.save();
    double ratio = static_cast<double>(m_value - m_min) / (m_max - m_min);
    double angle = 180.0 - (ratio * 180.0);
    painter.rotate(angle - 90);

    QPolygonF needle;
    needle << QPointF(-4, 0) << QPointF(4, 0) << QPointF(0, -radius - 5);
    painter.setBrush(Qt::white);
    painter.setPen(Qt::NoPen);
    painter.drawPolygon(needle);
    painter.restore();
}

void AccGauge::drawLabels(QPainter &painter, int radius)
{
    // 标题
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 8, QFont::Bold));
    painter.drawText(QRectF(-radius, -radius - 30, radius * 2, 20),
                     Qt::AlignCenter, m_title);

    // 数值 + 单位
    painter.setFont(QFont("Arial", 10, QFont::Bold));
    painter.drawText(QRectF(-radius, 20, radius * 2, 20),
                     Qt::AlignCenter, QString("%1 %2").arg(m_value).arg(m_unit));

    // 状态文字
    if (!m_status.isEmpty()) {
        painter.setFont(QFont("Arial", 9, QFont::Bold));
        painter.drawText(QRectF(-radius, 45, radius * 2, 20),
                         Qt::AlignCenter, m_status);
    }
}
