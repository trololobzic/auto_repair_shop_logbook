#include <QMouseEvent>

#include <boost/range/irange.hpp>
#include <boost/hana.hpp>

#include "readonly_table_widget.hpp"

namespace arsl
{

TableBorderOverlay::TableBorderOverlay(QWidget * parent) :
    QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setFocusPolicy(Qt::NoFocus);

}

void TableBorderOverlay::setBorderColor(const QColor & color)
{
    if (m_color == color) return;
    m_color = color;
    const bool show = m_color.isValid() && m_color.alpha() > 0;
    setVisible(show);
    if (show)
    {
        updateMask();
        raise();
        update();
    }
}

void TableBorderOverlay::paintEvent(QPaintEvent *)
{
    if (!m_color.isValid() || m_color.alpha() == 0) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    QPen pen(m_color, m_penWidth);
    pen.setJoinStyle(Qt::MiterJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    const int half = m_penWidth / 2;
    painter.drawRect(rect().adjusted(half, half, -half - (m_penWidth % 2), -half - (m_penWidth % 2)));
}

void TableBorderOverlay::resizeEvent(QResizeEvent * event)
{
    QWidget::resizeEvent(event);
    updateMask();
}

void TableBorderOverlay::updateMask()
{
    if (rect().isEmpty()) return;

    QRegion outer(rect());
    QRegion inner(rect().adjusted(m_penWidth, m_penWidth, -m_penWidth, -m_penWidth));
    setMask(outer.subtracted(inner));
}


void ReadOnlyTableWidget::selectRowById(Id id, int columnIdx)
{
    if (columnIdx >= Base::columnCount())
    {
        return;
    }

    const auto foundItems = this->findItems(QString::number(id), Qt::MatchExactly);
    for (const auto & item : foundItems)
    {
        if (item->column() == columnIdx && item->data(Qt::UserRole).value<decltype(id)>() == id)
        {
            auto targetRow = item->row();
            Base::clearSelection();
            Base::selectRow(targetRow);
            Base::scrollToItem(item, QAbstractItemView::PositionAtCenter);
            return;
        }
    }
}

Id ReadOnlyTableWidget::getIdInSelectedRow()
{
    auto id = Id{};
    if (auto * itemPtr = Base::item(currentRow(), 0); itemPtr)
    {
        id = itemPtr->data(Qt::DisplayRole).value<decltype(id)>();
    }

    return id;
}

void ReadOnlyTableWidget::search(const QString & str, bool forward)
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

    this->flash();
    Base::clearSelection();
    Base::setCurrentItem(nullptr);
    return;
}

void ReadOnlyTableWidget::setFilter(Id id, size_t serviceCol)
{
    _m_filter.is_filtered = true;
    _m_filter.foreighnId = id;
    _m_filter.serviceCol = serviceCol;

    for (auto row : boost::irange(0, Base::rowCount()))
    {
        if (Base::item(row, serviceCol)->text().toULong() != id)
        {
            Base::hideRow(row);
        }
    }
    setDecorator(DecoratorType::filtered);
    emit redrawUiRequested();
}

void ReadOnlyTableWidget::removeFilter()
{
    _m_filter.is_filtered = false;
    _m_filter.foreighnId = Id{};
    _m_filter.serviceCol = int{};

    for (auto row : boost::irange(0, Base::rowCount()))
    {
        if (Base::isRowHidden(row))
        {
            Base::showRow(row);
        }
    }
    setDecorator(DecoratorType::none);
    emit redrawUiRequested();
}

void ReadOnlyTableWidget::flash()
{
    setDecorator(DecoratorType::not_found);

    DecoratorType lastDecorator = DecoratorType::none;
    if (_m_filter.is_filtered)
    {
        lastDecorator = DecoratorType::filtered;
    }

    QTimer::singleShot(100, this, [this, lastDecorator]{ setDecorator(lastDecorator); });
}

void ReadOnlyTableWidget::mousePressEvent(QMouseEvent * event)
{
    if (auto index = indexAt(event->pos()); !index.isValid())
    {
        Base::clearSelection();
        Base::setCurrentItem(nullptr);
    }
    Base::mousePressEvent(event);
}

void ReadOnlyTableWidget::resizeEvent(QResizeEvent * event)
{
    QTableWidget::resizeEvent(event);
    if (m_borderOverlay)
    {
        m_borderOverlay->setGeometry(rect());
        m_borderOverlay->raise(); // always on top
    }
}

void ReadOnlyTableWidget::setDecorator(DecoratorType type)
{
    switch (type)
    {
        case DecoratorType::none:
            m_borderOverlay->setBorderColor(Qt::transparent);
            break;
        case DecoratorType::not_found:
            m_borderOverlay->setBorderColor(QColor("#ff0000"));
            break;
        case DecoratorType::filtered:
            m_borderOverlay->setBorderColor(QColor("#ffff00"));
            break;

        default:
            break;
    }
}

bool ReadOnlyTableWidget::isRowContains(int row, const QString & str) const
{
    if (row < 0 || row >= rowCount() || isRowHidden(row))
    {
        return false;
    }

    for (auto col : boost::irange(0, columnCount()))
    {
        if (!Base::isColumnHidden(col) && Base::item(row, col)->text().contains(str, Qt::CaseSensitivity::CaseInsensitive))
        {
            return true;
        }
    }

    return false;
}

}