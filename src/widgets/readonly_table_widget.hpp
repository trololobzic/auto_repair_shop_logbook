#pragma once
#include <QTableWidget>
#include <QHeaderView>
#include <QStringList>

#include <optional>

#include "db/types.hpp"
#include "utils/utils.hpp"

#include <boost/range/irange.hpp>
#include <boost/range/algorithm/sort.hpp>
#include <boost/hana.hpp>

namespace arsl
{

class ReadOnlyTableWidget : public QTableWidget
{
    Q_OBJECT

    using Base = QTableWidget;
    using Base::Base;

public:
    template<typename TStrings>
    ReadOnlyTableWidget(const TStrings & columns, QWidget * parent = nullptr) :
        Base(parent)
    {
        setColumnCount(columns.size());
        setShowGrid(true);
        setSelectionMode(QAbstractItemView::SingleSelection);
        setSelectionBehavior(QAbstractItemView::SelectRows);
        setSortingEnabled(true);

        horizontalHeader()->setHighlightSections(false);
        horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        //horizontalHeader()->setStretchLastSection(true);
        horizontalHeader()->setSortIndicator(0, Qt::SortOrder::AscendingOrder);
        horizontalHeader()->setSortIndicatorShown(true);
        setHorizontalHeaderLabels(utils::toQStringList(columns));
    }

    template<typename TContainer>
    void fill(const TContainer & container, qint64 recommendedSelection = 0)
    {
        const auto currentSelectedId = getIdInSelectedRow();

        this->blockSignals(true);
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

        for (auto col : boost::irange(0, this->columnCount()))
        {
            this->showColumn(col);
            if (col < TContainer::value_type::servicesColumns())
            {
                this->hideColumn(col);
            }
        }
        this->setSortingEnabled(true);
        this->resizeColumnsToContents();

        setCurrentItem(nullptr); //remove focus
        this->blockSignals(false);

        if (recommendedSelection)
        {
            emit putOnTopRequested();
            this->selectRowById(recommendedSelection);
        }
        else if (currentSelectedId)
        {
            this->selectRowById(currentSelectedId);
        }
    }

    void selectRowById(Id id, int columnIdx = 0)
    {
        if (columnIdx >= this->columnCount())
        {
            return;
        }

        const auto foundItems = this->findItems(QString::number(id), Qt::MatchExactly);
        for (const auto & item : foundItems)
        {
            if (item->column() == columnIdx && item->data(Qt::UserRole).value<decltype(id)>() == id)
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
        auto id = Id{};
        if (auto * itemPtr = this->item(currentRow(), 0); itemPtr)
        {
            id = itemPtr->data(Qt::DisplayRole).value<decltype(id)>();
        }

        return id;
    }

    template <typename... T>
    auto getColValues(T... cols)
    {
        ChoiceItem::Variants res;

        const auto allValid = ((static_cast<int>(cols) >= 0 && static_cast<int>(cols) < this->columnCount()) && ...);
        if (!allValid)
        {
            return res;
        }

        res.reserve(this->rowCount());
        for (auto row : boost::irange(0, this->rowCount()))
        {
            decltype(res)::value_type value;

            if (auto * item = this->item(row, 0); item)
            {
                value.first = item->data(Qt::UserRole).value<decltype(value.first)>();
            }
            else
            {
                qCritical("getColValues: Item at row %d, column 0 is nullptr!", row);
                return res;
            }

            QStringList texts;
            auto appendText = [this, row, &texts](auto col) {
                if (auto* item = this->item(row, col); item)
                {
                    texts.append(item->text());
                }
            };

            (appendText(cols), ...);
            value.second = texts.join(" ");

            res.append(std::move(value));
        }
        boost::sort(res, [](const auto & a, const auto & b) { return a.first < b.first; });
        return res;
    }

signals:
    void putOnTopRequested();

public slots:
    void search(const QString & str, bool forward)
    {
        if (str.isEmpty() || !rowCount())
        {
            return;
        }

        const auto rows = selectedItems();
        const auto selectedRow = !rows.isEmpty() ? rows.first()->row() : (forward ? rowCount() - 1 : 0);
        const auto rowIndices = utils::makeCircularIndices(rowCount(), selectedRow, forward);

        for (const auto & row : rowIndices)
        {
            if (isRowContains(row, str))
            {
                selectRow(row);
                return;
            }
        }

        flash();
        clearSelection();
        setCurrentItem(nullptr);
        return;
    }

    void flash()
    {
        this->setStyleSheet("QTableWidget { border: 1px solid #ff0000; }");
        QTimer::singleShot(300, this, [this]{ this->setStyleSheet(""); });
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
        if (row < 0 || row >= rowCount() || isRowHidden(row))
        {
            return false;
        }

        for (auto col : boost::irange(0, columnCount()))
        {
            if (!isColumnHidden(col) && item(row, col)->text().contains(str, Qt::CaseSensitivity::CaseInsensitive))
            {
                return true;
            }
        }

        return false;
    }
};

}