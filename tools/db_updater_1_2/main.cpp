#include "db_updater_dialog.hpp"

#include <QApplication>

int main(int argc, char *argv[])
{
    //disable X11 warnings like:
    //"qt.qpa.xcb: QXcbConnection: XCB error: 3 (BadWindow), sequence: 1253, resource id: 13722447, major code: 40 (TranslateCoords), minor code: 0"
    QLoggingCategory::setFilterRules(R"(qt.qpa.xcb.debug=false
                                        qt.qpa.xcb.warning=false)");

    QApplication a(argc, argv);
    arsl_db_updater_1_2::DbUpdaterDialog w;
    w.show();
    return a.exec();
}
