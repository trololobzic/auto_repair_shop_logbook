#pragma once
#include <QPalette>
#include <QStyleFactory>
#include <QApplication>
#include <QColor>
#include <mutex>

namespace arsl
{

class ColorThemeBase
{
public:
    ColorThemeBase()
    {
        std::call_once(m_initPaletteFlag, []{ m_palette = QPalette(); });
        setSystem();
    }

    virtual ~ColorThemeBase() = default;

    void setDark() const
    {
        qApp->setStyle(QStyleFactory::create("Fusion"));
        QPalette palette;
        palette.setColor(QPalette::Window, QColor(53, 53, 53));
        palette.setColor(QPalette::WindowText, Qt::white);
        palette.setColor(QPalette::Base, QColor(25, 25, 25));
        palette.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
        palette.setColor(QPalette::ToolTipBase, Qt::white);
        palette.setColor(QPalette::ToolTipText, Qt::white);
        palette.setColor(QPalette::Text, Qt::white);
        palette.setColor(QPalette::Button, QColor(53, 53, 53));
        palette.setColor(QPalette::ButtonText, Qt::white);
        palette.setColor(QPalette::BrightText, Qt::red);
        palette.setColor(QPalette::Link, QColor(42, 130, 218));
        palette.setColor(QPalette::Highlight, QColor(42, 130, 218));
        palette.setColor(QPalette::HighlightedText, Qt::black);

        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(120, 120, 120));
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor(120, 120, 120));
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(120, 120, 120));
        palette.setColor(QPalette::Disabled, QPalette::Base, QColor(40, 40, 40));
        palette.setColor(QPalette::Disabled, QPalette::Button, QColor(53, 53, 53));
        palette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(80, 80, 80));

        qApp->setPalette(palette);
    }

    void setLight() const
    {
        qApp->setStyle(QStyleFactory::create("Fusion"));
        QPalette palette;
        palette.setColor(QPalette::Window, Qt::white);
        palette.setColor(QPalette::WindowText, Qt::black);
        palette.setColor(QPalette::Button, QColor(240, 240, 240));
        palette.setColor(QPalette::ButtonText, Qt::black);
        palette.setColor(QPalette::Base, Qt::white);
        palette.setColor(QPalette::AlternateBase, QColor(245, 245, 245));
        palette.setColor(QPalette::ToolTipBase, Qt::white);
        palette.setColor(QPalette::ToolTipText, Qt::black);
        palette.setColor(QPalette::Text, Qt::black);
        palette.setColor(QPalette::Highlight, QColor(0, 120, 215));
        palette.setColor(QPalette::HighlightedText, Qt::white);

        palette.setColor(QPalette::Disabled, QPalette::WindowText, Qt::darkGray);
        palette.setColor(QPalette::Disabled, QPalette::Text, Qt::darkGray);
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, Qt::darkGray);
        palette.setColor(QPalette::Disabled, QPalette::Base, QColor(240, 240, 240));
        palette.setColor(QPalette::Disabled, QPalette::Button, QColor(245, 245, 245));
        palette.setColor(QPalette::Disabled, QPalette::Highlight, Qt::lightGray);

        qApp->setPalette(palette);
    }

    void setSystem() const
    {
        qApp->setStyle(QStyleFactory::create("Fusion"));
        qApp->setPalette(m_palette);
    }

private:
    static inline QPalette m_palette;
    static inline std::once_flag m_initPaletteFlag;
};

}