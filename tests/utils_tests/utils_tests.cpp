#include <QtTest/QtTest>
#include "common/utils.hpp"
#include "common/hana_helpers.hpp"

struct TestAttachment
{
    BOOST_HANA_DEFINE_STRUCT(TestAttachment,
        (quint32, id),
        (quint32, fk_id),
        (QString, description),
        (QByteArray, data)
    );
};

class TestUtils : public QObject
{
    Q_OBJECT

private slots:
    private slots:
    void initTestCase();
    void cleanupTestCase();

    void containerComparator_TestNoChanges();
    void containerComparator_TestInsertOnly();
    void containerComparator_TestUpdateOnly();
    void containerComparator_TestDeleteOnly();
    void containerComparator_TestComplexScenario();

    void compareExceptId_TestEqual();
    void compareExceptId_TestNoEqual();

    void compare_Test();
};

void TestUtils::initTestCase() {}
void TestUtils::cleanupTestCase() {}


void TestUtils::containerComparator_TestNoChanges()
{
    std::vector<TestAttachment> db = {
        {1, 10, "File 1", "data1"},
        {2, 10, "File 2", "data2"}
    };
    std::vector<TestAttachment> ui = db;
    arsl::utils::ContainerComparator comparator(db, ui,
        [](const auto & a) { return a.id; },
        [](const auto & ui, const auto& db) { return ui.description == db.description; }
    );

    QCOMPARE(comparator.toInsert().size(), 0);
    QCOMPARE(comparator.toUpdate().size(), 0);
    QCOMPARE(comparator.toDeleteIds().size(), 0);
}

void TestUtils::containerComparator_TestInsertOnly()
{
    std::vector<TestAttachment> db = {
        {1, 10, "File 1", "data1"}
    };
    std::vector<TestAttachment> ui = {
        {1, 10, "File 1", "data1"},
        {0, 10, "New File 2", "data2"}, //new item
        {0, 10, "New File 3", "data3"}  //new item
    };

    arsl::utils::ContainerComparator comparator(db, ui,
        [](const auto & a) { return a.id; },
        [](const auto & ui, const auto & db) { return ui.description == db.description; }
    );

    QCOMPARE(comparator.toInsert().size(), 2);
    QCOMPARE(comparator.toUpdate().size(), 0);
    QCOMPARE(comparator.toDeleteIds().size(), 0);

    QCOMPARE(comparator.toInsert()[0].description, QString("New File 2"));
    QCOMPARE(comparator.toInsert()[1].description, QString("New File 3"));
}

void TestUtils::containerComparator_TestUpdateOnly()
{
    std::vector<TestAttachment> db = {
        {1, 10, "Old Description", "same_data"}
    };
    std::vector<TestAttachment> ui = {
        {1, 10, "New Description", "same_data"} //changed item
    };

    arsl::utils::ContainerComparator comparator(db, ui,
        [](const auto & a) { return a.id; },
        [](const auto & ui, const auto & db) { return ui.description == db.description; }
    );

    QCOMPARE(comparator.toInsert().size(), 0);
    QCOMPARE(comparator.toUpdate().size(), 1);
    QCOMPARE(comparator.toDeleteIds().size(), 0);

    QCOMPARE(comparator.toUpdate()[0].description, QString("New Description"));
}

void TestUtils::containerComparator_TestDeleteOnly()
{
    std::vector<TestAttachment> db = {
        {1, 10, "File 1", "data1"},
        {2, 10, "File 2", "data2"}
    };
    std::vector<TestAttachment> ui = {
        {2, 10, "File 2", "data2"} //First item was deleted
    };

    arsl::utils::ContainerComparator comparator(db, ui,
        [](const auto & a) { return a.id; },
        [](const auto & ui, const auto & db) { return ui.description == db.description; }
    );

    QCOMPARE(comparator.toInsert().size(), 0);
    QCOMPARE(comparator.toUpdate().size(), 0);

    QCOMPARE(comparator.toDeleteIds().size(), 1);
    QCOMPARE(comparator.toDeleteIds()[0], 1);
}

void TestUtils::containerComparator_TestComplexScenario()
{
    std::vector<TestAttachment> db = {
        {1, 10, "To Delete", "data1"},
        {2, 10, "To Update", "data2"},
        {3, 10, "To Stay",   "data3"}
    };

    std::vector<TestAttachment> ui = {
        {2, 10, "Updated Desc", "data2"}, //Changed (ID 2)
        {3, 10, "To Stay",     "data3"},  //Without changes (ID 3)
        {0, 10, "Inserted",    "data4"}   //New (ID 0)
                                          //Id 1 is absent here
    };

    arsl::utils::ContainerComparator comparator(db, ui,
        [](const auto & a) { return a.id; },
        [](const auto & ui, const auto & db) { return ui.description == db.description; }
    );

    QCOMPARE(comparator.toInsert().size(), 1);
    QCOMPARE(comparator.toUpdate().size(), 1);
    QCOMPARE(comparator.toDeleteIds().size(), 1);

    QCOMPARE(comparator.toInsert()[0].description, QString("Inserted"));
    QCOMPARE(comparator.toUpdate()[0].description, QString("Updated Desc"));
    QCOMPARE(comparator.toDeleteIds()[0], 1u);
}

void TestUtils::compareExceptId_TestEqual()
{
    TestAttachment a{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    TestAttachment b{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(a,b), true);

    TestAttachment c{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    TestAttachment d{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(c,d), true);
}

void TestUtils::compareExceptId_TestNoEqual()
{
    TestAttachment a{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("1234567")};
    TestAttachment b{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(a,b), false);

    TestAttachment c{.id = 1, .fk_id = 2, .description = "My description", .data = QByteArray("123456")};
    TestAttachment d{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(c,d), false);

    TestAttachment e{.id = 1, .fk_id = 3, .description = "Some description", .data = QByteArray("123456")};
    TestAttachment f{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(e,f), false);

    TestAttachment g{.id = 1, .fk_id = 3, .description = "My description", .data = QByteArray("12345678")};
    TestAttachment h{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(g,h), false);
}

void TestUtils::compare_Test()
{
    TestAttachment a{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    TestAttachment b{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compare(a,b), true);

    TestAttachment c{.id = 2, .fk_id = 2, .description = "abracadabra", .data = QByteArray("123456")};
    TestAttachment d{.id = 2, .fk_id = 2, .description = "abracadabra", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(c,d), true);

    TestAttachment e{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("1234567")};
    TestAttachment f{.id = 1, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(e,f), false);

    TestAttachment g{.id = 2, .fk_id = 2, .description = "My description", .data = QByteArray("123456")};
    TestAttachment h{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(g,h), false);

    TestAttachment i{.id = 2, .fk_id = 3, .description = "Some description", .data = QByteArray("123456")};
    TestAttachment j{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(i,j), false);

    TestAttachment k{.id = 2, .fk_id = 3, .description = "My description", .data = QByteArray("12345678")};
    TestAttachment l{.id = 2, .fk_id = 2, .description = "Some description", .data = QByteArray("123456")};
    QCOMPARE(arsl::utils::compareExceptId(k,l), false);
}

QTEST_MAIN(TestUtils)
#include "utils_tests.moc"