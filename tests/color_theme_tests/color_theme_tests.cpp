#include <QtTest/QtTest>
#include <QObject>
#include <QApplication>
#include <QStyle>
#include <QPalette>
#include <QColor>
#include <iostream>
#include "common/qt_helpers.hpp"

class ColorThemeTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_themeBase = new arsl::ColorTheme();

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
        m_themeBase->set(arsl::ColorTheme::ColorThemes::Dark);

        const QPalette& palette = qApp->palette();

        QCOMPARE(palette.color(QPalette::Window), QColor(53, 53, 53));
        QCOMPARE(palette.color(QPalette::WindowText), Qt::white);
        QCOMPARE(palette.color(QPalette::Base), QColor(25, 25, 25));
        QCOMPARE(palette.color(QPalette::Text), Qt::white);
        QVERIFY(qApp->style()->objectName().contains("fusion", Qt::CaseInsensitive));
    }

    void lightThemeTest()
    {
        m_themeBase->set(arsl::ColorTheme::ColorThemes::Light);

        const QPalette& palette = qApp->palette();

        QCOMPARE(palette.color(QPalette::Window), Qt::white);
        QCOMPARE(palette.color(QPalette::WindowText), Qt::black);
        QCOMPARE(palette.color(QPalette::Base), Qt::white);
        QCOMPARE(palette.color(QPalette::Text), Qt::black);
    }

    void systemThemeTest()
    {
        m_themeBase->set(arsl::ColorTheme::ColorThemes::Dark);
        QCOMPARE(qApp->palette().color(QPalette::Window), QColor(53, 53, 53));

        m_themeBase->set(arsl::ColorTheme::ColorThemes::System);

        const QPalette& currentPalette = qApp->palette();
        QVERIFY(currentPalette.color(QPalette::Window) != QColor(53, 53, 53));
    }

private:
    arsl::ColorTheme* m_themeBase;
};

QTEST_MAIN(ColorThemeTests)
#include "color_theme_tests.moc"