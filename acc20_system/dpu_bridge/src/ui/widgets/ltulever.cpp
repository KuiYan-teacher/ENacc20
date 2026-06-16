/*
 * @file ltulever.cpp
 * @brief 车钟手柄控件实现
 *
 * LTU 竖直推杆绘制和鼠标交互（对标 AC C20 单手柄复合车钟）
 */
#include "ltulever.h"
#include <cmath>

LTULever::LTULever(int min, int max, QWidget *parent)
    : QWidget(parent)
    , m_min(min)
    , m_max(max)
    , m_value(0)
    , m_pressed(false)
    , m_enabled(true)
    , m_currentGear(TG_STOP)
{
    setMinimumSize(130, 480);
}

void LTULever::setValue(int v)
{
    int nv = qBound(m_min, v, m_max);
    if (nv == m_value) return;
    m_value = nv;

    TelegraphGear newGear = valueToGear(m_value, m_currentGear);
    if (newGear != m_currentGear) {
        m_currentGear = newGear;
        emit gearChanged(m_currentGear);
    }

    update();
    emit valueChanged(m_value);
}

void LTULever::setMinimum(int min)
{
    m_min = min;
    m_value = qBound(m_min, m_value, m_max);
    update();
}

void LTULever::setMaximum(int max)
{
    m_max = max;
    m_value = qBound(m_min, m_value, m_max);
    update();
}

void LTULever::setRange(int min, int max)
{
    m_min = min;
    m_max = max;
    m_value = qBound(m_min, m_value, m_max);
    update();
}

void LTULever::setEnabledEx(bool en)
{
    if (m_enabled != en) {
        m_enabled = en;
        update();
    }
}

void LTULever::setGear(TelegraphGear g)
{
    if (m_currentGear != g) {
        m_currentGear = g;
        update();
    }
}

// ============================================================
// 绘制
// ============================================================
void LTULever::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    drawBackground(p);
    drawGearLeds(p);
    drawHandle(p);
    drawBottomButtons(p);
}

void LTULever::drawBackground(QPainter &p)
{
    int w = width();
    int h = height();

    QLinearGradient bgGrad(0, 0, w, 0);
    bgGrad.setColorAt(0, QColor(0x3a, 0x3a, 0x3a));
    bgGrad.setColorAt(0.3, QColor(0x5a, 0x5a, 0x5a));
    bgGrad.setColorAt(0.7, QColor(0x5a, 0x5a, 0x5a));
    bgGrad.setColorAt(1, QColor(0x3a, 0x3a, 0x3a));
    p.setBrush(bgGrad);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(0, 0, w, h, 8, 8);

    QLinearGradient borderGrad(0, 0, w, h);
    borderGrad.setColorAt(0, QColor(0x88, 0x88, 0x88));
    borderGrad.setColorAt(0.5, QColor(0x55, 0x55, 0x55));
    borderGrad.setColorAt(1, QColor(0x88, 0x88, 0x88));
    p.setPen(QPen(borderGrad, 2));
    p.drawRoundedRect(1, 1, w-2, h-2, 7, 7);

    QRect topLabel(0, 4, w, 24);
    p.setPen(QColor(0x66, 0x66, 0x66));
    p.setFont(QFont("Arial", 10, QFont::Bold));
    p.drawText(topLabel, Qt::AlignCenter, QString("C-20W-ACT"));
}

void LTULever::drawGearLeds(QPainter &p)
{
    int w = width();
    int h = height();
    int margin = 10;
    int grooveTop = margin + 30;
    int grooveH = h - grooveTop - 130;
    int slotCount = 11;

    double slotSpacing = static_cast<double>(grooveH) / (slotCount - 1);

    int centerX = w / 2;
    int grooveWidth = 36;

    QRect grooveRect(centerX - grooveWidth/2, grooveTop, grooveWidth, grooveH);
    QLinearGradient grooveGrad(grooveRect.topLeft(), grooveRect.topRight());
    grooveGrad.setColorAt(0, QColor(0x1a, 0x1a, 0x1a));
    grooveGrad.setColorAt(0.3, QColor(0x33, 0x33, 0x33));
    grooveGrad.setColorAt(0.7, QColor(0x33, 0x33, 0x33));
    grooveGrad.setColorAt(1, QColor(0x1a, 0x1a, 0x1a));
    p.setBrush(grooveGrad);
    p.setPen(QPen(QColor(0x55, 0x55, 0x55), 1));
    p.drawRoundedRect(grooveRect, 4, 4);

    for (int i = 0; i < grooveH; i += 12) {
        p.setPen(QPen(QColor(0x2a, 0x2a, 0x2a), 1));
        p.drawLine(grooveRect.left() + 4, grooveTop + i, grooveRect.right() - 4, grooveTop + i);
    }

    for (int i = 0; i < slotCount; ++i) {
        TelegraphGear g = static_cast<TelegraphGear>(i);
        int y = grooveTop + static_cast<int>(i * slotSpacing);

        bool isActive = (g == m_currentGear);

        bool isAhead = (g < TG_STOP);
        bool isAstern = (g > TG_STOP);

        QColor ledColor = QColor(0x33, 0x44, 0x33);
        if (isActive && m_enabled) {
            ledColor = isAhead ? QColor(0x00, 0xff, 0x00) : (isAstern ? QColor(0xff, 0x33, 0x33) : QColor(0xff, 0xff, 0x00));
        } else if (!m_enabled) {
            ledColor = QColor(0x44, 0x44, 0x44);
        } else {
            ledColor = isAhead ? QColor(0x22, 0x44, 0x22) : (isAstern ? QColor(0x44, 0x22, 0x22) : QColor(0x44, 0x44, 0x22));
        }

        int leftX = centerX - 50;
        int rightX = centerX + 50;

        if (isActive && m_enabled) {
            int glowSize = 14;
            QRadialGradient glow(leftX + 6, y, glowSize);
            if (isAhead) {
                glow.setColorAt(0, QColor(0x00, 0xff, 0x00, 180));
                glow.setColorAt(0.5, QColor(0x00, 0xaa, 0x00, 60));
            } else if (isAstern) {
                glow.setColorAt(0, QColor(0xff, 0x33, 0x33, 180));
                glow.setColorAt(0.5, QColor(0xaa, 0x22, 0x22, 60));
            } else {
                glow.setColorAt(0, QColor(0xff, 0xff, 0x00, 180));
                glow.setColorAt(0.5, QColor(0xaa, 0xaa, 0x22, 60));
            }
            glow.setColorAt(1, QColor(0, 0, 0, 0));
            p.setBrush(glow);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(leftX + 6, y), glowSize, glowSize);

            QRadialGradient glowR(rightX - 6, y, glowSize);
            if (isAhead) {
                glowR.setColorAt(0, QColor(0x00, 0xff, 0x00, 180));
                glowR.setColorAt(0.5, QColor(0x00, 0xaa, 0x00, 60));
            } else if (isAstern) {
                glowR.setColorAt(0, QColor(0xff, 0x33, 0x33, 180));
                glowR.setColorAt(0.5, QColor(0xaa, 0x22, 0x22, 60));
            } else {
                glowR.setColorAt(0, QColor(0xff, 0xff, 0x00, 180));
                glowR.setColorAt(0.5, QColor(0xaa, 0xaa, 0x22, 60));
            }
            glowR.setColorAt(1, QColor(0, 0, 0, 0));
            p.setBrush(glowR);
            p.drawEllipse(QPointF(rightX - 6, y), glowSize, glowSize);
        }

        p.setBrush(ledColor);
        p.setPen(QPen(QColor(0x11, 0x11, 0x11), 1));
        p.drawEllipse(QPointF(leftX + 6, y), 5, 5);
        p.drawEllipse(QPointF(rightX - 6, y), 5, 5);
    }
}

void LTULever::drawHandle(QPainter &p)
{
    int w = width();
    int h = height();
    int margin = 10;
    int grooveTop = margin + 30;
    int grooveH = h - grooveTop - 130;
    int grooveWidth = 36;
    int centerX = w / 2;

    QRect grooveRect(centerX - grooveWidth/2, grooveTop, grooveWidth, grooveH);

    int handleH = qMax(60, grooveRect.height() / 6);
    double ratio = static_cast<double>(m_value - m_min) / (m_max - m_min);
    int y = grooveRect.top() + static_cast<int>((1.0 - ratio) * (grooveRect.height() - handleH));

    int handleWidth = 72;
    QRect handleRect(centerX - handleWidth/2, y, handleWidth, handleH);

    QRect shadow = handleRect.translated(3, 5);
    p.setBrush(QColor(0, 0, 0, 100));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(shadow, 10, 10);

    QLinearGradient hgrad(handleRect.topLeft(), handleRect.topRight());
    if (m_enabled) {
        hgrad.setColorAt(0, QColor(0x44, 0x44, 0x44));
        hgrad.setColorAt(0.3, QColor(0x55, 0x55, 0x55));
        hgrad.setColorAt(0.7, QColor(0x55, 0x55, 0x55));
        hgrad.setColorAt(1, QColor(0x44, 0x44, 0x44));
    } else {
        hgrad.setColorAt(0, QColor(0x33, 0x33, 0x33));
        hgrad.setColorAt(0.5, QColor(0x44, 0x44, 0x44));
        hgrad.setColorAt(1, QColor(0x33, 0x33, 0x33));
    }
    p.setBrush(hgrad);
    p.setPen(QPen(QColor(0x66, 0x66, 0x66), 2));
    p.drawRoundedRect(handleRect, 10, 10);

    QLinearGradient edgeGrad(handleRect.topLeft(), handleRect.bottomLeft());
    edgeGrad.setColorAt(0, QColor(0x66, 0x66, 0x66));
    edgeGrad.setColorAt(0.5, QColor(0x44, 0x44, 0x44));
    edgeGrad.setColorAt(1, QColor(0x33, 0x33, 0x33));
    p.setPen(QPen(edgeGrad, 1));
    p.drawLine(handleRect.topLeft(), handleRect.bottomLeft());

    QRect grip(handleRect.center().x() - 18, handleRect.top() + 8, 36, handleRect.height() / 3);
    QLinearGradient gripGrad(grip.topLeft(), grip.bottomLeft());
    gripGrad.setColorAt(0, QColor(0x33, 0x33, 0x33));
    gripGrad.setColorAt(1, QColor(0x22, 0x22, 0x22));
    p.setBrush(gripGrad);
    p.setPen(QPen(QColor(0x44, 0x44, 0x44), 1));
    p.drawRoundedRect(grip, 6, 6);

    p.setPen(QPen(QColor(0x55, 0x55, 0x55), 1));
    int grooves = 3;
    int grooveSpacing = (grip.width() - 12) / grooves;
    for (int i = 0; i < grooves; ++i) {
        int gx = grip.left() + 6 + i * grooveSpacing;
        p.drawLine(gx, grip.top() + 3, gx, grip.bottom() - 3);
    }

    int indicatorY = handleRect.top() + handleRect.height() / 2;
    int indicatorSize = 8;
    QColor indicatorColor = m_enabled ? QColor(0xff, 0x66, 0x00) : QColor(0x66, 0x66, 0x66);
    QRadialGradient indicatorGlow(centerX, indicatorY, 12);
    indicatorGlow.setColorAt(0, QColor(0xff, 0x66, 0x00, 120));
    indicatorGlow.setColorAt(1, QColor(0, 0, 0, 0));
    p.setBrush(indicatorGlow);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(centerX, indicatorY), 12, 12);

    p.setBrush(indicatorColor);
    p.setPen(QPen(QColor(0x33, 0x33, 0x33), 1));
    p.drawEllipse(QPointF(centerX, indicatorY), indicatorSize/2, indicatorSize/2);
}

void LTULever::drawBottomButtons(QPainter &p)
{
    int w = width();
    int h = height();

    int buttonAreaTop = h - 110;

    QRect buttonArea(4, buttonAreaTop, w - 8, 106);
    QLinearGradient areaGrad(buttonArea.topLeft(), buttonArea.bottomLeft());
    areaGrad.setColorAt(0, QColor(0x22, 0x22, 0x22));
    areaGrad.setColorAt(1, QColor(0x1a, 0x1a, 0x1a));
    p.setBrush(areaGrad);
    p.setPen(QPen(QColor(0x33, 0x33, 0x33), 1));
    p.drawRoundedRect(buttonArea, 4, 4);

    struct ButtonInfo {
        QString label;
        int x;
        int y;
        bool redLight;
        bool isPressed;
    };

    QList<ButtonInfo> buttons = {
        {"STOP", 10, buttonAreaTop + 8, false, false},
        {"BT", 10, buttonAreaTop + 44, true, false},
        {"BF", 10, buttonAreaTop + 80, false, false},
        {"A.SH", w - 42, buttonAreaTop + 8, false, false},
        {"EMERG", w - 42, buttonAreaTop + 44, true, false},
        {"FIXE", w - 42, buttonAreaTop + 80, false, false},
    };

    for (const auto &btn : buttons) {
        int btnSize = 30;
        QRect btnRect(btn.x, btn.y, btnSize, btnSize);

        QLinearGradient btnGrad(btnRect.topLeft(), btnRect.bottomRight());
        btnGrad.setColorAt(0, QColor(0x44, 0x44, 0x44));
        btnGrad.setColorAt(0.5, QColor(0x33, 0x33, 0x33));
        btnGrad.setColorAt(1, QColor(0x22, 0x22, 0x22));
        p.setBrush(btnGrad);
        p.setPen(QPen(QColor(0x55, 0x55, 0x55), 1));
        p.drawEllipse(btnRect);

        p.setPen(QColor(0x88, 0x88, 0x88));
        p.setFont(QFont("Arial", 6, QFont::Bold));
        p.drawText(btnRect, Qt::AlignCenter, btn.label);

        if (btn.redLight) {
            int lightX = btn.x + btnSize - 8;
            int lightY = btn.y + 6;

            QRadialGradient lightGlow(lightX, lightY, 5);
            lightGlow.setColorAt(0, QColor(0xff, 0x33, 0x33, 150));
            lightGlow.setColorAt(1, QColor(0, 0, 0, 0));
            p.setBrush(lightGlow);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(lightX, lightY), 5, 5);

            p.setBrush(QColor(0xff, 0x33, 0x33));
            p.setPen(QPen(QColor(0x66, 0x11, 0x11), 1));
            p.drawEllipse(QPointF(lightX, lightY), 2, 2);
        }
    }

    QRect emergBtn(w / 2 - 35, buttonAreaTop + 42, 70, 32);

    QLinearGradient emergGrad(emergBtn.topLeft(), emergBtn.bottomRight());
    emergGrad.setColorAt(0, QColor(0x88, 0x22, 0x22));
    emergGrad.setColorAt(0.5, QColor(0x66, 0x11, 0x11));
    emergGrad.setColorAt(1, QColor(0x44, 0x11, 0x11));
    p.setBrush(emergGrad);
    p.setPen(QPen(QColor(0xaa, 0x44, 0x44), 2));
    p.drawRoundedRect(emergBtn, 4, 4);

    p.setPen(QColor(0xff, 0x88, 0x88));
    p.setFont(QFont("Arial", 7, QFont::Bold));
    p.drawText(emergBtn, Qt::AlignCenter, QString("Emergency\nStop"));
}

// ============================================================
// 鼠标交互
// ============================================================
void LTULever::mousePressEvent(QMouseEvent *ev)
{
    if (ev->button() == Qt::LeftButton && m_enabled) {
        m_pressed = true;
        handleDragTo(ev->pos());
        emit valueChangeStarted();
    }
}

void LTULever::mouseMoveEvent(QMouseEvent *ev)
{
    if (m_pressed && m_enabled) {
        handleDragTo(ev->pos());
    }
}

void LTULever::mouseReleaseEvent(QMouseEvent *ev)
{
    Q_UNUSED(ev)
    if (m_pressed) {
        m_pressed = false;
        emit valueChangeFinished(m_value);
    }
}

int LTULever::posToValue(const QPoint &pt) const
{
    int margin = 10;
    int grooveH = height() - margin - 30 - 130;
    int grooveTop = margin + 30;
    int handleH = qMax(48, grooveH / 6);
    int usable = grooveH - handleH;
    int relY = qBound(0, pt.y() - grooveTop, usable);
    double ratio = 1.0 - static_cast<double>(relY) / static_cast<double>(usable);
    return qRound(m_min + ratio * (m_max - m_min));
}

void LTULever::handleDragTo(const QPoint &pt)
{
    int newVal = posToValue(pt);
    setValue(newVal);
}