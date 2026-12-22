#include <QTest>
#include <QMainWindow>
#include <QStatusBar>
#include <QSignalSpy>
#include "widgets/progress_bar.hpp"


class TestProgressBar;
namespace arsl::tests
{

class MockMainWindow : public QWidget {
    Q_OBJECT
    QStatusBar * m_statusBar;

public:
    MockMainWindow() { m_statusBar = new QStatusBar(); }
    ~MockMainWindow() { delete m_statusBar; }
    QStatusBar* statusBar() const { return m_statusBar; }
};

class ProgressBarDerived : public ProgressBar
{
    Q_OBJECT
public:
    template<class TMainWindow>
    explicit ProgressBarDerived(TMainWindow * windowPtr) : ProgressBar(windowPtr) {}

    void callStart(int totalSteps) { start(totalSteps); }
    void callProgress(int currentStep) { progress(currentStep); }
    void callFinish() { finish(); }
};

}

class TestProgressBar : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_window = new arsl::tests::MockMainWindow();
        m_bar = new arsl::tests::ProgressBarDerived(m_window);
    }

    void cleanup()
    {
        delete m_bar;
        delete m_window;
    }

    void testConstructorInitialization()
    {
        const QProgressBar * internalBar = m_bar->getProgressBarPtr();

        QVERIFY(internalBar != nullptr);
        QCOMPARE(internalBar->parent(), m_window->statusBar());
        QCOMPARE(internalBar->isTextVisible(), false);
        QCOMPARE(internalBar->isHidden(), true);
        QCOMPARE(internalBar->maximumWidth(), 100);

        QList<QObject*> children = m_window->statusBar()->children();
        QVERIFY(children.contains(const_cast<QProgressBar*>(internalBar)));
    }

    void testStartBehavior()
    {
        QSignalSpy spyDisable(m_bar, &arsl::tests::ProgressBarDerived::disableUi);
        const QProgressBar * internalBar = m_bar->getProgressBarPtr();

        m_bar->callStart(50);

        QCOMPARE(internalBar->isHidden(), false);
        QCOMPARE(internalBar->value(), 0);
        QCOMPARE(internalBar->maximum(), 50);
        QCOMPARE(spyDisable.count(), 1);
    }

    void testProgressUpdate()
    {
        const QProgressBar * internalBar = m_bar->getProgressBarPtr();
        m_bar->callStart(100);

        m_bar->callProgress(45);
        QCOMPARE(internalBar->value(), 45);

        m_bar->callProgress(100);
        QCOMPARE(internalBar->value(), 100);
    }

    void testFinishBehavior()
    {
        QSignalSpy spyEnable(m_bar, &arsl::tests::ProgressBarDerived::enableUi);
        const QProgressBar * internalBar = m_bar->getProgressBarPtr();

        m_bar->callStart(10);
        m_bar->callFinish();

        QCOMPARE(internalBar->isHidden(), true);
        QCOMPARE(spyEnable.count(), 1);
    }

private:
    arsl::tests::MockMainWindow * m_window = nullptr;
    arsl::tests::ProgressBarDerived * m_bar = nullptr;
};

QTEST_MAIN(TestProgressBar)
#include "progress_bar_tests.moc"
