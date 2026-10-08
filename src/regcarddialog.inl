#pragma once
#include "regcarddialog.hpp"


namespace arsl
{

template <typename TRegCard, typename TGeometry>
RegCardDialog<TRegCard, TGeometry>::RegCardDialog(RegCard regCard, TGeometry & geometry, QWidget *parent) :
    RegCardDialogImpl(parent),
    m_regCard(std::move(regCard)),
    m_geometry(geometry)
{
    setWindowFlags(windowFlags() | Qt::WindowType::WindowMaximizeButtonHint);
    setWindowTitle(m_regCard.title());
    setWindowIcon(m_regCard.id ? QIcon(":/icons/open.png") : QIcon(":/icons/new.png") );

    auto * mainLayout = new QVBoxLayout(this);
    m_splitter = new QSplitter(Qt::Orientation::Vertical, this);
    mainLayout->addWidget(m_splitter);

    decltype(auto) displayOptions = m_regCard.displayOptions();

    m_widgets.reserve(displayOptions.size());

    qsizetype fieldIdx{};
    boost::hana::for_each(boost::hana::accessors<RegCard>(), [&](const auto &accessor) {
        this->addInputWidget(boost::hana::second(accessor)(m_regCard), displayOptions[fieldIdx++]);
    });

    alignWidgetsToLabelWidth();

    auto * buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::rejected, this, &RegCardDialog::makeResult);

    if (m_geometry != QRect())
    {
        setGeometry(m_geometry);
    }
}

template <typename TRegCard, typename TGeometry>
RegCardDialog<TRegCard, TGeometry>::~RegCardDialog()
{
    m_geometry = this->geometry();
}


template <typename TRegCard, typename TGeometry>
template<typename TField, typename TDisplayOption>
void RegCardDialog<TRegCard, TGeometry>::addInputWidget(const TField & fieldRef, const TDisplayOption & displayOption)
{
    using UserInputTypes = typename TRegCard::UserInputTypes;

    QString label = displayOption.first;
    auto inputType = displayOption.second;
    RegCardWidgetBase * inputWidget = nullptr;

    if constexpr (std::is_same_v<std::decay_t<TField>, OwnerAttachments> ||
                  std::is_same_v<std::decay_t<TField>, VehicleAttachments> ||
                  std::is_same_v<std::decay_t<TField>, RepairAttachments>)
    {
        switch (inputType)
        {
            case UserInputTypes::PhotoAttachments:
                inputWidget = new AttachmentsManagerWidget(label, fieldRef, this);
                break;

            default:
                qWarning() << "Unknown user input type: " << inputType;
                break;
        }
    }
    else
    {
        QVariant value = QVariant::fromValue(fieldRef);
        switch (inputType)
        {
            case UserInputTypes::ReadOnlySimpleView:
                inputWidget = new ReadOnlyFieldWidget(label, value, this);
                break;

            case UserInputTypes::SimpleInput:
                inputWidget = new SimpleInputFieldWidget(label, value, this);
                break;

            case UserInputTypes::MultilineInput:
                inputWidget = new MultilineInputFieldWidget(label, value, this);
                break;

            case UserInputTypes::Choice:
                inputWidget = new ChoiceFieldWidget(label, value, this);
                break;

            case UserInputTypes::ReadOnlyCheckbox:
                inputWidget = new ReadOnlyCheckboxFieldWidget(label, value, this);
                break;

            default:
                qWarning() << "Unknown user input type: " << inputType;
                break;
        }
    }

    m_widgets.push_back(inputWidget);
    if (inputWidget)
    {
        m_splitter->addWidget(inputWidget);
        m_splitter->setCollapsible(m_splitter->count() - 1, false);
    }
}

template <typename TRegCard, typename TGeometry>
void RegCardDialog<TRegCard, TGeometry>::alignWidgetsToLabelWidth()
{
    auto maxLabelWidth = 0;
    for (const auto & widget : m_widgets)
    {
        if (widget)
        {
            maxLabelWidth = std::max(maxLabelWidth, widget->getLabelWidth());
        }
    }
    for (auto & widget : m_widgets)
    {
        if (widget)
        {
            widget->setLabelWidth(maxLabelWidth);
        }
    }
}

template <typename TRegCard, typename TGeometry>
void RegCardDialog<TRegCard, TGeometry>::closeEvent(QCloseEvent * event)
{
    event->ignore();
    makeResult();
}

template <typename TRegCard, typename TGeometry>
void RegCardDialog<TRegCard, TGeometry>::reject()
{
    makeResult();
}

template <typename TRegCard, typename TGeometry>
void RegCardDialog<TRegCard, TGeometry>::makeResult()
{
    RegCard tmpRegCard;

    auto fieldIdx = 0;
    boost::hana::for_each(boost::hana::accessors<RegCard>(), [&](const auto & accessor) {
        auto & fieldRef = boost::hana::second(accessor)(tmpRegCard);
        using FieldType = std::decay_t<decltype(fieldRef)>;

        if (auto * widget = m_widgets[fieldIdx]; widget)
        {
            QVariant widgetValue = widget->getFieldValue();
            if constexpr (!std::is_arithmetic_v<FieldType> && std::is_convertible_v<FieldType, quint64>)
            {
                fieldRef = FieldType(widgetValue.value<quint64>());
            }
            else
            {
                fieldRef = widgetValue.value<FieldType>();
            }
        }

        fieldIdx++;
    });

    if (tmpRegCard != m_regCard)
    {
        // qDebug() << "--- ТЕСТ КОНТЕКСТОВ ДЛЯ REG_CARD ---";
        // qDebug() << "Без контекста (tr):" << tr("Save changes?");
        // qDebug() << "Контекст RegCardDialogImpl:" << qApp->translate("RegCardDialogImpl", "Save changes?");
        // qDebug() << "Контекст arsl::RegCardDialogImpl:" << qApp->translate("arsl::RegCardDialogImpl", "Save changes?");
        // qDebug() << "-----------------------------------";

        auto quitChoice = Modals::question<Modals::AnswerOptions::Cancel, Modals::AnswerOptions::No , Modals::AnswerOptions::Yes>(
            qApp->translate("RegCardDialogImpl", "Closing registration card"),
            qApp->translate("RegCardDialogImpl", "Save changes?"),
            this);
        switch (quitChoice)
        {
            case Modals::AnswerOptions::Yes:
                m_regCard = std::move(tmpRegCard);
                this->QDialog::accept();
                return;

            case Modals::AnswerOptions::No:
                this->QDialog::reject();
                return;

            default:
                return;
        }
    }
    else
    {
        this->QDialog::reject();
    }
}


}