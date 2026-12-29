#pragma once

#include <QDialog>

#include "db/types.hpp"

namespace Ui
{
class MergeDialog;
}

namespace arsl_db_updater_1_2
{

class MergeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MergeDialog(arsl::OwnerRegCard to, arsl::OwnerRegCard from, QWidget * parent = nullptr);
    ~MergeDialog();

    arsl::OwnerRegCard get() const;

private slots:
    void on_buttonBox_accepted();
    void on_buttonBox_rejected();

private:
    Ui::MergeDialog * m_ui;

    arsl::OwnerRegCard m_mergedOwner;
};

}
