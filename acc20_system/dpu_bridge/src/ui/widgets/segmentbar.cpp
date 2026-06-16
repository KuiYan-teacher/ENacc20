/*
 * @file segmentbar.cpp
 * @brief 条形指示器控件实现
 *
 * 分段式柱状图绘制
 */
#include "segmentbar.h"

SegmentBar::SegmentBar(const QString &title, int min, int max, QWidget *parent)
    : QWidget(parent)
    , m_title(title)
    , m_min(min)
    , m_max(max)
    , m_value(0)
    , m_segments(20)
{
    setMinimumSize(60, 250);
}

void SegmentBar::setValue(int val)
{
    int nv = qBound(m_min, val, m_max);
    if (nv != m_value) {
        m_value = nv;
        update();
        emit valueChanged(m_value);
    }
}

void SegmentBar::setTitle(const QString &title)
{
    m_title = title;
    update();
}

void SegmentBar::setSegmentCount(int count)
{
    m_segments = qBound(5, count, 50);
    update();
}

void SegmentBar::setRange(int min, int max)
{
    m_min = min;
    m_max = max;
    m_value = qBound(m_min, m_value, m_max);
    update();
}

void SegmentBar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    drawTitle(painter);
    drawSegments(painter);
    drawValue(painter);
}

void SegmentBar::drawTitle(QPainter &painter)
{
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 7, QFont::Bold));
    painter.drawText(QRect(0, 0, width(), 20), Qt::AlignCenter, m_title);
}

void SegmentBar::drawSegments(QPainter &painter)
{
    int gap = 2;
    int barWidth = 30;
    int startX = (width() - barWidth) / 2;
    int startY = 30;
    int h = height() - 60;
    int segmentHeight = (h - (m_segments - 1) * gap) / m_segments;

    double ratio = static_cast<double>(m_value - m_min) / (m_max - m_min);
    int activeSegments = qRound(ratio * m_segments);

    for (int i = 0; i < m_segments; ++i) {
        int y = startY + h - (i + 1) * segmentHeight - i * gap;
        QRect rect(startX, y, barWidth, segmentHeight);

        if (i < activeSegments) {
            painter.setBrush(QColor("#a8b5bd")); // 点亮
        } else {
            painter.setBrush(QColor("#333333")); // 熄灭
        }
        painter.setPen(QPen(Qt::black, 1));
        painter.drawRect(rect);
    }
}

void SegmentBar::drawValue(QPainter &painter)
{
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 8, QFont::Bold));
    painter.drawText(QRect(0, height() - 25, width(), 20),
                     Qt::AlignCenter, QString::number(m_value));
}
