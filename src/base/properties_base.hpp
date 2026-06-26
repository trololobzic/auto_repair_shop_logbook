#pragma once
//#include <string>
#include <QSize>
#include <QPoint>
#include <QRect>
#include <QSettings>
#include <boost/hana.hpp>

//#include <iostream>
//namespace hana = boost::hana;

namespace arsl
{

template<class TDerived>
class PropertiesBase
{
    QSettings m_settings;
    const QString m_section;

public:
    PropertiesBase(const QString & fileName, QString section) :
        m_settings(fileName, QSettings::IniFormat),
        m_section(std::move(section))
    {}

    virtual ~PropertiesBase() = default;

    void load()
    {
        boost::hana::for_each(boost::hana::accessors<TDerived>(),
            [&](const auto & a){ loadValue(m_section, boost::hana::to<const char*>(boost::hana::first(a)), boost::hana::second(a)(*derivedPtr()), boost::hana::second(a)(*derivedPtr())); });
    }

    void save()
    {
        boost::hana::for_each(boost::hana::accessors<TDerived>(),
            [&](const auto & a){ saveValue(m_section, boost::hana::to<const char*>(boost::hana::first(a)), boost::hana::second(a)(*derivedPtr())); });

        m_settings.sync();
    }

protected:
    template<class T>
    void saveValue(const QString & section, const QString & name, const T & value)
    {
       /* if constexpr (std::is_same_v<T, std::string>)
        {
            m_settings.setValue(makeFullName(section, name), QString::fromStdString(value));
        }
        else */
        if constexpr (std::is_enum_v<T>)
        {
            m_settings.setValue(makeFullName(section, name), QVariant(static_cast<std::underlying_type_t<T>>(value)));
        }
        else
        {
            m_settings.setValue(makeFullName(section, name), QVariant::fromValue(value));
        }
    }

    template<class T>
    void loadValue(const QString & section, const QString & name, T & value, const T & defaultValue)
    {
        const auto variant = m_settings.value(makeFullName(section, name), QVariant::fromValue(defaultValue));
        value =  variant.template value<T>();
    }

private:
    QString makeFullName(const QString & section, const QString & name)
    {
        return section + (section.isEmpty() ? QString() : QString("/")) + name;
    }

    TDerived * derivedPtr()
    {
        return dynamic_cast<TDerived*>(this);
    }
};

}