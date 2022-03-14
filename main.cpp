#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
	QApplication a(argc, argv);
	MainWindow mainWindow;
	//if ( !mainWindow.db.open() )
	//{
	//	return -1;
	//}

	//if ( !mainWindow.db.createTblCarTypes() )
	//{
	//	return -1;
	//}
	mainWindow.show();
	return a.exec();
}
