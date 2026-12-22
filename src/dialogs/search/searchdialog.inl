#pragma once

#include "searchdialog.hpp"

namespace arsl
{

inline SearchDialogBase::SearchDialogBase(QWidget * parent) :
    QDialog(parent),
    m_ui(new Ui::SearchDialog),
    m_parent(dynamic_cast<QTabWidget*>(parent))
{
    m_ui->setupUi(this);
}

inline SearchDialogBase::~SearchDialogBase()
{
    delete m_ui;
}

inline void SearchDialogBase::changeEvent(QEvent * event)
{
   if (event->type() == QEvent::ActivationChange)
   {
       if (this->isActiveWindow())
       {
           setWindowOpacity(1.0);
       }
       else
       {
           setWindowOpacity(0.7);
       }
   }
   QDialog::changeEvent(event);
}

inline void arsl::SearchDialogBase::keyPressEvent(QKeyEvent * event)
{
    if (event->key() == Qt::Key_Enter || event->key() == Qt::Key_Return)
    {
        if (event->modifiers() & Qt::ShiftModifier)
        {
            on_pushButtonPrev_clicked();
        }
        else
        {
            on_pushButtonNext_clicked();
        }
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event);
}

inline void SearchDialogBase::on_pushButtonNext_clicked()
{
    fillLastSearches();
    emit searchRequested(m_ui->comboBoxSearchStr->currentText(), true);
}

inline void SearchDialogBase::on_pushButtonPrev_clicked()
{
    fillLastSearches();
    emit searchRequested(m_ui->comboBoxSearchStr->currentText(), false);
}

template<class TConfig, class TProperties>
inline SearchDialog<TConfig, TProperties>::SearchDialog(QWidget * parent, TConfig & cfg, TProperties & properties)
    :SearchDialogBase(parent)
    ,m_cfg(cfg)
    ,m_properties(properties)
{
    this->setFixedSize(this->width(),this->height());
    setWindowFlags(windowFlags() | Qt::Tool);
    if (m_properties.searchDialogPosition != QPoint())
    {
        this->setGeometry(m_properties.searchDialogPosition.x(), m_properties.searchDialogPosition.y(), this->width(), this->height());
    }

    this->m_ui->comboBoxSearchStr->addItems(m_properties.lastSearches);
    this->m_ui->comboBoxSearchStr->clearEditText();
}

template<class TConfig, class TProperties>
inline SearchDialog<TConfig, TProperties>::~SearchDialog()
{
    const auto currentGeometry = geometry();
    m_properties.searchDialogPosition = currentGeometry.topLeft();
}

template<class TConfig, class TProperties>
inline void SearchDialog<TConfig, TProperties>::fillLastSearches()
{
    constexpr static auto maxItemsNum = 10;
    const auto currentSearchText = this->m_ui->comboBoxSearchStr->currentText();
    if (currentSearchText.isEmpty())
    {
        return;
    }

    QStringList itemsInComboBox;
    for (auto index : boost::irange(0, this->m_ui->comboBoxSearchStr->count()))
    {
        if (index < maxItemsNum)
        {
            itemsInComboBox << this->m_ui->comboBoxSearchStr->itemText(index);
        }
    }

    while (this->m_ui->comboBoxSearchStr->count())
    {
        this->m_ui->comboBoxSearchStr->removeItem(0);
    }

    itemsInComboBox.removeAll(currentSearchText);
    while(itemsInComboBox.count() >= maxItemsNum)
    {
        itemsInComboBox.removeLast();
    }

    itemsInComboBox.insert(0, currentSearchText);
    m_ui->comboBoxSearchStr->addItems(itemsInComboBox);
    m_properties.lastSearches = itemsInComboBox;
}

}
