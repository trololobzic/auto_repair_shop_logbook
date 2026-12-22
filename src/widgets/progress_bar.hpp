#pragma once
#include <QObject>
#include <QProgressBar>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>
#include <functional>

namespace arsl
{

class ProgressBar : public QObject
{
    Q_OBJECT

    QProgressBar * m_progressBar = nullptr;

public:
    template<class TMainWindow>
    explicit ProgressBar(TMainWindow * windowPtr) :
        QObject(windowPtr)
    {
        m_progressBar = new QProgressBar(windowPtr);
        m_progressBar->setTextVisible(false);
        m_progressBar->hide();
        m_progressBar->setMaximumWidth(100);
        windowPtr->statusBar()->addPermanentWidget(m_progressBar);
    }

    virtual ~ProgressBar() = default;

signals:
    void disableUi();
    void enableUi();

public slots:
    void start(int totalSteps)
    {
        emit disableUi();
        m_progressBar->setValue(0);
        m_progressBar->setRange(0, totalSteps);
        m_progressBar->show();
    }

    void progress(int currentStep)
    {
        m_progressBar->setValue(currentStep);
    }

    void finish()
    {
        m_progressBar->hide();
        emit enableUi();
    }

public:
    const QProgressBar * getProgressBarPtr() const
    {
        return m_progressBar;
    }
};

}
