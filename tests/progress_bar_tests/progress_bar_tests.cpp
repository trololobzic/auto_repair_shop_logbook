#include <QTest>
#include <QMainWindow>
#include <QStatusBar>
#include "helpers/progress_bar_base.hpp"


class TestProgressBarBase;
namespace arsl::tests
{

class MockProgressBar : public arsl::ProgressBarBase
{
    Q_OBJECT

public:
    int disableUiCallCount = 0;
    int enableUiCallCount = 0;
    friend class ::TestProgressBarBase;

protected:
    void disableUi() override
    {
        disableUiCallCount++;
    }

    void enableUi() override
    {
        enableUiCallCount++;
    }
};

}

class TestProgressBarBase : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        if (!QApplication::instance()) {
            static int argc = 0;
            QApplication::setApplicationName("TestApp");
            new QApplication(argc, nullptr);
        }
    }

    void testInit()
    {
        QMainWindow window;
        // Создаем строку состояния, так как init() требует ее наличия
        window.setStatusBar(new QStatusBar(&window));
        arsl::tests::MockProgressBar progressBar;

        QVERIFY(progressBar.getProgressBarPtr() == nullptr);

        progressBar.init(&window);

        QVERIFY(progressBar.getProgressBarPtr() != nullptr);
        //QVERIFY(progressBar.getProgressBarPtr()->parentWidget() == &window);
        QVERIFY(!progressBar.getProgressBarPtr()->isVisible());
        QCOMPARE(progressBar.getProgressBarPtr()->maximumWidth(), 100);
        QVERIFY(!progressBar.getProgressBarPtr()->isTextVisible());
    }

    void testStart()
    {
        QMainWindow window;
        window.setStatusBar(new QStatusBar(&window));
        arsl::tests::MockProgressBar progressBar;
        progressBar.init(&window);

        const int totalSteps = 50;
        QMetaObject::invokeMethod(&progressBar, "start", Q_ARG(int, totalSteps));

        QCOMPARE(progressBar.getProgressBarPtr()->minimum(), 0);
        QCOMPARE(progressBar.getProgressBarPtr()->maximum(), totalSteps);
        QCOMPARE(progressBar.getProgressBarPtr()->value(), 0);
        QVERIFY(progressBar.getProgressBarPtr()->isVisible());
        QCOMPARE(progressBar.disableUiCallCount, 1);
        QCOMPARE(progressBar.enableUiCallCount, 0);
    }

    void testProgress()
    {
        QMainWindow window;
        window.setStatusBar(new QStatusBar(&window));
        arsl::tests::MockProgressBar progressBar;
        progressBar.init(&window);

        QMetaObject::invokeMethod(&progressBar, "start", Q_ARG(int, 100));

        const int currentStep = 25;
        QMetaObject::invokeMethod(&progressBar, "progress", Q_ARG(int, currentStep));

        QCOMPARE(progressBar.getProgressBarPtr()->value(), currentStep);
    }

    void testFinish()
    {
        QMainWindow window;
        window.setStatusBar(new QStatusBar(&window));
        arsl::tests::MockProgressBar progressBar;
        progressBar.init(&window);

        QMetaObject::invokeMethod(&progressBar, "start", Q_ARG(int, 100));
        QVERIFY(progressBar.getProgressBarPtr()->isVisible());

        QMetaObject::invokeMethod(&progressBar, "finish");

        QVERIFY(!progressBar.getProgressBarPtr()->isVisible());
        QCOMPARE(progressBar.disableUiCallCount, 1);
        QCOMPARE(progressBar.enableUiCallCount, 1);
    }
};

QTEST_MAIN(TestProgressBarBase)
#include "progress_bar_tests.moc"



#if 0
#include <QtTest/QtTest>
#include <QObject>
#include <QProgressBar>
#include <QStatusBar>
#include <QMainWindow>
#include <QDebug>
#include <QSignalSpy>
#include <QTimer>
#include "helpers/progress_bar_base.hpp"


namespace arsl::tests
{



class TestableProgressBarBase : public ProgressBarBase
{
    Q_OBJECT

    using Base = ProgressBarBase;

public:
    void inheritedInit(QMainWindow * ptr)
    {
        this->init(ptr);
    }

    auto * inheritedGetProgressBar()
    {
        return this->getProgressBar();
    }

    template<typename T>
    void inheritedRun(std::function<T(void)> job, std::function<void(T&)> handleResult = nullptr)
    {
        this->run<T>(job, handleResult);
    }

    bool uiDisabled = false;
    bool uiEnabled = false;

protected:
    void disableUi() override {
        uiDisabled = true;
        uiEnabled = false;
        qDebug() << "UI Disabled (Mock)";
    }

    void enableUi() override {
        uiEnabled = true;
        uiDisabled = false;
        qDebug() << "UI Enabled (Mock)";
    }
};

} //namespace arsl::tests

class TestProgressBarBase : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Create a dummy main window and initialize the class
        m_mainWindow = new QMainWindow();
        m_mainWindow->setStatusBar(new QStatusBar());
        m_progressBarBase = new arsl::tests::TestableProgressBarBase();
        m_progressBarBase->inheritedInit(m_mainWindow);
    }

    void cleanupTestCase()
    {
        delete m_progressBarBase;
        delete m_mainWindow;
    }

    void testInit()
    {
        // check that the progress bar has been created and configured.
        QVERIFY(m_mainWindow->findChild<QProgressBar*>() != nullptr);
        QCOMPARE(m_progressBarBase->inheritedGetProgressBar()->isVisible(), false);
        QCOMPARE(m_progressBarBase->inheritedGetProgressBar()->maximumWidth(), 100);
    }

    void testRunSimpleJob()
    {
        bool jobExecuted = false;

        // run a task that simply sets a flag
        m_progressBarBase->inheritedRun<bool>([&] {
            // work imitation
            QThread::msleep(100);
            jobExecuted = true;
            return true;
        });

        // since run() is asynchronous, we need to wait for it to complete
        QTRY_VERIFY_WITH_TIMEOUT(jobExecuted, 500);
    }

    void testRunWithResultHandler()
    {
        int resultValue = 0;

        m_progressBarBase->inheritedRun<int>(
            []() {
                QThread::msleep(100);
                return 42; // task result
            },
            [&](int & res) {
                resultValue = res; // UI handler
            }
        );

        // wait until the result is processed in the GUI thread.
        QTRY_COMPARE_WITH_TIMEOUT(resultValue, 42, 500);
    }

    void testRunUiInteraction()
    {
        QCOMPARE(m_progressBarBase->uiDisabled, false);
        QCOMPARE(m_progressBarBase->uiEnabled, false);

        m_progressBarBase->inheritedRun<bool>([&] {
            QThread::msleep(100);
            return true;
        });

        // Проверяем, что UI был отключен при вызове run()
        QVERIFY(m_progressBarBase->uiDisabled);
        QCOMPARE(m_progressBarBase->uiEnabled, false);

        // Ждем завершения и проверки включения UI
        QTRY_VERIFY_WITH_TIMEOUT(m_progressBarBase->uiEnabled, 500);
        QCOMPARE(m_progressBarBase->inheritedGetProgressBar()->isVisible(), false);
    }

    void testRunMultipleTimes()
    {
        int counter = 0;

        auto task = [&]() {
            m_progressBarBase->inheritedRun<int>(
                []() { return 1; },
                [&](int&) { counter++; }
            );
        };

        task();
        QTRY_COMPARE_WITH_TIMEOUT(counter, 1, 500);

        task();
        QTRY_COMPARE_WITH_TIMEOUT(counter, 2, 500);

        QVERIFY(m_progressBarBase->uiEnabled);
    }

private:
    arsl::tests::TestableProgressBarBase* m_progressBarBase;
    QMainWindow* m_mainWindow;
};


class TestProgressBarBase : public QObject
{
    Q_OBJECT

private slots:
    void aaa()
    {
    }
};

QTEST_MAIN(TestProgressBarBase)
#endif

