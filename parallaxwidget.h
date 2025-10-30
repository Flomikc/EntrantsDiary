#ifndef PARALLAXWIDGET_H
#define PARALLAXWIDGET_H

#include <QWidget>
#include <QPixmap>
#include <QPoint>
#include <QPainter>

class ParallaxWidget : public QWidget
{
    Q_OBJECT

public:
    ParallaxWidget(const QPixmap& pixmap, QWidget* parent = nullptr);
    void setOffset(const QPoint& offset);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPixmap m_pixmap;
    QPoint m_offset;
};

#endif // PARALLAXWIDGET_H
