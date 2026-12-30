#include "photoviewdialog.hpp"

namespace arsl
{

PhotoViewDialog::PhotoViewDialog(const QByteArray & imageData, const QString & description, QWidget * parent) :
    QDialog(parent)
{
    setWindowFlags(windowFlags() | Qt::WindowMaximizeButtonHint);
    setWindowTitle(tr("Photo viewer"));
    setMinimumSize(600, 600);

    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene, this);

    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setRenderHint(QPainter::SmoothPixmapTransform);
    m_view->setDragMode(QGraphicsView::ScrollHandDrag);

    QPixmap pixmap;
    if (pixmap.loadFromData(imageData))
    {
        m_pixmapItem = m_scene->addPixmap(pixmap);
        m_scene->setSceneRect(pixmap.rect());
    }
    else
    {
        m_scene->addText(tr("Could not load photo"));
    }

    m_zoomHelper = new GraphicsViewZoom(m_view);

    m_descLabel = new QLabel(description, this);
    m_descLabel->setWordWrap(true);
    m_descLabel->setAlignment(Qt::AlignCenter);

    m_zoomLabel = new QLabel("Scale: 100%", this);
    m_zoomLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto * buttonRotateLeft = new QPushButton(this);
    auto * buttonRotateRight = new QPushButton(this);

    buttonRotateLeft->setIcon(QIcon(":/icons/rotate-left.png"));
    buttonRotateRight->setIcon(QIcon(":/icons/rotate-right.png"));

    auto * horizontalSpacer1 = new QSpacerItem(20, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
    auto * horizontalSpacer2 = new QSpacerItem(20, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

    auto * buttonsLayout = new QHBoxLayout();
    buttonsLayout->addSpacerItem(horizontalSpacer1);
    buttonsLayout->addWidget(buttonRotateLeft);
    buttonsLayout->addWidget(buttonRotateRight);
    buttonsLayout->addSpacerItem(horizontalSpacer2);

    auto * bottomLayout = new QHBoxLayout();
    bottomLayout->addWidget(m_zoomLabel);

    auto * layout = new QVBoxLayout(this);
    layout->addWidget(m_view, 1);
    layout->addLayout(buttonsLayout);
    layout->addWidget(m_descLabel);
    layout->addLayout(bottomLayout);

    connect(m_zoomHelper, &GraphicsViewZoom::zoomed, this, [this]() { m_userHasZoomed = true; updateZoomLabel(); });
    connect(buttonRotateLeft, &QPushButton::clicked, this, &PhotoViewDialog::rotateLeft);
    connect(buttonRotateRight, &QPushButton::clicked, this, &PhotoViewDialog::rotateRight);
}

void PhotoViewDialog::showEvent(QShowEvent * event)
{
    QDialog::showEvent(event);
    if (m_firstShow)
    {
        fitImageInView();
        m_firstShow = false;
    }
}

void PhotoViewDialog::resizeEvent(QResizeEvent * event)
{
    QDialog::resizeEvent(event);

    // Scaling only if user has not scaled yed
    if (!m_firstShow && !m_userHasZoomed)
    {
        fitImageInView();
    }
}

void PhotoViewDialog::fitImageInView()
{
    if (m_pixmapItem)
    {
        m_view->fitInView(m_pixmapItem, Qt::KeepAspectRatio);
        updateZoomLabel();
    }
}

void PhotoViewDialog::updateZoomLabel()
{
    if (!m_pixmapItem)
    {
        return;
    }

    double currentScale = m_view->transform().m11();
    int percentage = qRound(currentScale * 100.);

    m_zoomLabel->setText(QString(tr("Scale: %1%")).arg(percentage));
}

void PhotoViewDialog::rotateLeft()
{
    m_view->rotate(-90.0);
    if (!m_userHasZoomed)
    {
        fitImageInView();
    }
}

void PhotoViewDialog::rotateRight()
{
    m_view->rotate(90.0);
    if (!m_userHasZoomed)
    {
        fitImageInView();
    }
}

}