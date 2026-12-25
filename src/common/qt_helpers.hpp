#pragma once
#include <QDialog>
#include <QThread>
#include <QApplication>
#include <QTranslator>
#include <QLibraryInfo>
#include <QPalette>
#include <QStyleFactory>
#include <QColor>
#include <mutex>

namespace arsl
{

template<typename TManagerImpl, typename TWorker>
class ThreadManager : public TManagerImpl
{
    using Base = TManagerImpl;

public:
    template<typename... T>
    ThreadManager(QObject * parent, T &&... param) :
        Base(parent),
        m_thread(new QThread(this))
    {
        m_worker = new TWorker(std::forward<T>(param)...);
        m_worker->moveToThread(m_thread);

        Base::template connectSignals(m_worker);
        Base::connect(m_thread, &QThread::started, m_worker, &TWorker::onStart);
        Base::connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);

        m_thread->start();
    }

    ~ThreadManager() override
    {
        if (m_thread && m_thread->isRunning())
        {
            m_thread->quit();
            m_thread->wait();
        }
    }

private:
    QThread * m_thread = nullptr;
    TWorker * m_worker = nullptr;
};

class DialogCaller
{
public:
    template<typename TTabWidget, typename TInheritedDialog, typename... TParams>
    static bool openDialogOnce(const TTabWidget & parentWidget, TInheritedDialog *& inheritedDialog, TParams &&... params)
    {
        if (inheritedDialog)
        {
            inheritedDialog->raise();
            inheritedDialog->activateWindow();
            return false;
        }

        inheritedDialog = new TInheritedDialog(parentWidget, std::forward<TParams>(params)...);
        inheritedDialog->setAttribute(Qt::WA_DeleteOnClose);

        TInheritedDialog ** pDialogRef = &inheritedDialog;
        QObject::connect(inheritedDialog, &QDialog::finished, [pDialogRef]{ *pDialogRef = nullptr; });

        inheritedDialog->show();
        return true;
    }
};

class ColorTheme
{
    Q_GADGET

public:
    enum class ColorThemes
    {
        System,
        Light,
        Dark
    };
    Q_ENUM(ColorThemes)

    ColorTheme()
    {
        std::call_once(m_initPaletteFlag, []{ m_palette = QPalette(); });
        setSystem();
    }

    virtual ~ColorTheme() = default;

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

    void set(ColorThemes theme)
    {
        switch(theme)
        {
            case ColorThemes::Dark:
                setDark();
                break;

            case ColorThemes::Light:
                setLight();
                break;

            default:
                setSystem();
                break;
        }
    }

private:
    static inline QPalette m_palette;
    static inline std::once_flag m_initPaletteFlag;
};

struct Language
{
    Q_GADGET

public:
    enum class Languages
    {
        en,
        it,
        es,
        fr,
        ru,
        de,

        size
    };
    Q_ENUM(Languages)

private:
    static auto langToString(Languages lang)
    {
        return QVariant::fromValue(lang).toString();
    }

public:
    static inline void switchLanguage(QTranslator * uiTranslator, QTranslator * appTranslator, Languages lang)
    {
        if (!uiTranslator || !appTranslator)
        {
            return;
        }

        const auto langCode = langToString(lang);

        //need to auto choice resources with different languages by alias
        QLocale::setDefault(QLocale(langCode));

        qApp->removeTranslator(uiTranslator);
        uiTranslator->load(nullptr, QString());
        if (uiTranslator->load(":/lang/arsl_" + langCode))
        {
            qApp->installTranslator(uiTranslator);
        }

        qApp->removeTranslator(appTranslator);
        appTranslator->load(nullptr, QString());

        if (appTranslator->load("qt_" + langCode, QLibraryInfo::location(QLibraryInfo::TranslationsPath)))
        {
            qApp->installTranslator(appTranslator);
        }
    }
};

}