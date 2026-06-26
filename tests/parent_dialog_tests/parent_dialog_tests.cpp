#include <QTest>
#include <QtTestGui>
#include <QDialog>
#include <QKeyEvent>
#include "helpers/parent_dialog_base.hpp"

namespace arsl::tests
{

struct TestParentDialog;
struct TestInheritedDialog : public QDialog
{
    TestInheritedDialog(TestParentDialog * parent) :
        QDialog(reinterpret_cast<QWidget*>(parent))
    {
        instancesCounter++;
    }

    ~TestInheritedDialog()
    {
        instancesCounter--;
    }

    static int getInstancesCounter()
    {
        return instancesCounter;
    }

private:
    static inline int instancesCounter = 0;
};

struct TestParentDialog : public ParentDialogBase, public QDialog
{
    bool openInheritedDialogOnce()
    {
        return this->openDialogOnce(this, m_dlgPtr);
    }

    void closeInheritedDialog()
    {
        QTest::keyEvent(QTest::Click, m_dlgPtr, Qt::Key::Key_Escape);
    }

private:
    TestInheritedDialog * m_dlgPtr = nullptr;
};

} //namespace arsl::tests


class ParentDialogTest : public QObject
{
    Q_OBJECT

private slots:
    void onceInheritedDialogTestCase()
    {
        arsl::tests::TestParentDialog dlg;

        QCOMPARE(arsl::tests::TestInheritedDialog::getInstancesCounter(), 0);
        QCOMPARE(dlg.openInheritedDialogOnce(), true);
        QCOMPARE(arsl::tests::TestInheritedDialog::getInstancesCounter(), 1);

        QCOMPARE(dlg.openInheritedDialogOnce(), false);
        QCOMPARE(arsl::tests::TestInheritedDialog::getInstancesCounter(), 1);

        QCOMPARE(dlg.openInheritedDialogOnce(), false);
        QCOMPARE(arsl::tests::TestInheritedDialog::getInstancesCounter(), 1);

        dlg.closeInheritedDialog();
        QTest::qWait(100);
        QCOMPARE(arsl::tests::TestInheritedDialog::getInstancesCounter(), 0);
    }
};

QTEST_MAIN(ParentDialogTest)
#include "parent_dialog_tests.moc"