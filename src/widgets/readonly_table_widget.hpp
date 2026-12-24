#pragma once
#include <QTableWidget>
#include <QHeaderView>
#include <QStringList>
#include <QPainter>

#include <optional>

#include <boost/range/algorithm/sort.hpp>

#include "db/types.hpp"
#include "common/utils.hpp"

namespace arsl
{

class TableBorderOverlay : public QWidget
{
public:
    explicit TableBorderOverlay(QWidget * parent);
    void setBorderColor(const QColor & color);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;

private:
    void updateMask();

    static constexpr int m_penWidth = 2;
    QColor m_color;
};

class ReadOnlyTableWidget : public QTableWidget
{
    Q_OBJECT

    using Base = QTableWidget;
    using Base::Base;

    enum class DecoratorType;

public:
    template<typename TStrings>
    ReadOnlyTableWidget(const TStrings & columns, QWidget * parent = nullptr);

    template<typename TContainer>
    void fill(const TContainer & container, qint64 recommendedSelection = 0);

    template <typename... T>
    auto getColValuesInRow(int row, T... cols);

    template <typename... T>
    auto getColValues(T... cols);

    void selectRowById(Id id, int columnIdx = 0);
    Id getIdInSelectedRow();

public slots:
    void search(const QString & str, bool forward);
    void setFilter(Id id, Size serviceCol);
    void removeFilter();
    void flash();

protected:
    void mousePressEvent(QMouseEvent * event) final;
    void resizeEvent(QResizeEvent *event) final;
    void setDecorator(DecoratorType type);
    bool isRowContains(int row, const QString & str) const;

    template<typename T>
    void setItem(int row, int col, T data, std::optional<QColor> color = std::nullopt);

signals:
    void putOnTopRequested();
    void redrawUiRequested();

private:
    enum class DecoratorType
    {
        none,
        not_found,
        filtered,

        size
    };

    struct
    {
        bool is_filtered{};
        Id foreighnId{};
        Size serviceCol{};
    }
    _m_filter;

    TableBorderOverlay * m_borderOverlay = nullptr;
};


template<typename TStrings>
inline ReadOnlyTableWidget::ReadOnlyTableWidget(const TStrings & columns, QWidget * parent) :
    Base(parent)
{
    Base::setColumnCount(static_cast<int>(columns.size()));
    Base::setShowGrid(true);
    Base::setSelectionMode(QAbstractItemView::SingleSelection);
    Base::setSelectionBehavior(QAbstractItemView::SelectRows);
    Base::setSortingEnabled(true);

    Base::horizontalHeader()->setHighlightSections(false);
    Base::horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    //Base::horizontalHeader()->setStretchLastSection(true);
    Base::horizontalHeader()->setSortIndicator(0, Qt::SortOrder::AscendingOrder);
    Base::horizontalHeader()->setSortIndicatorShown(true);
    Base::setHorizontalHeaderLabels(utils::toQStringList(columns));

    m_borderOverlay = new TableBorderOverlay(this);
    m_borderOverlay->hide();
}

template<typename TContainer>
inline void ReadOnlyTableWidget::fill(const TContainer & container, qint64 recommendedSelection)
{
    const auto currentSelectedId = getIdInSelectedRow();

    Base::blockSignals(true);
    Base::setRowCount(0); //clear content
    Base::setSortingEnabled(false); //disable sorting due incorrect filling

    auto row = 0;
    for (const auto & owner : qAsConst(container))
    {
        auto col = 0;
        Base::insertRow(row);
        boost::hana::for_each(boost::hana::members(owner), [this, row, &col](const auto & field){ this->setItem(row, col++, field); });
        row++;
    }

    for (auto col : boost::irange(0, Base::columnCount()))
    {
        Base::showColumn(col);
        if (col < TContainer::value_type::servicesColumns())
        {
            Base::hideColumn(col);
        }
    }

    if (_m_filter.is_filtered)
    {
        setFilter(_m_filter.foreighnId, _m_filter.serviceCol);
    }

    Base::setSortingEnabled(true);
    Base::resizeColumnsToContents();

    Base::setCurrentItem(nullptr); //remove focus
    Base::blockSignals(false);

    if (recommendedSelection)
    {
        emit putOnTopRequested();
        selectRowById(recommendedSelection);
    }
    else if (currentSelectedId)
    {
        selectRowById(currentSelectedId);
    }

    connect(this, &QTableWidget::itemSelectionChanged, this, &ReadOnlyTableWidget::redrawUiRequested);
}

template <typename... T>
inline auto ReadOnlyTableWidget::getColValuesInRow(int row, T... cols)
{
    QStringList texts;
    auto appendText = [this, row, &texts](auto col){
        if (auto * item = this->item(row, static_cast<int>(col)); item)
        {
            texts.append(item->text());
        }
    };

    (appendText(cols), ...);
    return texts.join(" ");
}

template <typename... T>
inline auto ReadOnlyTableWidget::getColValues(T... cols)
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

        value.second = getColValuesInRow(row, cols...);
        res.append(std::move(value));

    }
    boost::sort(res, [](const auto & a, const auto & b){ return a.first < b.first; });
    return res;
}

template<typename T>
inline void ReadOnlyTableWidget::setItem(int row, int col, T data, std::optional<QColor> color)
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

}