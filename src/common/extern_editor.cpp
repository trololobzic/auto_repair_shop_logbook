#include "extern_editor.hpp"

#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QFileInfo>
#include <QDebug>

namespace arsl
{

ExternEditor::ExternEditor(QObject * parent) :
    QObject(parent)
{
    m_watcher = new QFileSystemWatcher(this);
    m_debounceTimer = new QTimer(this);

    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(500);

    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, &ExternEditor::onFileChanged);
    connect(m_debounceTimer, &QTimer::timeout, this, &ExternEditor::checkAndReadFile);
}

void ExternEditor::openData(const QByteArray & rawData, const QString & fileName)
{
    m_fileName = fileName;
    if (!m_tempDir.isValid())
    {
        qDebug() << "Temp dir is invalid";
        return;
    }

    m_filePath = m_tempDir.filePath(fileName);

    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly))
    {
        qDebug() << "Can not fill temp file";
        return;
    }

    file.write(rawData);
    file.close();

    m_lastModified = QFileInfo(m_filePath).lastModified();
    m_watcher->addPath(m_filePath);

    QDesktopServices::openUrl(QUrl::fromLocalFile(m_filePath));
}

void ExternEditor::onFileChanged(const QString & path)
{
    m_debounceTimer->start();

    //MS Word on saving file remove it and write again
    //QFileSystemWatcher may lost the file
    if (!m_watcher->files().contains(path) && QFile::exists(path))
    {
        m_watcher->addPath(path);
    }
}

void ExternEditor::checkAndReadFile()
{
    QFileInfo info(m_filePath);
    if (!info.exists())
    {
        return;
    }

    if (!m_watcher->files().contains(m_filePath))
    {
        m_watcher->addPath(m_filePath);
    }

    if (info.lastModified() == m_lastModified)
    {
        return;
    }
    m_lastModified = info.lastModified();

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        m_debounceTimer->start(); //File still busy. Tray again later
        return;
    }

    QByteArray newData = file.readAll();
    file.close();

    emit dataModified(m_fileName, newData);
}

}