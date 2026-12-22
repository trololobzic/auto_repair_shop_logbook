#include <QApplication>
#include <QLoggingCategory>
#include <QLocale>
#include <QTranslator>
#include <QTimer>

#include <boost/range/irange.hpp>

#include "mainwindow/mainwindow.hpp"
#include "common/qt_helpers.hpp"
#include "properties/properties.hpp"
#include "widgets/splash_screen.hpp"

int main(int argc, char * argv[])
{
    //disable X11 warnings like:
    //"qt.qpa.xcb: QXcbConnection: XCB error: 3 (BadWindow), sequence: 1253, resource id: 13722447, major code: 40 (TranslateCoords), minor code: 0"
    QLoggingCategory::setFilterRules(R"(qt.qpa.xcb.debug=false
                                        qt.qpa.xcb.warning=false)");

    //use such names with such namespaces as in signals
    qRegisterMetaType<arsl::utils::BoolWithDescription>("utils::BoolWithDescription");
    qRegisterMetaType<arsl::DatabaseInfo>("DatabaseInfo");
    qRegisterMetaType<arsl::Id>("Id");
    qRegisterMetaType<arsl::ChoiceItem>("ChoiceItem");
    qRegisterMetaType<arsl::OwnerAttachments>("OwnerAttachments");
    qRegisterMetaType<arsl::VehicleAttachments>("VehicleAttachments");
    qRegisterMetaType<arsl::RepairAttachments>("RepairAttachments");
    qRegisterMetaType<arsl::ViewContentPtr>("ViewContentPtr");
    qRegisterMetaType<arsl::RegCardWrapperPtr>("RegCardWrapperPtr");
    qRegisterMetaType<arsl::RegCardEditReq>("RegCardEditReq");
    qRegisterMetaType<arsl::RegCardDeleteReq>("RegCardDeleteReq");

    QApplication a(argc, argv);

    arsl::Properties properties("arsl.ini");
    arsl::Config config("arsl.ini");

    QTranslator uiTranslator, appTranslator;
    arsl::Language::switchLanguage(&uiTranslator, &appTranslator, config.lang);

    arsl::MainWindow w(config, properties, &uiTranslator, &appTranslator);

    if (config.splash_screen)
    {
        auto * splash = new arsl::SplashScreen(QPixmap(":/images/splash.jpg"), QPixmap(":/icons/main.png"));
        splash->setAttribute(Qt::WA_DeleteOnClose);
        splash->show();
        splash->setStatusMessage("Starting app...");

        auto * anim = new QVariantAnimation(splash);
        anim->setDuration(3000);
        anim->setStartValue(0);
        anim->setEndValue(100);

        QObject::connect(anim, &QVariantAnimation::valueChanged, splash, [splash](const QVariant & value){
            splash->progress(value.toInt());
        });

        QObject::connect(anim, &QVariantAnimation::finished, &w, [&w, splash]{
            w.show();
            splash->finishScreen(&w);
        });

        anim->start();
    }
    else
    {
        w.show();
    }

    return a.exec();
}
