#pragma once

#include <QTimer>
#include <QThread>
#include <QObject>
#include <QMessageBox>
#include <QApplication>
#include <QProgressDialog>
#include <QSplashScreen>
#include <QButtonGroup>
#include <QRadioButton>
#include <QVBoxLayout>
#include <unordered_map>
#include <thread>
#include <memory>

namespace arsl
{

class Modals : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    static void critical(const QString & title, const QString & text, QWidget * parent = nullptr)
    {
        simpleMessageBox(QMessageBox::Icon::Critical, title, text, parent);
    }

    static void critical(const QString & title, const QString & text, const QString & details, QWidget * parent = nullptr)
    {
        auto messageBox = QMessageBox(QMessageBox::Icon::Critical, title, text, QMessageBox::Ok, parent);
        messageBox.setDetailedText(details);
        if (auto it = buttonsTextMap.find(AnswerOptions::Ok); it != buttonsTextMap.end())
        {
            const auto translatedButtonText = qApp->translate("arsl::Modals", it->second);
            messageBox.setButtonText(AnswerOptions::Ok, translatedButtonText);
        }
        messageBox.exec();
    }

    static void information(const QString & title, const QString & text, QWidget * parent = nullptr)
    {
        simpleMessageBox(QMessageBox::Icon::Information, title, text, parent);
    }

    static void warning(const QString & title, const QString & text, QWidget * parent = nullptr)
    {
        simpleMessageBox(QMessageBox::Icon::Warning, title, text, parent);
    }

    using AnswerOptions = QMessageBox::StandardButton;
    template<AnswerOptions... AnswerOption>
    static auto question(const QString & title, const QString & text, QWidget * parent = nullptr)
    {
        constexpr auto currAnswerOptions = setAnswerOption<AnswerOption...>();
        auto messageBox = QMessageBox(QMessageBox::Icon::Question, title, text, currAnswerOptions, parent);
        messageBox.setDefaultButton(getFirstOption(AnswerOption...));

        for(const auto & [button, text] : buttonsTextMap)
        {
            if (currAnswerOptions & button)
            {
                const auto translatedButtonText = qApp->translate("arsl::Modals", text);
                messageBox.setButtonText(button, translatedButtonText);
            }
        }
        return static_cast<AnswerOptions>(messageBox.exec());
    }

    static auto radioMessageBox(const QString & title, const QStringList & options, QWidget * parent = nullptr)
    {
        auto msgBox = QMessageBox(QMessageBox::Icon::Question, title, {}, AnswerOptions::Ok | AnswerOptions::Cancel, parent);
        auto * container = new QWidget(&msgBox);
        auto * layout = new QVBoxLayout(container);
        auto * buttonGroup = new QButtonGroup(container);

        auto buttonId = 0;
        for (const auto & option : qAsConst(options))
        {
            auto * radioButton = new QRadioButton(option, container);
            layout->addWidget(radioButton);
            buttonGroup->addButton(radioButton, buttonId++);
        }

        buttonGroup->button(0)->setChecked(true);

        if (auto * boxLayout = qobject_cast<QGridLayout*>(msgBox.layout()))
        {
            boxLayout->addWidget(container, 0, 1);
        }

        if (auto result = msgBox.exec(); result == AnswerOptions::Ok)
        {
            return buttonGroup->checkedId();
        }

        return -1;
    }

    template<class TJob>
    static void progress(const QString & title, const QString & text, TJob job, QWidget * parent = nullptr)
    {
        auto progressDialog = QProgressDialog(text, "Cancel", 0, 0, parent);
        progressDialog.setModal(true);
        progressDialog.setCancelButton(0);
        progressDialog.setWindowTitle(title);
        progressDialog.setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::CustomizeWindowHint);

        auto timer = std::make_unique<QTimer>();
        auto readyFlag = std::atomic_bool(false);
        auto thread = std::thread([&]{ job(); readyFlag.store(true, std::memory_order_release); });
        auto checkJobReady = [&]
        {
            if (readyFlag.load(std::memory_order_acquire))
            {
                timer->stop();
                thread.join();
                progressDialog.close();
            }
        };

        connect(timer.get(), &QTimer::timeout, checkJobReady);
        timer.get()->start(10);
        progressDialog.exec();
    }

private:
    static void simpleMessageBox(QMessageBox::Icon icon, const QString & title, const QString & text, QWidget * parent = nullptr)
    {
        auto messageBox = QMessageBox(icon, title, text, QMessageBox::Ok, parent);

        if (auto it = buttonsTextMap.find(AnswerOptions::Ok); it != buttonsTextMap.end())
        {
            const auto translatedButtonText = qApp->translate("arsl::Modals", it->second);
            messageBox.setButtonText(AnswerOptions::Ok, translatedButtonText);
        }
        messageBox.exec();
    }

    template<AnswerOptions Head, AnswerOptions... Tail>
    constexpr static auto setAnswerOption()
    {
        if constexpr (sizeof...(Tail))
        {
            return Head | setAnswerOption<Tail...>();
        }
        else
        {
            return Head;
        }
    }

    template<typename First, typename... Rest>
    constexpr static auto getFirstOption(First firstArg, Rest... restArgs)
    {
        (void(restArgs), ...);
        return firstArg;
    }

    inline const static std::unordered_map<AnswerOptions, const char*> buttonsTextMap
    {
        {AnswerOptions::Ok,              QT_TRANSLATE_NOOP("arsl::Modals", "Ok")},
        {AnswerOptions::Save,            QT_TRANSLATE_NOOP("arsl::Modals", "Save")},
        {AnswerOptions::SaveAll,         QT_TRANSLATE_NOOP("arsl::Modals", "Save all")},
        {AnswerOptions::Open,            QT_TRANSLATE_NOOP("arsl::Modals", "Open")},
        {AnswerOptions::Yes,             QT_TRANSLATE_NOOP("arsl::Modals", "Yes")},
        {AnswerOptions::YesToAll,        QT_TRANSLATE_NOOP("arsl::Modals", "Yes to all")},
        {AnswerOptions::No,              QT_TRANSLATE_NOOP("arsl::Modals", "No")},
        {AnswerOptions::NoToAll,         QT_TRANSLATE_NOOP("arsl::Modals", "No to all")},
        {AnswerOptions::Abort,           QT_TRANSLATE_NOOP("arsl::Modals", "Abort")},
        {AnswerOptions::Retry,           QT_TRANSLATE_NOOP("arsl::Modals", "Retry")},
        {AnswerOptions::Ignore,          QT_TRANSLATE_NOOP("arsl::Modals", "Ignore")},
        {AnswerOptions::Close,           QT_TRANSLATE_NOOP("arsl::Modals", "Close")},
        {AnswerOptions::Cancel,          QT_TRANSLATE_NOOP("arsl::Modals", "Cancel")},
        {AnswerOptions::Discard,         QT_TRANSLATE_NOOP("arsl::Modals", "Discard")},
        {AnswerOptions::Help,            QT_TRANSLATE_NOOP("arsl::Modals", "Help")},
        {AnswerOptions::Apply,           QT_TRANSLATE_NOOP("arsl::Modals", "Apply")},
        {AnswerOptions::Reset,           QT_TRANSLATE_NOOP("arsl::Modals", "Reset")},
        {AnswerOptions::RestoreDefaults, QT_TRANSLATE_NOOP("arsl::Modals", "RestoreDefaults")},
    };
};

class SplashScreen : public QSplashScreen
{
public:
    SplashScreen(const QPixmap& pixmap)
        : QSplashScreen(pixmap, Qt::WindowStaysOnTopHint)
    {}

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        // Do nothing to disable closing on click
        Q_UNUSED(event);
    }
};

}
