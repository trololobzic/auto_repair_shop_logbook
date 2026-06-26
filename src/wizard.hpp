#pragma once

#include <QWizard>
#include <QWizardPage>
#include <QLabel>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QFileDialog>
#include <QFile>
#include <QDir>
#include <QSpacerItem>

#include "helpers/color_theme_base.hpp"

namespace arsl
{

class IntroPage : public QWizardPage
{
    Q_OBJECT

public:
    IntroPage(QWidget *parent = nullptr) :  QWizardPage(parent)
    {
        setTitle(tr("Introduction"));
        setPixmap(QWizard::WatermarkPixmap, QPixmap(":/images/wizard.jpg"));

        m_label = new QLabel(tr("It looks like you're running this app "
                               "for the first time. A small initial setup "
                               "will be required. This only takes a couple "
                               "of minutes and only needs to be done once."));
        m_label->setWordWrap(true);

        auto * layout = new QVBoxLayout(this);
        layout->addWidget(m_label);
        setLayout(layout);
    }

private:
    QLabel * m_label;
};

class LangPage : public QWizardPage
{
    Q_OBJECT

public:
    LangPage(QWidget *parent = nullptr) :  QWizardPage(parent)
    {
        setTitle(tr("Language"));
        setSubTitle(tr("Choose application language"));

        m_lang = new QComboBox(this);
        m_lang->addItems({"English", "Русский"});

        this->registerField("Language", m_lang);

        auto * layout = new QVBoxLayout(this);
        layout->addWidget(m_lang);
        setLayout(layout);
    }

private:
    QComboBox * m_lang;
};

class ColorThemePage : public QWizardPage, public arsl::ColorThemeBase
{
    Q_OBJECT

    using ColorTheme = ColorThemeBase;
    using ColorTheme::ColorTheme;

public:
    ColorThemePage(QWidget *parent = nullptr) :  QWizardPage(parent)
    {
        setTitle(tr("Color theme"));
        setSubTitle(tr("Choose application color theme"));

        m_systemColorTheme = new QRadioButton(tr("Use system theme"), this);
        m_lightColorTheme = new QRadioButton(tr("Use light theme"), this);
        m_darkColorTheme = new QRadioButton(tr("Use dark theme"), this);

        registerField("SystemColorTheme", m_systemColorTheme);
        registerField("LightColorTheme", m_lightColorTheme);
        registerField("DarkColorTheme", m_darkColorTheme);

        connect(m_systemColorTheme, &QRadioButton::clicked, this, [this](bool clicked){ if (clicked){ ColorTheme::setSystem(); } });
        connect(m_lightColorTheme, &QRadioButton::clicked, this, [this](bool clicked){ if (clicked){ ColorTheme::setLight(); } });
        connect(m_darkColorTheme, &QRadioButton::clicked, this, [this](bool clicked){ if (clicked){ ColorTheme::setDark(); } });

        m_systemColorTheme->setChecked(true);

        auto * layout = new QVBoxLayout(this);
        layout->addWidget(m_systemColorTheme);
        layout->addWidget(m_lightColorTheme);
        layout->addWidget(m_darkColorTheme);
        setLayout(layout);
    }

private:
    QRadioButton * m_systemColorTheme;
    QRadioButton * m_lightColorTheme;
    QRadioButton * m_darkColorTheme;
};

class DatabasePage : public QWizardPage
{
    Q_OBJECT

public:
    DatabasePage(QWidget *parent = nullptr) :  QWizardPage(parent)
    {
        setTitle(tr("Database"));
        setSubTitle(tr("Choose database action"));

        m_createNewDatabase = new QRadioButton(tr("Create new database"), this);
        m_chooseExistingDatabase = new QRadioButton(tr("Choose existing database"), this);
        m_databasePath = new QLineEdit(this);


        m_openDialog = new QPushButton(this);
        m_openDialog->setMinimumWidth(20);
        m_openDialog->setMaximumWidth(20);
        m_openDialog->setText("...");


        //connect(m_createNewDatabase, &QAbstractButton::toggled, [&]{ m_databasePath->setText("arsl.sqlite3"); });
        //connect(m_chooseExistingDatabase, &QAbstractButton::toggled, [&]{ m_databasePath->clear(); });

        connect(m_createNewDatabase, &QRadioButton::toggled, this, [&](bool checked){ if (checked){ m_databasePath->setText("arsl.sqlite3");} });
        connect(m_chooseExistingDatabase, &QRadioButton::toggled, this, [&](bool checked){ if (checked){ m_databasePath->clear();} });

        m_chooseExistingDatabase->setChecked(true);
        this->registerField("DatabasePath*", m_databasePath);



        auto * layout = new QGridLayout;
        layout->addWidget(m_createNewDatabase, 0, 0);
        layout->addWidget(m_chooseExistingDatabase, 1, 0);
        layout->addItem(new QSpacerItem(1, 20, QSizePolicy::Maximum, QSizePolicy::Expanding), 2, 0);
        layout->addWidget(m_databasePath, 3, 0);
        layout->addWidget(m_openDialog, 3, 1);
        setLayout(layout);

        connect(m_openDialog, &QAbstractButton::clicked, this, [&]
        {
            const auto filter = QString(tr("Database(*.sqlite3);;All(*))"));
            QString path;
            if (m_chooseExistingDatabase->isChecked())
            {
                path = QFileDialog::getOpenFileName(this, tr("Open database file"), QDir::currentPath(), filter);
            }
            else
            {
                path = QFileDialog::getSaveFileName(this, tr("Create database file"), QDir::currentPath(), filter);
            }

            m_databasePath->setText(path);
        });
    }

    bool validatePage() override
    {
        /*
        if (m_chooseExistingDatabase->isChecked() && QFile::exists(m_databasePath->text()))
        {
            return true;
        }
            */

            m_databasePath->setStyleSheet("color: red;");
        //TODO
        return false;
    }

private:
    QRadioButton * m_createNewDatabase;
    QRadioButton * m_chooseExistingDatabase;
    QLineEdit * m_databasePath;
    QPushButton * m_openDialog;
};

class FirstTimeWizardImpl : public QWizard
{
    Q_OBJECT

public:
    FirstTimeWizardImpl(QWidget * parent = nullptr) :
        QWizard(parent)
    {
        //addPage(new IntroPage);
        addPage(new LangPage);
        addPage(new ColorThemePage);
        addPage(new DatabasePage);
    }
};

template<class TConfig>
class FirstTimeWizard : public FirstTimeWizardImpl
{
public :
    using Base = FirstTimeWizardImpl;

    FirstTimeWizard(TConfig & cfg) :
        m_cfg(cfg)
    {

    }

    void accept() override
    {
        //auto langIdx = field("Language").toInt();


        Base::accept();
    }

    void reject() override
    {
        //TODO

        Base::reject();
    }

private:
    TConfig & m_cfg;
};


}