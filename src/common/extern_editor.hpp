#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QTemporaryDir>
#include <QFileSystemWatcher>
#include <QTimer>
#include <QDateTime>

namespace arsl
{

class ExternEditor : public QObject
{
    Q_OBJECT

public:
    explicit ExternEditor(QObject * parent = nullptr);
    void openData(const QByteArray & rawData, const QString & fileName);

signals:
    void dataModified(const QString & fileName, const QByteArray & newData);

private slots:
    void onFileChanged(const QString & path);
    void checkAndReadFile();

private:
    QString m_fileName;
    QTemporaryDir m_tempDir;
    QFileSystemWatcher * m_watcher = nullptr;
    QTimer * m_debounceTimer = nullptr;
    QString m_filePath;
    QDateTime m_lastModified;
};

}