#pragma once

#include <QDialog>
#include "db/types.hpp"

namespace Ui
{
class DbInfoDialog;
}

namespace arsl
{

class DbInfoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DbInfoDialog(DatabaseInfo info, QWidget *parent = nullptr);
    ~DbInfoDialog();

private:
    Ui::DbInfoDialog * m_ui;
};

}