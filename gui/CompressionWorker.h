#pragma once

#include <QMetaType>
#include <QObject>
#include <QString>

enum class OperationMode
{
    Compress,
    Decompress
};

struct CompressionResult
{
    bool success = false;
    OperationMode mode = OperationMode::Compress;
    QString inputPath;
    QString outputPath;
    quint64 inputSize = 0;
    quint64 outputSize = 0;
    QString statusMessage;
    QString engineLog;
};

Q_DECLARE_METATYPE(OperationMode)
Q_DECLARE_METATYPE(CompressionResult)

class CompressionWorker : public QObject
{
    Q_OBJECT

public:
    explicit CompressionWorker(QObject* parent = nullptr);

    static bool validatePaths(const QString& inputPath,
                              const QString& outputPath,
                              QString& errorMessage);

public slots:
    void process(OperationMode mode,
                 const QString& inputPath,
                 const QString& outputPath);

signals:
    void finished(const CompressionResult& result);
};
