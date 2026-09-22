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


/*
#pragma once
#include <string>
#include <QSize>
#include <QPoint>
#include <QRect>
#include <QSettings>
#include <boost/hana.hpp>

namespace hana = boost::hana;

namespace arsl
{

class PropertiesBase
{
    QSettings m_settings = QSettings("arsl.ini", QSettings::IniFormat);

public:
    PropertiesBase()
    {
    };

protected:
    template<class T>
    void save(const QString & section, const QString & name, const T & value)
    {
        if constexpr (std::is_same_v<T, std::string>)
        {
            m_settings.setValue(makeFullName(section, name), QString::fromStdString(value));
        }
        else
        {
            m_settings.setValue(makeFullName(section, name), value);
        }
    }

    template<class T>
    void load(const QString & section, const QString & name, T & value, const T & defaultValue)
    {
        const auto variant = m_settings.value(makeFullName(section, name), QVariant(defaultValue));

        if constexpr      (std::is_convertible_v<T, std::string>) { value = variant.toString().toStdString(); }
        else if constexpr (std::is_same_v<T, QString>)            { value = variant.toString();               }
        else if constexpr (std::is_same_v<T, QStringList>)        { value = variant.toStringList();           }
        else if constexpr (std::is_same_v<T, bool>)               { value = variant.toBool();                 }
        else if constexpr (std::is_floating_point_v<T>)           { value = variant.toFloat();                }
        else if constexpr (std::is_unsigned_v<T>)                 { value = variant.toUInt();                 }
        else if constexpr (std::is_integral_v<T>)                 { value = variant.toInt();                  }
        else if constexpr (std::is_enum_v<T>)                     { value = static_cast<T>(variant.toInt());  }
        else if constexpr (std::is_same_v<T, QSize>)              { value = variant.toSize();                 }
        else if constexpr (std::is_same_v<T, QPoint>)             { value = variant.toPoint();                }
        else if constexpr (std::is_same_v<T, QRect>)              { value = variant.toRect();                 }
        else                                                      { compile_error();                          }
    }

private:
    template<bool flag = false>
    static void compile_error()
    {
        static_assert(flag, "no case for the type" );
    }

    QString makeFullName(const QString & section, const QString & name)
    {
        return section + (section.isEmpty() ? QString() : QString("/")) + name;
    }
};

template<class TBase>
struct Config : public TBase
{
    enum ColorTheme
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

    Config():
        lang("en_EN"),
        colorTheme(ColorTheme::System)
    {
        hana::for_each(hana::accessors<Config>(),
            [&](const auto & a){ TBase::load(m_section, hana::to<const char*>(hana::first(a)), hana::second(a)(*this), hana::second(a)(*this)); });
    }

    ~Config()
    {
        hana::for_each(hana::accessors<Config>(),
            [&](const auto & a){ TBase::save(m_section, hana::to<const char*>(hana::first(a)), hana::second(a)(*this)); });
    }

private:
    constexpr static auto m_section = "Config";
};

template<class TBase>
struct Details : public TBase
{
    BOOST_HANA_DEFINE_STRUCT(Details
        ,(QRect,       mainWindowGeometry)
        ,(QPoint,      searchDialogPosition)
        ,(QStringList, lastSearches)
    );

    Details()
    {
        hana::for_each(hana::accessors<Details>(),
            [&](const auto & a){ TBase::load(m_section, hana::to<const char*>(hana::first(a)), hana::second(a)(*this), hana::second(a)(*this)); });
    }

    ~Details()
    {
        hana::for_each(hana::accessors<Details>(),
            [&](const auto & a){ TBase::save(m_section, hana::to<const char*>(hana::first(a)), hana::second(a)(*this)); });
    }

private:
    constexpr static auto m_section = "Details";
};

}
*/