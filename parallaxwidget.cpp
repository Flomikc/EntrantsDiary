#include "parallaxwidget.h"

ParallaxWidget::ParallaxWidget(const QPixmap& pixmap, QWidget* parent)
    : QWidget(parent), m_pixmap(pixmap), m_offset(0, 0)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void ParallaxWidget::setOffset(const QPoint& offset) {
    m_offset = offset;
    update();
}

void ParallaxWidget::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.drawPixmap(m_offset.x(), m_offset.y(), m_pixmap);
}
