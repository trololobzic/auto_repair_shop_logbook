#include "merge_dialog.hpp"
#include "ui_merge_dialog.h"

namespace arsl_db_updater_1_2
{

MergeDialog::MergeDialog(arsl::OwnerRegCard to, arsl::OwnerRegCard from, QWidget * parent) :
    QDialog(parent),
    m_ui(new Ui::MergeDialog)
{
    m_ui->setupUi(this);

    m_mergedOwner = std::move(to);

    QString mergedName;
    if (!m_mergedOwner.name.isEmpty())
        mergedName = m_mergedOwner.name;

    if (!from.name.isEmpty())
        mergedName += " " + from.name;

    m_ui->lineEditName->setText(mergedName);

    QString mergedPhone;
    if (m_mergedOwner.phone == from.phone)
    {
        mergedPhone = m_mergedOwner.phone;
    }
    else
    {
        if (!m_mergedOwner.phone.isEmpty())
            mergedPhone = m_mergedOwner.phone;

        if (!from.phone.isEmpty())
            mergedPhone += ", " + from.phone;
    }

    m_ui->lineEditPhone->setText(mergedPhone);
}

MergeDialog::~MergeDialog()
{
    delete m_ui;
}

arsl::OwnerRegCard MergeDialog::get() const
{
    return m_mergedOwner;
}

void MergeDialog::on_buttonBox_accepted()
{
    m_mergedOwner.name = m_ui->lineEditName->text();
    m_mergedOwner.phone = m_ui->lineEditPhone->text();
    m_mergedOwner.description = m_ui->plainTextEditDesc->toPlainText();
    accept();
}

void MergeDialog::on_buttonBox_rejected()
{
    reject();
}

}
