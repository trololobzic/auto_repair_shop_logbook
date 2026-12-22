#pragma once

#include <QSplashScreen>
#include <QProgressBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QGraphicsDropShadowEffect>

namespace arsl
{

class SplashScreen : public QSplashScreen
{
    Q_OBJECT

    using Base = QSplashScreen;

public:
    explicit SplashScreen(QPixmap background, QPixmap logo) :
        Base(createRoundedPixmap(std::move(background).scaled(m_size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation), 16),
             Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint),
        m_logo(std::move(logo).scaled(m_size / 15, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation))
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(m_size);

        QWidget * uiContainer = new QWidget(this);
        uiContainer->resize(m_size);
        uiContainer->setAttribute(Qt::WA_TranslucentBackground);

        m_statusLabel = new QLabel(uiContainer);
        m_statusLabel->setAlignment(Qt::AlignCenter);

        QGraphicsDropShadowEffect *textShadow = new QGraphicsDropShadowEffect(m_statusLabel);
        textShadow->setBlurRadius(3);
        textShadow->setColor(QColor(0, 0, 0, 200));
        textShadow->setOffset(1, 1);
        m_statusLabel->setGraphicsEffect(textShadow);
        m_statusLabel->setStyleSheet(
            "color: #f5f7f8;"
            "font-family: 'Arial';"
            "font-size: 13px;"
            "font-weight: 600;"
            "margin-bottom: 2px;"
        );

        m_progressBar = new QProgressBar(uiContainer);
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(0);
        m_progressBar->setTextVisible(false);

        m_progressBar->setFixedHeight(8);

        m_progressBar->setStyleSheet(
            "QProgressBar {"
            "   border: 2px solid rgba(0, 0, 0, 80);"
            "   border-radius: 4px;"
            "   background-color: rgba(255, 255, 255, 50);"
            "}"

            "QProgressBar::chunk {"
            "   background-color: #ff6f00;"
            "   border-radius: 4px;"
            "   background-clip: content;"
            "}"
        );

        QVBoxLayout * layout = new QVBoxLayout(uiContainer);
        layout->addStretch();
        layout->addWidget(m_statusLabel);
        layout->addWidget(m_progressBar);
        layout->setContentsMargins(50, 0, 50, 40);
        layout->setSpacing(6);
    }

    ~SplashScreen() override = default;

public slots:

    void start(int totalSteps)
    {
        m_progressBar->setRange(0, totalSteps);
    }

    void progress(int step)
    {
        m_progressBar->setValue(step);
    }

    void setStatusMessage(const QString & message)
    {
        m_statusLabel->setText(message);
    }

    void finishScreen(QWidget * mainWindow)
    {
        fadeOutAndClose(mainWindow);
        //finish(mainWindow);
    }

    void finishScreen()
    {
        fadeOutAndClose(nullptr);
        //close();
    }

protected:
    void mousePressEvent(QMouseEvent *) override
    {
        // Do nothing to disable closing on click
    }

    void paintEvent(QPaintEvent * e) override
    {
        Base::paintEvent(e);
        QPainter painter(this);

        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::TextAntialiasing);

        if (!m_logo.isNull()) {
            painter.drawPixmap(20, 20, m_logo);
        }

        QPoint shadowOffset(1, 1);
        QColor shadowColor(0, 0, 0, 180);

        const auto textX = 20 + m_size.width() / 15 + 5;
        const auto textY = 20 + (m_size.width() / 15) / 2;
        QFont fontTitle("Arial", 12, QFont::Bold);
        painter.setFont(fontTitle);
        painter.setPen(shadowColor);
        painter.drawText(textX + shadowOffset.x(), textY + shadowOffset.y(), "Auto repair shop logbook");
        painter.setPen(QColor("#f5f7f8"));
        painter.drawText(textX, textY, "Auto repair shop logbook");

        const auto lineHeight = painter.fontMetrics().height() + 4;
        const auto secondLineY = textY + lineHeight;
        QFont fontSubtitle("Arial", 11, QFont::DemiBold);
        painter.setFont(fontSubtitle);
        painter.setPen(shadowColor);
        painter.drawText(textX + shadowOffset.x(), secondLineY + shadowOffset.y(), "Trololobzic");
        painter.setPen(QColor("#f49b42"));
        painter.drawText(textX, secondLineY, "Trololobzic");
    }

private:
    void fadeOutAndClose(QWidget * mainWindow)
    {
        if (m_isClosing)
        {
            return;
        }
        m_isClosing = true;

        auto * anim = new QPropertyAnimation(this, "windowOpacity", this);
        anim->setDuration(400);
        anim->setStartValue(1.0);
        anim->setEndValue(0.0);
        anim->setEasingCurve(QEasingCurve::OutQuad);

        connect(anim, &QPropertyAnimation::finished, this, [this, mainWindow]{
            if (mainWindow)
            {
                finish(mainWindow);
            }
            else
            {
                close();
            }
        });

        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

    static QPixmap createRoundedPixmap(const QPixmap & src, int radius)
    {
        if (src.isNull())
        {
            return src;
        }

        QPixmap target(src.size());
        target.fill(Qt::transparent);

        QPainter painter(&target);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        QPainterPath path;
        path.addRoundedRect(QRectF(0, 0, src.width(), src.height()), radius, radius);
        painter.setClipPath(path);
        painter.drawPixmap(0, 0, src);
        painter.end();

        return target;
    }

private:
    constexpr static QSize m_size = QSize{800, 600};

    QPixmap m_logo;

    QProgressBar * m_progressBar = nullptr;
    QLabel * m_statusLabel = nullptr;

    bool m_isClosing = false;
};
}