#include <QtTest/QtTest>
#include <QObject>
#include <QApplication>
#include <QStyle>
#include <QPalette>
#include <QColor>
#include <iostream>
#include "helpers/color_theme_base.hpp"

class ColorThemeTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_themeBase = new arsl::ColorThemeBase();

        QVERIFY(qApp != nullptr);
        qApp->setStyle(QStyleFactory::create("Fusion"));
    }

    void cleanupTestCase()
    {
        delete m_themeBase;
    }

    void initTest()
    {
        QVERIFY(qApp->palette().color(QPalette::Window).isValid());
    }

    void darkThemeTest()
    {
        m_themeBase->setDark();

        const QPalette& palette = qApp->palette();

        QCOMPARE(palette.color(QPalette::Window), QColor(53, 53, 53));
        QCOMPARE(palette.color(QPalette::WindowText), Qt::white);
        QCOMPARE(palette.color(QPalette::Base), QColor(25, 25, 25));
        QCOMPARE(palette.color(QPalette::Text), Qt::white);
        QVERIFY(qApp->style()->objectName().contains("fusion", Qt::CaseInsensitive));
    }

    void lightThemeTest()
    {
        m_themeBase->setLight();

        const QPalette& palette = qApp->palette();

        QCOMPARE(palette.color(QPalette::Window), Qt::white);
        QCOMPARE(palette.color(QPalette::WindowText), Qt::black);
        QCOMPARE(palette.color(QPalette::Base), Qt::white);
        QCOMPARE(palette.color(QPalette::Text), Qt::black);
    }

    void systemThemeTest()
    {
        m_themeBase->setDark();
        QCOMPARE(qApp->palette().color(QPalette::Window), QColor(53, 53, 53));

        m_themeBase->setSystem();

        const QPalette& currentPalette = qApp->palette();
        QVERIFY(currentPalette.color(QPalette::Window) != QColor(53, 53, 53));
    }

private:
    arsl::ColorThemeBase* m_themeBase;
};

QTEST_MAIN(ColorThemeTests)
#include "color_theme_tests.moc"