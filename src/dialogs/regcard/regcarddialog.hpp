#pragma once

#include <QDialog>
#include <QEvent>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QString>
#include <QListWidget>
#include <QPushButton>
#include <QSplitter>

#include "widgets/regcardwidgets.hpp"
#include "common/utils.hpp"
#include "widgets/modals.hpp"

namespace arsl
{

class RegCardDialogImpl : public QDialog
{
    Q_OBJECT

public:
    explicit RegCardDialogImpl(QWidget * parent = nullptr) :
        QDialog(parent)
    {};
};

template <typename TRegCard, typename TGeometry>
class RegCardDialog : public RegCardDialogImpl
{
    using Geometry = TGeometry;
    using RegCard = TRegCard;
    using Base = RegCardDialogImpl;
    using Base::Base;

public:
    explicit RegCardDialog(RegCard regCard, Geometry & geometry, QWidget * parent = nullptr);
    ~RegCardDialog();

    RegCard getRegCard() const { return m_regCard; }

private:
    void closeEvent(QCloseEvent * event) override;
    void reject() override;

    void makeResult();
    void alignWidgetsToLabelWidth();

    template<typename TField, typename TDisplayOption>
    void addInputWidget(const TField & fieldRef, const TDisplayOption & displayOption);

    RegCard m_regCard;
    Geometry & m_geometry;

    QSplitter * m_splitter = nullptr;
    std::vector<RegCardWidgetBase *> m_widgets;
};

}

#include "regcarddialog.inl"