#pragma once

#include <QDialog>
#include <QString>

#include <QVBoxLayout>
#include <QTextBrowser>

namespace arsl
{

class ReleaseNotesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReleaseNotesDialog(const QString & content, QWidget* parent = nullptr);
};

}