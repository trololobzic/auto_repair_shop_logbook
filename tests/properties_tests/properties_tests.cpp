#include <QTest>
#include <QTemporaryFile>
#include <QString>
#include "properties/base.hpp"

namespace arsl::tests
{

enum class TestEnum
{
    TestValue1,
    TestValue2,
    TestValue3,
    TestValue4,
};

struct TmpFileHelper : public QTemporaryFile
{
    using QIODevice::OpenModeFlag;

    TmpFileHelper()
    {
        QVERIFY2(open(ReadWrite | Text | Unbuffered), "Can not create temporary file");
    }
};

template<typename T>
struct OnceValueConfig : public TmpFileHelper,
                         public PropertiesBase<OnceValueConfig<T>>
{
    using Base = PropertiesBase<OnceValueConfig<T>>;

    OnceValueConfig(T value) :
        Base(TmpFileHelper::fileName(), QUuid::createUuid().toString()),
        m_value(value)
    {
        Base::save();
        TmpFileHelper::flush();
    }

    ~OnceValueConfig()
    {
        const auto tmp_value = m_value;
        m_value = T{};
        Base::load();
        QCOMPARE(m_value, tmp_value);
    }

    BOOST_HANA_DEFINE_STRUCT(OnceValueConfig, (T, m_value));
};

struct TestConfig : public PropertiesBase<TestConfig>
{
    using Base = PropertiesBase<TestConfig>;
    using Base::Base;

    enum class TestEnum
    {
        TestValue1,
        TestValue2,
        TestValue3
    };

    BOOST_HANA_DEFINE_STRUCT(TestConfig
        ,(int,          int1Value)
        ,(int,          int2Value)
        ,(QString,      string1Value)
        ,(QString,      string2Value)
        ,(TestEnum,     enum1Value)
        ,(TestEnum,     enum2Value)
        ,(QStringList,  stringList1Value)
        ,(QStringList,  stringList2Value)
        ,(QVector<int>, vector1Value)
        ,(QVector<int>, vector2Value)
        ,(QPoint,       point1Value)
        ,(QPoint,       point2Value)
        ,(QRect,        rect1Value)
        ,(QRect,        rect2Value)
    );

    ~TestConfig() override
    {
        save();
    }
};

} //namespace arsl::tests

Q_DECLARE_METATYPE(arsl::tests::TestEnum);
Q_DECLARE_METATYPE(arsl::tests::TestConfig::TestEnum);
Q_DECLARE_METATYPE(QVector<int>);

class PropertiesTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        qRegisterMetaTypeStreamOperators<QVector<int>>("QVector<int>");
    }

    void onceValueConfigTestCase()
    {
        { arsl::tests::OnceValueConfig testCase(0); }
        { arsl::tests::OnceValueConfig testCase(10); }
        { arsl::tests::OnceValueConfig testCase(90); }
        { arsl::tests::OnceValueConfig testCase(999); }

        { arsl::tests::OnceValueConfig testCase(QString("")); }
        { arsl::tests::OnceValueConfig testCase(QString("abc")); }
        { arsl::tests::OnceValueConfig testCase(QString("123")); }
        { arsl::tests::OnceValueConfig testCase(QString("abracadabra")); }

        { arsl::tests::OnceValueConfig testCase(QStringList{""}); }
        { arsl::tests::OnceValueConfig testCase(QStringList{"abc", "def", "ghi"}); }
        { arsl::tests::OnceValueConfig testCase(QStringList{"123", "", "567"}); }
        { arsl::tests::OnceValueConfig testCase(QStringList{"abracadabra", "1", ""}); }

        { arsl::tests::OnceValueConfig testCase(QVector<int>{}); }
        { arsl::tests::OnceValueConfig testCase(QVector<int>{0, 1, 2, 3}); }
        { arsl::tests::OnceValueConfig testCase(QVector<int>{100, 200}); }
        { arsl::tests::OnceValueConfig testCase(QVector<int>{1000}); }

        { arsl::tests::OnceValueConfig testCase(QPoint(0, 0)); }
        { arsl::tests::OnceValueConfig testCase(QPoint(50, 60)); }
        { arsl::tests::OnceValueConfig testCase(QPoint(23, 48)); }
        { arsl::tests::OnceValueConfig testCase(QPoint(999, 999)); }

        { arsl::tests::OnceValueConfig testCase(QRect(0, 0, 0, 0)); }
        { arsl::tests::OnceValueConfig testCase(QRect(10, 20, 30, 40)); }
        { arsl::tests::OnceValueConfig testCase(QRect(50, 60, 70, 80)); }
        { arsl::tests::OnceValueConfig testCase(QRect(90, 100, 110, 120)); }

        { arsl::tests::OnceValueConfig testCase(arsl::tests::TestEnum::TestValue1); }
        { arsl::tests::OnceValueConfig testCase(arsl::tests::TestEnum::TestValue2); }
        { arsl::tests::OnceValueConfig testCase(arsl::tests::TestEnum::TestValue3); }
        { arsl::tests::OnceValueConfig testCase(arsl::tests::TestEnum::TestValue4); }
    }

    void multipleValuesConfigTestCase()
    {
        QString fileName;

        {
            QTemporaryFile tmp;
            QVERIFY2(tmp.open(), "Can not create temporary file");
            fileName = tmp.fileName();
            tmp.close();
        }

        const auto sectionName = QUuid::createUuid().toString(QUuid::WithoutBraces);
        {
            arsl::tests::TestConfig testConfigWriter(fileName, sectionName);

            testConfigWriter.int1Value = 999;
            testConfigWriter.int2Value = 10000;
            testConfigWriter.string1Value = "abracadabra123";
            testConfigWriter.string2Value = "456abracadabra";
            testConfigWriter.enum1Value = arsl::tests::TestConfig::TestEnum::TestValue2;
            testConfigWriter.enum2Value = arsl::tests::TestConfig::TestEnum::TestValue3;
            testConfigWriter.stringList1Value = QStringList{"abracadabra", "1", ""};
            testConfigWriter.stringList2Value = QStringList{"abc", "def", "ghi"};
            testConfigWriter.point1Value = QPoint(15, 999);
            testConfigWriter.point2Value = QPoint(0, 0);
            testConfigWriter.rect1Value = QRect(0, 10, 20, 30);
            testConfigWriter.rect2Value = QRect(90, 100, 110, 120);
        }

        {
            QFile f(fileName);
            f.open(QIODevice::ReadOnly);
            qDebug() << "INI CONTENT:\n" << f.readAll();
        }

        {
            arsl::tests::TestConfig testConfigReaded(fileName, sectionName);
            testConfigReaded.load();

            QCOMPARE(testConfigReaded.int1Value, 999);
            QCOMPARE(testConfigReaded.int2Value, 10000);
            QCOMPARE(testConfigReaded.string1Value, "abracadabra123");
            QCOMPARE(testConfigReaded.string2Value, "456abracadabra");
            QCOMPARE(testConfigReaded.enum1Value, arsl::tests::TestConfig::TestEnum::TestValue2);
            QCOMPARE(testConfigReaded.enum2Value, arsl::tests::TestConfig::TestEnum::TestValue3);
            QCOMPARE(testConfigReaded.stringList1Value, QStringList({"abracadabra", "1", ""}));
            QCOMPARE(testConfigReaded.stringList2Value, QStringList({"abc", "def", "ghi"}));
            QCOMPARE(testConfigReaded.point1Value, QPoint(15, 999));
            QCOMPARE(testConfigReaded.point2Value, QPoint(0, 0));
            QCOMPARE(testConfigReaded.rect1Value, QRect(0, 10, 20, 30));
            QCOMPARE(testConfigReaded.rect2Value, QRect(90, 100, 110, 120));
        }
    }
};

QTEST_APPLESS_MAIN(PropertiesTest)
#include "properties_tests.moc"