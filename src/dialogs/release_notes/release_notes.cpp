#include <QDialogButtonBox>
#include <QPushButton>

#include "release_notes.hpp"

namespace arsl
{
    ReleaseNotesDialog::ReleaseNotesDialog(const QString & content, QWidget * parent)
        : QDialog(parent)
    {
        setWindowTitle(tr("Release Notes"));
        resize(640, 480);

        setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

        auto * layout = new QVBoxLayout(this);
        auto * textBrowser = new QTextBrowser(this);
        textBrowser->setOpenExternalLinks(true);
        textBrowser->setHtml(content);

        auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
        connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::accept);

        layout->addWidget(textBrowser);
        layout->addWidget(buttonBox);
    }
}