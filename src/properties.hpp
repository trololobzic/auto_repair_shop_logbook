#pragma once
#include <QMetaType>
#include "base/properties_base.hpp"

namespace arsl
{

struct Config : public PropertiesBase<Config>
{
    using Base = PropertiesBase<Config>;

    enum class ColorTheme
    {
        System,
        Light,
        Dark
    };

    BOOST_HANA_DEFINE_STRUCT(Config
        ,(QString,     dbPath   )
        ,(QString,     lang     )
        ,(ColorTheme,  colorTheme)
    );

    Config(const QString & fileName):
        Base(fileName, "Config"),
        lang("en_EN"),
        colorTheme(ColorTheme::System)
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

Q_DECLARE_METATYPE(arsl::Config::ColorTheme);
