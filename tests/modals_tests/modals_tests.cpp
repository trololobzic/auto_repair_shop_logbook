#include <QtTest/QtTest>
#include <QObject>
#include <QApplication>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QTimer>
#include <QDebug>
#include <thread>
#include <atomic>
#include "widgets/modals.hpp"

class TestModals : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(qApp != nullptr);
    }

    void testSimpleMessageBox()
    {
        closeMessageBoxSoon();
        arsl::Modals::critical("Test Title C", "Test Text C");

        closeMessageBoxSoon();
        arsl::Modals::information("Test Title I", "Test Text I");

        closeMessageBoxSoon();
        arsl::Modals::warning("Test Title W", "Test Text W");
    }

    void testQuestionYesNo()
    {
        QTimer::singleShot(100, []{
            // find active QMessageBox and press Enter
            QWidget *topLevelWidget = QApplication::topLevelWidgets().last();
            if (QMessageBox* msgBox = qobject_cast<QMessageBox*>(topLevelWidget))
            {
                QTest::keyClick(msgBox, Qt::Key_Enter);
            }
        });

        const auto result = arsl::Modals::question<arsl::Modals::AnswerOptions::Yes, arsl::Modals::AnswerOptions::No>(
            "Question Title", "Question Text");

        QCOMPARE(result, arsl::Modals::AnswerOptions::Yes);
    }

    void testQuestionOkCancel()
    {
        QTimer::singleShot(100, []{
            QWidget *topLevelWidget = QApplication::topLevelWidgets().last();
            if (QMessageBox* msgBox = qobject_cast<QMessageBox*>(topLevelWidget))
            {
                // find button Cancel in buttonsTextMap by index
                QPushButton* cancelButton = msgBox->findChild<QPushButton*>("qt_msgbox_button_2");

                if (!cancelButton)
                {
                    // if button was not been found, try to find by text "Cancel"
                    QList<QPushButton*> buttons = msgBox->findChildren<QPushButton*>();
                    for (QPushButton * btn : buttons)
                    {
                        if (btn->text() == "Cancel")
                        {
                            cancelButton = btn;
                            break;
                        }
                    }
                }

                QVERIFY(cancelButton != nullptr);
                QTest::mouseClick(cancelButton, Qt::LeftButton);
            }
        });

        const auto result = arsl::Modals::question<arsl::Modals::AnswerOptions::Ok, arsl::Modals::AnswerOptions::Cancel>(
            "Question Title 2", "Question Text 2");

        QCOMPARE(result, arsl::Modals::AnswerOptions::Cancel);
    }

    void testProgressDialog()
    {
        bool jobRan = false;
        const auto lopLevelWidgets = QApplication::topLevelWidgets().count();

        arsl::Modals::progress(
            "Progress Title",
            "Progress Text",
            [&]{
                QThread::msleep(200);
                jobRan = true;
            }
        );

        QTRY_VERIFY_WITH_TIMEOUT(jobRan, 500);
        QCOMPARE(QApplication::topLevelWidgets().count(), lopLevelWidgets);
    }

    //TODO: add radioMessageBox test

private:
    void closeMessageBoxSoon(int ms = 100)
    {
        QTimer::singleShot(ms, this, [](){
            QWidget *topLevelWidget = QApplication::topLevelWidgets().last();
            if (QMessageBox* msgBox = qobject_cast<QMessageBox*>(topLevelWidget))
            {
                qDebug() << "Auto-closing MessageBox:" << msgBox->windowTitle();

                msgBox->accept();
            }
        });
    }
};

QTEST_MAIN(TestModals)
#include "modals_tests.moc"
