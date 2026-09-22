#include <QApplication>
#include <QLoggingCategory>
#include <QLocale>
#include <QTranslator>
//#include <QDebug>

#include <QTimer>

#include "mainwindow.hpp"
#include "properties.hpp"
//#include "helpers/modals.hpp"
#include "db/manager_base.hpp"
#include "wizard.hpp"



int main(int argc, char *argv[])
{
    //disable X11 warnings like:
    //"qt.qpa.xcb: QXcbConnection: XCB error: 3 (BadWindow), sequence: 1253, resource id: 13722447, major code: 40 (TranslateCoords), minor code: 0"
    QLoggingCategory::setFilterRules(R"(qt.qpa.xcb.debug=false
                                        qt.qpa.xcb.warning=false)");

    //use such names with such namespaces as in signals
    qRegisterMetaType<arsl::utils::BoolWithDescription>("utils::BoolWithDescription");
    qRegisterMetaType<arsl::ChoiceItem>("ChoiceItem");
    qRegisterMetaType<arsl::OwnerAttachments>("OwnerAttachments");
    qRegisterMetaType<arsl::VehicleAttachments>("VehicleAttachments");
    qRegisterMetaType<arsl::RepairAttachments>("RepairAttachments");
    qRegisterMetaType<arsl::ViewContentPtr>("ViewContentPtr");
    qRegisterMetaType<arsl::OwnerRegCard>("OwnerRegCard");
    qRegisterMetaType<arsl::VehicleRegCard>("VehicleRegCard");
    qRegisterMetaType<arsl::RepairRegCard>("RepairRegCard");
    qRegisterMetaType<arsl::VehicleBrand>("VehicleBrand");
    qRegisterMetaType<arsl::UniversalRegCard>("UniversalRegCard");

    QApplication a(argc, argv);

    arsl::Properties properties("arsl.ini");
    arsl::Config config("arsl.ini");

/*
    arsl::Database db("test_db.db");
    db.open("test_db.db");
    if (auto res = db.createNew(); !res)
    {
        qDebug() << res.description();
    }
   return 0;
*/

    //QTranslator translator;
    //const QStringList uiLanguages = QLocale::system().uiLanguages();
    //for (const QString &locale : uiLanguages) {
    //    const QString baseName = "repairs_accounting_" + QLocale(locale).name();
    //    if (translator.load(":/i18n/" + baseName)) {
    //        a.installTranslator(&translator);
    //        break;
    //    }
    //}

    QTranslator t;
    t.load(":/repairs_accounting_ru_RU.qm");
    qApp->installTranslator(&t);

    arsl::MainWindow w(config, properties);

    //arsl::Database::findDatabaseFile();

    #if 0
    QPixmap pixmap(":/images/logo.jpg");
    arsl::SplashScreen splash(pixmap);
    splash.setAutoFillBackground(true);
    splash.show();
    splash.showMessage(QObject::tr("Start application"), Qt::AlignLeft | Qt::AlignBottom, Qt::green);
    QTimer::singleShot(3000, [&] {
        splash.close();
        w.show();
    });
    #else
    w.show();
    //arsl::FirstTimeWizard wizard(config);
    //wizard.show();


    #endif

    return a.exec();
}
