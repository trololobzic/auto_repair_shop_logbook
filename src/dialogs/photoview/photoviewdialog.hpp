#pragma once

#include <QDialog>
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

#include "widgets/graphics_view_zoom.hpp"

namespace arsl
{

class PhotoViewDialog : public QDialog
{
    Q_OBJECT

public:
    PhotoViewDialog(const QByteArray & imageData, const QString & description, QWidget * parent = nullptr);
    ~PhotoViewDialog() override = default;

protected:
    void showEvent(QShowEvent * event) override;
    void resizeEvent(QResizeEvent * event) override;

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
