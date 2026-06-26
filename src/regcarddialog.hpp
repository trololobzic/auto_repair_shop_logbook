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
#include "utils/utils.hpp"

namespace arsl
{

class RegCardDialogImpl : public QDialog
{
    Q_OBJECT

public:
    explicit RegCardDialogImpl(QWidget * parent = nullptr) :
        QDialog(parent)
    {};

    // enum class UserInputTypes
    // {
    //     SimpleInput,
    //     MultilineInput,
    //     ReadOnlySimpleView,
    //     PhotoAttachments
    // };

private:
    QWidget * makeSimpleInputWidget(const QString & title);

};

template <typename TRegCard, typename TGeometry>
class RegCardDialog : public RegCardDialogImpl
{
    using RegCard = TRegCard;
    using Base = RegCardDialogImpl;
    using Base::Base;

public:
    explicit RegCardDialog(RegCard regCard, TGeometry & geometry, QWidget *parent = nullptr);
    ~RegCardDialog();

    RegCard getRegCard() const { return m_regCard; }

private:

    void alignWidgetsToLabelWidth();

    template<typename TField, typename TDisplayOption>
    void addInputWidget(const TField & fieldRef, const TDisplayOption & displayOption);

    void saveAndAccept();

    RegCard m_regCard;
    TGeometry & m_geometry;

    //QFormLayout * m_formLayout = nullptr;
    QSplitter * m_splitter = nullptr;


    //std::array<QWidget *, utils::getStructFiledsCount<TRegCard>()> m_widgets;
    std::vector<RegCardWidgetBase *> m_widgets;
};

}

#include "regcarddialog.inl"