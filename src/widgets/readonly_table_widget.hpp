#pragma once
#include <QTableWidget>
#include <QHeaderView>
#include <QStringList>

#include <optional>

//#include "../db_types.hpp"
#include "utils/utils.hpp"

#include <boost/hana.hpp>

namespace arsl
{

class ReadOnlyTableWidget : public QTableWidget
{
Q_OBJECT

    using QTableWidget::QTableWidget;

public:
    template<typename TStrings>
    ReadOnlyTableWidget(const TStrings & columns, QWidget *parent = nullptr) :
        QTableWidget(parent)
    {
        setColumnCount(columns.size());
        setShowGrid(true);
        setSelectionMode(QAbstractItemView::SingleSelection);
        setSelectionBehavior(QAbstractItemView::SelectRows);
        setSortingEnabled(true);
        hideColumn(0);

        horizontalHeader()->setHighlightSections(false);
        //horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        //horizontalHeader()->setStretchLastSection(true);
        horizontalHeader()->setSortIndicator(0, Qt::SortOrder::AscendingOrder);
        horizontalHeader()->setSortIndicatorShown(true);
        setHorizontalHeaderLabels(utils::toQStringList(columns));
    }

    template<typename TContainer>
    void fill(const TContainer & container, quint64 recommendedSelection = 0)
    {
        //TODO
        //static_assert(this->columnCount() == utils::getStructFiledsCount<typename TContainer::value_type>());

        this->setRowCount(0); //clear content
        this->setSortingEnabled(false); //disable sorting due incorrect filling

        auto row = 0;
        for (const auto & owner : qAsConst(container))
        {
            auto col = 0;
            this->insertRow(row);
            boost::hana::for_each(boost::hana::members(owner), [&](const auto & field){ this->setItem(row, col++, field); });
            row++;
        }

        this->setSortingEnabled(true);
        this->resizeColumnsToContents();

        if (recommendedSelection)
        {
            this->selectRowById(recommendedSelection);
        }
    }

    void selectRowById(quint64 id)
    {
        const auto foundItems = this->findItems(QString::number(id), Qt::MatchExactly);

        for (const auto & item : foundItems)
        {
            if (item->column() == 0 && item->data(Qt::UserRole).value<decltype(id)>() == id)
            {
                auto targetRow = item->row();
                this->clearSelection();
                this->selectRow(targetRow);
                this->scrollToItem(item, QAbstractItemView::PositionAtCenter);
                return;
            }
        }
    }

    auto getIdInSelectedRow()
    {
        /*
        if (const auto currentRow = m_ownersTable->currentRow(); currentRow >= 0)
        {
            if (Modals::question<Modals::AnswerOptions::No, Modals::AnswerOptions::Yes>(
                    QWidget::tr("Remove item"), QWidget::tr("Are you sure to remove owner and all him vihicles?"), this) == Modals::AnswerOptions::Yes)
            {
                m_ownersTable->item(currentRow, 0);
                qDebug() << currentRow;
            }
        }
            */

        quint64 id = 0;
        if (auto * itemPtr = this->item(currentRow(), 0); itemPtr)
        {
            id = itemPtr->data(Qt::DisplayRole).value<decltype(id)>();
        }

        return id;
    }


public slots:
    bool searchUp(const QString & str)
    {
        if (str.isEmpty() || !rowCount())
        {
            return false;
        }

        const auto * selectionModel = this->selectionModel();
        const auto selectedRow = selectionModel->hasSelection() ? selectionModel->selectedRows().first().row() : rowCount();

        for (auto row = selectedRow - 1; row >= 0; row--)
        {
            if (isRowContains(row, str))
            {
                selectRow(row);
                return true;
            }
        }

        for (auto row = rowCount() - 1; row > selectedRow - 1; row--)
        {
            if (isRowContains(row, str))
            {
                selectRow(row);
                return true;
            }
        }

        return false;
    }

    bool searchDown(const QString & str)
    {
        if (str.isEmpty() || !rowCount())
        {
            return false;
        }

        const auto * selectionModel = this->selectionModel();
        const auto selectedRow = selectionModel->hasSelection() ? selectionModel->selectedRows().first().row() : -1;

        for (auto row = selectedRow + 1; row < rowCount() ; row++)
        {
            if (isRowContains(row, str))
            {
                selectRow(row);
                return true;
            }
        }

        for (auto row = 0; row > selectedRow + 1; row++)
        {
            if (isRowContains(row, str))
            {
                selectRow(row);
                return true;
            }
        }

        return false;
    }

private:
    template<typename T>
    void setItem(int row, int col, T data, std::optional<QColor> color = std::nullopt)
    {
        auto * item = new QTableWidgetItem();

        if constexpr(std::is_arithmetic_v<T>)
        {
            const auto value = QVariant::fromValue(data);
            item->setData(Qt::DisplayRole, value);

            if (col == 0)
            {
                item->setData(Qt::UserRole, value);
            }
        }
        else if constexpr(std::is_same_v<T, QString>)
        {
            item->setText(data);
        }
        else
        {
            utils::compileError();
        }

        item->setFlags(item->flags() &  ~Qt::ItemIsEditable);
        if (color.has_value())
        {
            item->setForeground(color.value());
        }
        QTableWidget::setItem(row, col, item);
    }

    bool isRowContains(int row, const QString & str) const
    {
        if (row >= rowCount() || row < 0)
        {
            return false;
        }

        for (auto col = 1; col < columnCount(); col++) //searching from 1 index because left coulumn is hide
        {
            if (item(row, col)->text().contains(str, Qt::CaseSensitivity::CaseInsensitive))
            {
                return true;
            }
        }

        return false;
    }
};

}