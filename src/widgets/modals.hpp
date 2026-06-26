#pragma once

#include <QTimer>
#include <QThread>
#include <QObject>
#include <QMessageBox>
#include <QProgressDialog>
#include <QSplashScreen>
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
            messageBox.setButtonText(button, text);
        }
        return static_cast<AnswerOptions>(messageBox.exec());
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
            messageBox.setButtonText(AnswerOptions::Ok, it->second);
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
        (void(restArgs...));
        return firstArg;
    }

    inline const static std::unordered_map<AnswerOptions, QString> buttonsTextMap
    {
        {AnswerOptions::Ok,              QWidget::tr("Ok")},
        {AnswerOptions::Save,            QWidget::tr("Save")},
        {AnswerOptions::SaveAll,         QWidget::tr("Save all")},
        {AnswerOptions::Open,            QWidget::tr("Open")},
        {AnswerOptions::Yes,             QWidget::tr("Yes")},
        {AnswerOptions::YesToAll,        QWidget::tr("Yes to all")},
        {AnswerOptions::No,              QWidget::tr("No")},
        {AnswerOptions::NoToAll,         QWidget::tr("No to all")},
        {AnswerOptions::Abort,           QWidget::tr("Abort")},
        {AnswerOptions::Retry,           QWidget::tr("Retry")},
        {AnswerOptions::Ignore,          QWidget::tr("Ignore")},
        {AnswerOptions::Close,           QWidget::tr("Close")},
        {AnswerOptions::Cancel,          QWidget::tr("Cancel")},
        {AnswerOptions::Discard,         QWidget::tr("Discard")},
        {AnswerOptions::Help,            QWidget::tr("Help")},
        {AnswerOptions::Apply,           QWidget::tr("Apply")},
        {AnswerOptions::Reset,           QWidget::tr("Reset")},
        {AnswerOptions::RestoreDefaults, QWidget::tr("RestoreDefaults")},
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
