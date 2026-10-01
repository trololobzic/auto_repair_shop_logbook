#pragma once

#include "searchdialog.hpp"

namespace arsl
{

inline SearchDialogImpl::SearchDialogImpl(QWidget * parent) :
    QDialog(parent),
    m_ui(new Ui::SearchDialog),
    m_parent(dynamic_cast<QTabWidget*>(parent))
{
    m_ui->setupUi(this);


    connect(m_parent , &QTabWidget::currentChanged, this, [&]{ m_ui->comboBoxSearchStr->setEditText(QString::number(m_parent->currentIndex())); qDebug() << m_parent->currentIndex();});

    //setWindowModality(Qt::ApplicationModal); // Окно всегда поверх
    //setAttribute(Qt::WA_TranslucentBackground); // Полупрозрачный фон
}

inline SearchDialogImpl::~SearchDialogImpl()
{
    disconnect(m_parent , &QTabWidget::currentChanged, this, 0);
    delete m_ui;
}

inline void SearchDialogImpl::changeEvent(QEvent * event)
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


inline void SearchDialogImpl::on_pushButtonNext_clicked()
{
    fillLastSearches();

    //TODO
}


inline void SearchDialogImpl::on_pushButtonPrev_clicked()
{
    fillLastSearches();

    //TODO
}



template<class TConfig, class TProperties>
inline SearchDialog<TConfig, TProperties>::SearchDialog(QWidget *parent, TConfig & cfg, TProperties & properties)
    :SearchDialogImpl(parent)
    ,m_cfg(cfg)
    ,m_properties(properties)
{
    if (m_properties.searchDialogPosition != QPoint())
    {
        setGeometry(m_properties.searchDialogPosition.x(), m_properties.searchDialogPosition.y(), this->width(), this->height());
    }
    setFixedSize(this->width(),this->height());

    m_ui->comboBoxSearchStr->addItems(m_properties.lastSearches);
    m_ui->comboBoxSearchStr->clearEditText();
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
    const auto currentSearchText = m_ui->comboBoxSearchStr->currentText();

    auto index = 0;
    QStringList itemsInComboBox;

    for (; index < m_ui->comboBoxSearchStr->count(); index++)
    {
        if (index < maxItemsNum)
        {
            itemsInComboBox << m_ui->comboBoxSearchStr->itemText(index);
        }
    }

    while (m_ui->comboBoxSearchStr->count())
    {
        m_ui->comboBoxSearchStr->removeItem(0);
    }

    index = 0;
    while (index < itemsInComboBox.count())
    {
        if (itemsInComboBox[index] == currentSearchText)
        {
            itemsInComboBox.removeAt(index);
            continue;
        }
        index++;
    }

    if (itemsInComboBox.count() == maxItemsNum)
    {
        itemsInComboBox.removeLast();
    }

    itemsInComboBox.insert(0, currentSearchText);
    m_ui->comboBoxSearchStr->addItems(itemsInComboBox);
    m_properties.lastSearches = itemsInComboBox;
}

}
