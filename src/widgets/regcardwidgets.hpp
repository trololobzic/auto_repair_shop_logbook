#pragma once

#include <QDialog>
#include <QEvent>
#include <QLineEdit>
#include <QTextEdit>
#include <QLabel>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QString>
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QFileDialog>
#include <QHeaderView>
#include <QSizePolicy>
#include <QTableWidget>
#include <QImageReader>

#include "common/extern_editor.hpp"
#include "db/types.hpp"
#include "photoview/photoviewdialog.hpp"

namespace arsl
{

class RegCardWidgetBase : public QWidget
{
    Q_OBJECT

public:
    using QWidget::QWidget;
    virtual ~RegCardWidgetBase() = default;
    virtual QVariant getFieldValue() const = 0;

    template<typename T>
    void setLabelWidth(T width)
    {
        if (m_label)
        {
            m_label->setFixedWidth(width);
        }
    }

    auto getLabelWidth() const
    {
        if (m_label)
        {
            QFontMetrics metrics(m_label->font());
            return metrics.horizontalAdvance(m_label->text()) + 10;
        }
        return 0;
    }

protected:
    QHBoxLayout * m_layout = nullptr;
    QLabel * m_label = nullptr;
};


struct SimpleInputFieldWidget : public RegCardWidgetBase
{
    SimpleInputFieldWidget(QString labelText, const QVariant & value, QWidget * parent = nullptr)
        : RegCardWidgetBase(parent)
    {
        m_layout = new QHBoxLayout(this);
        m_layout->setMargin(0);

        m_label = new QLabel(std::move(labelText), this);
        m_layout->addWidget(m_label);

        m_lineEdit = new QLineEdit(value.toString(), this);
        m_lineEdit->setMinimumWidth(300);
        m_layout->addWidget(m_lineEdit);

        setMaximumHeight(m_lineEdit->sizeHint().height());
    }

    QVariant getFieldValue() const override
    {
        return m_lineEdit->text();
    }

protected:
    QLineEdit * m_lineEdit;
};


struct ReadOnlyFieldWidget : public SimpleInputFieldWidget
{
    ReadOnlyFieldWidget(QString label, const QVariant & value, QWidget * parent = nullptr) :
        SimpleInputFieldWidget(std::move(label), value, parent)
    {
        this->m_lineEdit->setEnabled(false);
    }
};


struct MultilineInputFieldWidget : public RegCardWidgetBase
{
    MultilineInputFieldWidget(QString labelText, const QVariant & value, QWidget * parent = nullptr)
        : RegCardWidgetBase(parent)
    {
        QSizePolicy policy = sizePolicy();
        policy.setVerticalPolicy(QSizePolicy::Expanding);
        policy.setVerticalStretch(1);
        setSizePolicy(policy);

        m_layout = new QHBoxLayout(this);
        m_layout->setMargin(0);

        auto * labelLayout = new QVBoxLayout();
        m_label = new QLabel(std::move(labelText), this);
        //m_label->setMinimumWidth(m_labelMinSize);
        labelLayout->addWidget(m_label);
        labelLayout->addStretch();
        m_layout->addLayout(labelLayout);

        m_textEdit = new QPlainTextEdit(value.toString(), this);
        m_layout->addWidget(m_textEdit);

        setMinimumHeight(heightInPixels(4));
        //setMaximumHeight(heightInPixels(20));
    }

    QVariant getFieldValue() const override
    {
        return m_textEdit->toPlainText();
    }

private:
    quint32 heightInPixels(quint32 lines) const
    {
        QFontMetrics fm(m_textEdit->font());
        auto lineHeight = fm.lineSpacing();
        auto margins = m_textEdit->contentsMargins().top() + m_textEdit->contentsMargins().bottom();
        return (lines * lineHeight) + margins + 4;
    }

    QPlainTextEdit * m_textEdit;
};

struct ChoiceFieldWidget : public RegCardWidgetBase
{
    Q_DECLARE_TR_FUNCTIONS(ChoiceFieldWidget)

public:
    ChoiceFieldWidget(QString labelText, const QVariant & value, QWidget * parent = nullptr)
        : RegCardWidgetBase(parent)
    {
        m_layout = new QHBoxLayout(this);
        m_layout->setMargin(0); //TODO: maybe change to 'm_layout->setContentsMargins(0, 0, 0, 0);'

        m_label = new QLabel(std::move(labelText), this);
        m_layout->addWidget(m_label);

        m_comboBox = new QComboBox(this);
        m_comboBox->setMinimumWidth(300);

        m_comboBox->view()->setUpdatesEnabled(false);
        m_comboBox->addItem(tr("Not selected"), 0);

        auto choice = 0;
        if (value.canConvert<ChoiceItem>())
        {
            const auto & choiceData = *reinterpret_cast<const ChoiceItem*>(value.constData());
            choice = choiceData.choice;
            std::for_each(choiceData.variants.cbegin(), choiceData.variants.cend(),
                [this](const auto & pair){ this->m_comboBox->addItem(pair.second, QVariant::fromValue(pair.first)); });
        }
        else
        {
            qWarning() << "Unexpected value type. Expected ChoiceItem, got " << value.typeName();
        }

        m_comboBox->view()->setUpdatesEnabled(true);

        m_comboBox->setCurrentIndex(0);
        if (const auto selectedIndex = m_comboBox->findData(choice, Qt::ItemDataRole::UserRole); selectedIndex >= 0)
        {
            m_comboBox->setCurrentIndex(selectedIndex);
        }

        m_layout->addWidget(m_comboBox);
    }

    QVariant getFieldValue() const override
    {
        return m_comboBox->currentData(Qt::ItemDataRole::UserRole).toInt();
    }

protected:
    QComboBox * m_comboBox;
};

struct ReadOnlyCheckboxFieldWidget : public RegCardWidgetBase
{
    ReadOnlyCheckboxFieldWidget(QString labelText, const QVariant & value, QWidget * parent = nullptr)
        : RegCardWidgetBase(parent)
    {
        m_layout = new QHBoxLayout(this);
        m_layout->setMargin(0);

        m_label = new QLabel(std::move(labelText), this);
        m_layout->addWidget(m_label);

        m_checkbox = new QCheckBox(this);
        m_checkbox->setChecked(value.toBool());
        m_checkbox->setEnabled(false);
        m_layout->addWidget(m_checkbox);

        setMaximumHeight(m_checkbox->sizeHint().height());
    }

    QVariant getFieldValue() const override
    {
        return m_checkbox->isChecked();
    }

protected:
    QCheckBox * m_checkbox;
};

template <typename TAttachments>
struct AttachmentsManagerWidget : public RegCardWidgetBase
{
    explicit AttachmentsManagerWidget(const QString & labelText, TAttachments attachments, QWidget * parent = nullptr) :
        RegCardWidgetBase(parent), m_attachments(std::move(attachments))
    {
        QSizePolicy policy = sizePolicy();
        policy.setVerticalPolicy(QSizePolicy::Expanding);
        policy.setVerticalStretch(1);
        policy.setHorizontalPolicy(QSizePolicy::Expanding);
        policy.setHorizontalStretch(1);
        setSizePolicy(policy);

        m_layout = new QHBoxLayout(this);
        m_layout->setMargin(0);

        {
            auto * labelLayout = new QVBoxLayout();
            m_label = new QLabel(std::move(labelText), this);
            //m_label->setMinimumWidth(m_labelMinSize);
            labelLayout->addWidget(m_label);
            labelLayout->addStretch();
            m_layout->addLayout(labelLayout);
        }
        {
            auto headers = QStringList{qApp->translate("RegCardWidgetBase", "Id"),
                qApp->translate("RegCardWidgetBase", "Preview"),
                qApp->translate("RegCardWidgetBase", "File name"),
                qApp->translate("RegCardWidgetBase", "Description")};
            m_tableWidget = new QTableWidget(this);
            m_tableWidget->setColumnCount(headers.size());
            m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
            m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
            m_tableWidget->setSortingEnabled(false);
            m_tableWidget->hideColumn(0);
            m_tableWidget->setHorizontalHeaderLabels(headers);

            m_tableWidget->setIconSize(m_previewSize);
            m_tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
            m_tableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
            m_tableWidget->setColumnWidth(1, m_previewSize.width() + 10);
            m_tableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
            m_tableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
            m_tableWidget->verticalHeader()->setDefaultSectionSize(m_previewSize.height() + 10);

            connect(m_tableWidget, &QListWidget::doubleClicked, this, &AttachmentsManagerWidget::onOpenAttachment);

            m_layout->addWidget(m_tableWidget);
        }
        {
            auto * buttonsLayout = new QVBoxLayout();
            auto * buttonAdd = new QPushButton(qApp->translate("RegCardWidgetBase", "Add"), this);
            auto * buttonDel = new QPushButton(qApp->translate("RegCardWidgetBase", "Delete"), this);
            auto * buttonExport = new QPushButton(qApp->translate("RegCardWidgetBase", "Export"), this);
            buttonsLayout->addWidget(buttonAdd);
            buttonsLayout->addWidget(buttonDel);
            buttonsLayout->addWidget(buttonExport);
            buttonsLayout->addStretch();

            connect(buttonAdd, &QPushButton::clicked, this, &AttachmentsManagerWidget::onAddClicked);
            connect(buttonDel, &QPushButton::clicked, this, &AttachmentsManagerWidget::onDelClicked);
            connect(buttonExport, &QPushButton::clicked, this, &AttachmentsManagerWidget::onExportClicked);

            m_layout->addLayout(buttonsLayout);
        }

        std::for_each(m_attachments.cbegin(), m_attachments.cend(), [this](const auto & item){ this->addToTableWidget(item); });
    }

private:
    enum class PreviewType
    {
        Empty,
        SystemAppNeed,
        Photo
    };

    void addToTableWidget(const AttachmentItemBase & item)
    {
        const auto row = m_tableWidget->rowCount();
        m_tableWidget->insertRow(row);

        auto column = 0;
        //column 0
        {
            auto * idItem = new QTableWidgetItem(QString::number(item.id));
            idItem->setTextAlignment(Qt::AlignCenter);
            m_tableWidget->setItem(row, column++, idItem);
        }

        //column 1
        {
            PreviewType previewType = PreviewType::Empty;

            auto * previewItem = new QTableWidgetItem();
            if (!item.data.isEmpty())
            {
                previewType = PreviewType::SystemAppNeed;

                QBuffer buffer;
                buffer.setData(item.data);
                buffer.open(QIODevice::ReadOnly);

                QImageReader reader(&buffer);
                reader.setAutoTransform(true); //auto rotate photo according to phone EXIF-tags

                if (reader.canRead())
                {
                    if (QSize origSize = reader.size(); origSize.isValid())
                    {
                        reader.setScaledSize(origSize.scaled(m_previewSize, Qt::KeepAspectRatio));
                    }
                    if (QImage img = reader.read(); !img.isNull())
                    {
                        previewType = PreviewType::Photo;
                        previewItem->setIcon(QIcon(QPixmap::fromImage(img)));
                    }
                }
            }

            switch(previewType)
            {
                case PreviewType::Empty:
                {
                    QPixmap pixmap(":/icons/preview-empty.png");
                    if (!pixmap.isNull())
                    {
                        QPixmap scaledPixmap = pixmap.scaled(m_previewSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                        previewItem->setIcon(QIcon(scaledPixmap));
                    }
                }
                break;

                case PreviewType::SystemAppNeed:
                {
                    QPixmap pixmap(":/icons/preview-system.png");
                    if (!pixmap.isNull())
                    {
                        QPixmap scaledPixmap = pixmap.scaled(m_previewSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                        previewItem->setIcon(QIcon(scaledPixmap));
                    }
                }
                break;

                default:
                    break;
            }

            previewItem->setTextAlignment(Qt::AlignCenter);
            previewItem->setData(Qt::UserRole, static_cast<int>(previewType));

            Qt::ItemFlags flags = previewItem->flags();
            previewItem->setFlags(flags & ~Qt::ItemIsEditable);
            m_tableWidget->setItem(row, column++, previewItem);
        }

        //column 2
        {
            auto * fileNameItem = new QTableWidgetItem(item.fileName);
            m_tableWidget->setItem(row, column++, fileNameItem);
        }

        //column 3
        {
            auto * descItem = new QTableWidgetItem(item.description);
            m_tableWidget->setItem(row, column++, descItem);
        }

    }

    void onAddClicked()
    {
        auto filePath = QFileDialog::getOpenFileName(this, qApp->translate("RegCardWidgetBase", "Open"), QDir::homePath(), qApp->translate("RegCardWidgetBase", "All Files (*)"));
        if (filePath.isEmpty()) return;

        if (QFile file(filePath); file.open(QIODevice::ReadOnly))
        {
            typename TAttachments::value_type newItem;
            newItem.id = 0;
            newItem.fkId = 0;
            newItem.fileName= QFileInfo(filePath).fileName();
            newItem.description = qApp->translate("RegCardWidgetBase", "Add description");
            newItem.data = file.readAll();

            m_attachments.append(newItem);
            addToTableWidget(newItem);
        }
    }

    void onDelClicked()
    {
        for (auto externEditor : m_externEditors)
        {
            delete externEditor;
        }
        m_externEditors.clear();

        if (const auto currentRow = m_tableWidget->currentRow(); currentRow >= 0)
        {
            m_attachments.removeAt(currentRow);
            m_tableWidget->removeRow(currentRow);
        }
    }

    void onExportClicked()
    {
        if (const auto currentRow = m_tableWidget->currentRow(); currentRow >= 0)
        {
            const auto filePath = QFileDialog::getSaveFileName(this, qApp->translate("RegCardWidgetBase", "Save"),
                                                                    QDir::homePath() + "/" + m_attachments[currentRow].fileName,
                                                                    qApp->translate("RegCardWidgetBase", "All Files (*)"));
            if (!filePath.isEmpty())
            {
                if (QFile file(filePath); file.open(QIODevice::WriteOnly | QIODevice::Truncate))
                {
                    file.write(m_attachments[currentRow].data);
                }
            }
        }
    }

    void onOpenAttachment()
    {
        const auto currentRow = m_tableWidget->currentRow();
        const auto currentColumn = m_tableWidget->currentColumn();

        if (currentRow >= 0 && currentColumn >= 0 && currentColumn <= 1)
        {
            if (auto * item = m_tableWidget->item(currentRow, currentColumn); item)
            {
                switch(static_cast<PreviewType>(item->data(Qt::UserRole).toInt()))
                {
                    case PreviewType::Photo:
                    {
                        PhotoViewDialog dialog(m_attachments[currentRow].data, m_attachments[currentRow].description, this);
                        dialog.exec();
                    }
                    break;

                    case PreviewType::SystemAppNeed:
                    case PreviewType::Empty:
                    {
                        m_externEditors.push_back(new ExternEditor(this));

                        connect(m_externEditors.last(), &ExternEditor::dataModified, this, [this, currentRow](const QString & fileName, const QByteArray & newData){
                            if (currentRow < this->m_attachments.size() && fileName == m_attachments[currentRow].fileName)
                            {
                                m_attachments[currentRow].data = newData;
                            }
                        });

                        m_externEditors.last()->openData(m_attachments[currentRow].data, m_attachments[currentRow].fileName);
                    }
                    break;
                }
            }
        }
    }

    QVariant getFieldValue() const override
    {
        auto row = 0;
        for (auto & attachment : m_attachments)
        {
            attachment.fileName    = m_tableWidget->item(row, 2)->data(Qt::DisplayRole).toString();
            attachment.description = m_tableWidget->item(row, 3)->data(Qt::DisplayRole).toString();
            row++;
        }
        return QVariant::fromValue(m_attachments);
    }

    const QSize m_previewSize = QSize(100, 100);
    mutable TAttachments m_attachments;
    QTableWidget * m_tableWidget = nullptr;
    QVector<ExternEditor *> m_externEditors;
};


}
