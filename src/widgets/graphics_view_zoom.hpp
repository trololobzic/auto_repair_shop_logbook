#pragma once

#include <QObject>
#include <QGraphicsView>
#include <QMouseEvent>
#include <QApplication>
#include <QScrollBar>
#include <QLabel>
#include <QDialog>
#include <qmath.h>

namespace arsl
{

class GraphicsViewZoom : public QObject
{
    Q_OBJECT

public:
    GraphicsViewZoom(QGraphicsView * view);
    void gentleZoom(double factor);
    void setModifiers(Qt::KeyboardModifiers modifiers);
    void setZoomFactorBase(double value);

private:
    bool eventFilter(QObject * object, QEvent * event);

    QGraphicsView * m_view = nullptr;
    Qt::KeyboardModifiers m_modifiers;
    double m_zoomFactorBase;
    QPointF m_targetScenePos, m_targetViewportPos;

signals:
    void zoomed();
};

inline GraphicsViewZoom::GraphicsViewZoom(QGraphicsView* view) :
    QObject(view),
    m_view(view)
{
    m_view->viewport()->installEventFilter(this);
    m_view->setMouseTracking(true);
    m_modifiers = Qt::NoModifier;
    m_zoomFactorBase = 1.0005;
}

inline void GraphicsViewZoom::gentleZoom(qreal factor)
{
    m_view->scale(factor, factor);
    m_view->centerOn(m_targetScenePos);
    QPointF delta_viewport_pos = m_targetViewportPos - QPointF(m_view->viewport()->width() / 2.0, m_view->viewport()->height() / 2.0);
    QPointF viewport_center = m_view->mapFromScene(m_targetScenePos) - delta_viewport_pos;
    m_view->centerOn(m_view->mapToScene(viewport_center.toPoint()));
    emit zoomed();
}

inline void GraphicsViewZoom::setModifiers(Qt::KeyboardModifiers modifiers)
{
    m_modifiers = modifiers;
}

inline void GraphicsViewZoom::setZoomFactorBase(qreal value)
{
    m_zoomFactorBase = value;
}

inline bool GraphicsViewZoom::eventFilter(QObject * object, QEvent * event)
{
    if (event->type() == QEvent::MouseMove)
    {
        const auto * mouse_event = static_cast<QMouseEvent*>(event);
        const auto delta = m_targetViewportPos - mouse_event->pos();
        if (qAbs(delta.x()) > 5 || qAbs(delta.y()) > 5)
        {
            m_targetViewportPos = mouse_event->pos();
            m_targetScenePos = m_view->mapToScene(mouse_event->pos());
        }
    }
    else if (event->type() == QEvent::Wheel)
    {
        const auto * wheel_event = static_cast<QWheelEvent*>(event);
        if (QApplication::keyboardModifiers() == m_modifiers)
        {
            if (wheel_event->orientation() == Qt::Vertical)
            {
                qreal angle = wheel_event->angleDelta().y();
                qreal factor = qPow(m_zoomFactorBase, angle);
                gentleZoom(factor);
                return true;
            }
        }
    }
    Q_UNUSED(object)
    return false;
}

}