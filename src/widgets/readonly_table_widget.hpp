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
//Q_OBJECT
    using Base = QTableWidget;
    using Base::Base;

public:
    template<typename TStrings>
    ReadOnlyTableWidget(const TStrings & columns, QWidget *parent = nullptr) :
        Base(parent)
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
        quint64 id{};
        if (auto * itemPtr = this->item(currentRow(), 0); itemPtr)
        {
            id = itemPtr->data(Qt::DisplayRole).value<decltype(id)>();
        }

        return id;
    }

    QStringList getColValues(int col)
    {
        if (col < 0 || col >= this->columnCount())
        {
            return {};
        }

        QVector<QPair<quint64, QString>> values;
        const auto rowCount = this->rowCount();
        values.reserve(rowCount);

        for (int row = 0; row < rowCount; row++)
        {
            decltype(values)::value_type value;

            if (auto * item = this->item(row, 0); item)
            {
                value.first = item->data(Qt::UserRole).value<decltype(value.first)>();
            }
            else
            {
                qCritical("getColValues: Item at row %d, column 0 is nullptr!", row);
                return {};
            }

            if (auto * item = this->item(row, col); item)
            {
                value.second = item->text();
            }

            values.append(std::move(value));
        }
        std::sort(values.begin(), values.end(), [](const auto & a, const auto & b) { return a.first < b.first; });

        QStringList res{};
        res.reserve(values.size());
        std::transform(values.begin(), values.end(), std::back_inserter(res), [](auto & pair){ return std::move(pair.second); });
        return res;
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

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (auto index = indexAt(event->pos()); !index.isValid())
        {
            clearSelection();
            setCurrentItem(nullptr);
        }
        Base::mousePressEvent(event);
    }

private:
    template<typename T>
    void setItem(int row, int col, T data, std::optional<QColor> color = std::nullopt)
    {
        auto * item = new QTableWidgetItem();

        if constexpr(std::is_same_v<T, bool>)
        {
            item->setCheckState(data ? Qt::Checked : Qt::Unchecked);
            item->setText(data ? tr("Yes") : tr("No"));
            item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
        }
        else if constexpr(std::is_arithmetic_v<T>)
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