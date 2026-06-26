#pragma once
#include <QObject>
#include <QProgressBar>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>
#include <functional>

namespace arsl
{

class ProgressBarBase : public QObject
{
    Q_OBJECT

    QProgressBar * m_progressBar = nullptr;

protected:
    explicit ProgressBarBase() = default;
    virtual ~ProgressBarBase() = default;

    template<class TMainWindow>
    void init(TMainWindow * windowPtr)
    {
        m_progressBar = new QProgressBar(windowPtr);
        m_progressBar->setTextVisible(false);
        m_progressBar->hide();
        m_progressBar->setMaximumWidth(100);

        windowPtr->statusBar()->addPermanentWidget(m_progressBar);
    }

protected slots:
    void start(int totalSteps)
    {
        disableUi();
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
        enableUi();
    }

protected:
    virtual void disableUi() = 0;
    virtual void enableUi() = 0;

    public:
    const QProgressBar * getProgressBarPtr() const
    {
        return m_progressBar;
    }
};

}
#if 0
class ProgressBarBase : public QObject
{
    Q_OBJECT

    QProgressBar * m_progressBar;

protected:
    explicit ProgressBarBase() = default;
    virtual ~ProgressBarBase() = default;

    template<class TMainWindow>
    void init(TMainWindow * windowPtr)
    {
        m_progressBar = new QProgressBar(windowPtr);
        m_progressBar->setRange(0, 0);
        m_progressBar->setValue(0);
        m_progressBar->setTextVisible(true);
        m_progressBar->hide();
        m_progressBar->setMaximumWidth(100);
        m_progressBar->setTextVisible(false);

        windowPtr->statusBar()->addPermanentWidget(m_progressBar);
    }

    /**
        \brief Run task in another thread. There is infinity progress bar in right bottom corner of main window
               during running the task
        \param job method for running task
        \param handleResult method for handling of the task results
        \example
        \code
            ProgressBar::run<int>([&]{ return m_db->getVersion(); },
                                  [&](int & res){ m_lineEdit->setText(res); });

        \endcode
    */
    template<typename T>
    void run(std::function<T(void)> job, std::function<void(T&)> handleResult = nullptr)
    {
        disableUi();
        m_progressBar->setRange(0, 0);
        m_progressBar->setValue(0);
        m_progressBar->show();

        decltype(auto) watcher = new QFutureWatcher<T>();

        auto handleResultWrapper = [this, watcher, handleResult]
        {
            T results = watcher->result();
            if (handleResult)
            {
                handleResult(results);
            }
            watcher->deleteLater();
            m_progressBar->hide();
            enableUi();
        };

        connect(watcher, &QFutureWatcher<T>::finished, handleResultWrapper);

        auto future = QtConcurrent::run(job);
        watcher->setFuture(future);
    }

    /*
    void run(std::function<void(void)> job)
    {
        disableUi();
        m_progressBar->setRange(0, 0);
        m_progressBar->setValue(0);
        m_progressBar->show();

        decltype(auto) watcher = new QFutureWatcher<void>();
        connect(watcher, &QFutureWatcher<void>::finished, [this, watcher]{ watcher->deleteLater(); m_progressBar->hide(); enableUi(); });

        auto future = QtConcurrent::run(job);
        watcher->setFuture(future);
    }
    */

    auto * getProgressBar()
    {
        return m_progressBar;
    }

protected:
    virtual void disableUi() = 0;
    virtual void enableUi() = 0;
};
#endif


#if 0
class WorkerImpl : public QObject
{
    Q_OBJECT
    using QObject::QObject;

signals:
    void finished();
    void progress();

public slots:

    void run(std::function<void(void)> job)
    {
        job();
        emit finished();
    }

    void run(std::vector<std::function<void(void)>> & jobs)
    {
        for(auto & job : jobs)
        {
            job();
            progress();
        }
        emit finished();
    }

};


template<class TMainWindow>
class ProgressBarBase
{
    std::unique_ptr<QProgressBar> m_progressBar = std::make_unique<QProgressBar>();

public:
    explicit ProgressBarBase() = default;
    virtual ~ProgressBarBase() = default;

    void init(TMainWindow * windowPtr)
    {
        m_progressBar->setRange(0, 0);
        m_progressBar->setValue(0);
        m_progressBar->setTextVisible(true);
        m_progressBar->hide();
        m_progressBar->setMaximumWidth(100);
        m_progressBar->setTextVisible(false);

        windowPtr->statusBar()->addPermanentWidget(m_progressBar.get());
    }

    template<class... TJobs>
    void run(TJobs... jobs)
    {
        constexpr auto jobsCount = sizeof...(jobs);
        static_assert(jobsCount > 0);

        disableUi();
        m_progressBar->setValue(0);
        m_progressBar->show();

        auto * worker = new WorkerImpl;
        auto * thread = new QThread;

        if constexpr (jobsCount == 1)
        {
            m_progressBar->setRange(0, 0);
            QObject::connect(thread, &QThread::started, worker, [&]{ worker->run((std::move(jobs),...)); });
        }
        else
        {
            m_progressBar->setRange(0, jobsCount);
            QObject::connect(thread, &QThread::started, worker, [&]{
                    std::vector<std::function<void(void)>> jobsVector;
                    (jobsVector.push_back(std::move(jobs)), ...);
                    worker->run(jobsVector);
                });
            QObject::connect(worker, &WorkerImpl::progress, [this]{ m_progressBar->setValue(m_progressBar->value() + 1); });
        }

        QObject::connect(worker, &WorkerImpl::finished, thread, &QThread::quit);
        //QObject::connect(thread, &QThread::finished, worker, &QObject::deleteLater);
        //QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
        QObject::connect(thread, &QThread::finished, [this]{qDebug() << "finished thread"; m_progressBar->hide(); enableUi(); });
        QObject::connect(thread, &QThread::finished, worker, &QObject::deleteLater);
        QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);

        worker->moveToThread(thread);
        thread->start();
    }

    QProgressBar* getProgressBar() const { return m_progressBar.get(); }

protected:
    virtual void disableUi() = 0;
    virtual void enableUi() = 0;
};

}
#endif