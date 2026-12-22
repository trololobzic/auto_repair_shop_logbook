#pragma once
#include "filterdialog.hpp"

namespace arsl
{

inline FilterDialogBase::FilterDialogBase(QWidget *parent) :
    QDialog(parent),
    m_ui(new Ui::FilterDialog)
{
    m_ui->setupUi(this);
    connect(m_ui->pushButtonRemoveFilter, &QPushButton::pressed, this, &FilterDialogBase::close);
}

inline FilterDialogBase::~FilterDialogBase()
{
    delete m_ui;
}

inline void FilterDialogBase::changeEvent(QEvent * event)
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

template<class TConfig, class TProperties>
inline FilterDialog<TConfig, TProperties>::FilterDialog(QWidget * parent, const QString & filterStr, TConfig & cfg, TProperties & properties)
    :FilterDialogBase(parent)
    ,m_cfg(cfg)
    ,m_properties(properties)
{
    setWindowFlags(windowFlags() | Qt::Tool);
    this->setFixedSize(this->width(),this->height());
    if (m_properties.filterDialogPosition != QPoint())
    {
        this->setGeometry(m_properties.filterDialogPosition.x(), m_properties.filterDialogPosition.y(), this->width(), this->height());
    }

    this->m_ui->lineEditFilterStr->setText(filterStr);
}

template<class TConfig, class TProperties>
inline FilterDialog<TConfig, TProperties>::~FilterDialog()
{
    const auto currentGeometry = geometry();
    m_properties.filterDialogPosition = currentGeometry.topLeft();
}

}