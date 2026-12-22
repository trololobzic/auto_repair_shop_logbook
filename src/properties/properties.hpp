#pragma once
#include <QMetaType>
#include "base.hpp"
#include "common/qt_helpers.hpp"

namespace arsl
{

struct Config : public PropertiesBase<Config>
{
    using Base = PropertiesBase<Config>;

    BOOST_HANA_DEFINE_STRUCT(Config
        ,(QString,                  dbPath    )
        ,(Language::Languages,      lang      )
        ,(ColorTheme::ColorThemes,  colorTheme)
        ,(bool,                  splash_screen)
    );

    Config(const QString & fileName):
        Base(fileName, "Config"),
        dbPath("arsl.db"),
        lang(Language::Languages::en),
        colorTheme(ColorTheme::ColorThemes::System),
        splash_screen(true)
    {
        load();
    }

    ~Config()
    {
        save();
    }
};

struct Properties : public PropertiesBase<Properties>
{
    using Base = PropertiesBase<Properties>;

    BOOST_HANA_DEFINE_STRUCT(Properties
        ,(QRect,       mainWindowGeometry)
        ,(QRect,       ownerRegCardGeometry)
        ,(QRect,       vehicleRegCardGeometry)
        ,(QRect,       repairRegCardGeometry)
        ,(QRect,       brandRegCardGeometry)
        ,(QPoint,      searchDialogPosition)
        ,(QPoint,      filterDialogPosition)
        ,(QStringList, lastSearches)
    );

    Properties(const QString & fileName) :
        Base(fileName, "Properties")
    {
        load();
    }

    ~Properties()
    {
        save();
    }
};

}
