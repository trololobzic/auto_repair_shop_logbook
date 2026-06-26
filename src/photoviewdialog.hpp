#pragma once

#include <QObject>
#include <QGraphicsView>
#include <QMouseEvent>
#include <QApplication>
#include <QScrollBar>
#include <QLabel>
#include <QDialog>
#include <qmath.h>

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QPixmap>
#include <QPushButton>
#include <QShowEvent>
#include <QResizeEvent>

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


class PhotoViewDialog : public QDialog
{
    Q_OBJECT

public:
    PhotoViewDialog(const QByteArray & imageData, const QString & description, QWidget * parent = nullptr);
    ~PhotoViewDialog() override = default;

protected:
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void updateZoomLabel();
    void rotateLeft();
    void rotateRight();

private:
    void fitImageInView();

    QGraphicsView * m_view = nullptr;
    QGraphicsScene * m_scene = nullptr;
    QGraphicsPixmapItem * m_pixmapItem = nullptr;
    GraphicsViewZoom * m_zoomHelper = nullptr;
    QLabel * m_descLabel = nullptr;
    QLabel * m_zoomLabel = nullptr;

    bool m_firstShow = true;
    bool m_userHasZoomed = false;
};

}
