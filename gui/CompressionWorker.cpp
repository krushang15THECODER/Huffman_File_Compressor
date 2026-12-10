#include "CompressionWorker.h"
#include "HuffmanCompressor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <exception>
#include <iostream>
#include <sstream>
#include <streambuf>
#include <string>

namespace
{

class CoutRedirectGuard
{
public:
    explicit CoutRedirectGuard(std::ostringstream& target)
        : m_oldBuf(std::cout.rdbuf(target.rdbuf()))
    {
    }

    ~CoutRedirectGuard()
    {
        std::cout.rdbuf(m_oldBuf);
    }

    CoutRedirectGuard(const CoutRedirectGuard&) = delete;
    CoutRedirectGuard& operator=(const CoutRedirectGuard&) = delete;

private:
    std::streambuf* m_oldBuf = nullptr;
};

QString extractFirstMeaningfulLine(const QString& text)
{
    const QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    for (const QString& line : lines)
    {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty())
            return trimmed;
    }
    return QString();
}

} // namespace

CompressionWorker::CompressionWorker(QObject* parent)
    : QObject(parent)
{
}

bool CompressionWorker::validatePaths(const QString& inputPath,
                                      const QString& outputPath,
                                      QString& errorMessage)
{
    const QString trimmedIn = inputPath.trimmed();
    const QString trimmedOut = outputPath.trimmed();

    if (trimmedIn.isEmpty())
    {
        errorMessage = QStringLiteral("Please select an input file.");
        return false;
    }

    if (trimmedOut.isEmpty())
    {
        errorMessage = QStringLiteral("Please select an output file location.");
        return false;
    }

    const QFileInfo inInfo(trimmedIn);
    if (!inInfo.exists())
    {
        errorMessage = QStringLiteral("Input file does not exist.");
        return false;
    }

    if (!inInfo.isFile())
    {
        errorMessage = QStringLiteral("Input path must point to a file, not a directory.");
        return false;
    }

    if (!inInfo.isReadable())
    {
        errorMessage = QStringLiteral("Input file is not readable.");
        return false;
    }

    const QFileInfo outInfo(trimmedOut);
    if (outInfo.exists() && outInfo.isDir())
    {
        errorMessage = QStringLiteral("Output path points to a directory. Please specify a file name.");
        return false;
    }

    const QFileInfo parentDir(outInfo.absolutePath());
    if (!parentDir.exists() || !parentDir.isDir())
    {
        errorMessage = QStringLiteral("Output directory does not exist.");
        return false;
    }

#ifdef Q_OS_WIN
    constexpr Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
#else
    constexpr Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
#endif

    const QString cleanIn = QDir::cleanPath(inInfo.absoluteFilePath());
    const QString cleanOut = QDir::cleanPath(outInfo.absoluteFilePath());
    if (QString::compare(cleanIn, cleanOut, pathCase) == 0)
    {
        errorMessage = QStringLiteral("Input and output file paths cannot be identical.");
        return false;
    }

    if (outInfo.exists())
    {
        const QString canonIn = inInfo.canonicalFilePath();
        const QString canonOut = outInfo.canonicalFilePath();
        if (!canonIn.isEmpty() && !canonOut.isEmpty() &&
            QString::compare(canonIn, canonOut, pathCase) == 0)
        {
            errorMessage = QStringLiteral("Input and output file paths cannot be identical.");
            return false;
        }
    }

    return true;
}

void CompressionWorker::process(OperationMode mode,
                                const QString& inputPath,
                                const QString& outputPath)
{
    CompressionResult result;
    result.mode = mode;
    result.inputPath = inputPath.trimmed();
    result.outputPath = outputPath.trimmed();

    QString validationError;
    if (!validatePaths(result.inputPath, result.outputPath, validationError))
    {
        result.success = false;
        result.statusMessage = validationError;
        emit finished(result);
        return;
    }

    const QFileInfo inInfo(result.inputPath);
    result.inputSize = static_cast<quint64>(inInfo.size());

    const std::string nativeIn = QFile::encodeName(result.inputPath).toStdString();
    const std::string nativeOut = QFile::encodeName(result.outputPath).toStdString();

    std::ostringstream capturedCout;
    bool engineOk = false;

    try
    {
        CoutRedirectGuard guard(capturedCout);
        if (mode == OperationMode::Compress)
        {
            engineOk = huffman::compressFile(nativeIn, nativeOut);
        }
        else
        {
            engineOk = huffman::decompressFile(nativeIn, nativeOut);
        }
    }
    catch (const std::exception& ex)
    {
        result.success = false;
        result.engineLog = QString::fromStdString(capturedCout.str()).trimmed();
        result.statusMessage = QStringLiteral("Unexpected error: %1").arg(QString::fromUtf8(ex.what()));
        emit finished(result);
        return;
    }
    catch (...)
    {
        result.success = false;
        result.engineLog = QString::fromStdString(capturedCout.str()).trimmed();
        result.statusMessage = QStringLiteral("An unknown error occurred during processing.");
        emit finished(result);
        return;
    }

    result.engineLog = QString::fromStdString(capturedCout.str()).trimmed();
    result.success = engineOk;

    if (engineOk)
    {
        QFileInfo outInfo(result.outputPath);
        outInfo.refresh();
        if (outInfo.exists() && outInfo.isFile())
        {
            result.outputSize = static_cast<quint64>(outInfo.size());
        }

        result.statusMessage = (mode == OperationMode::Compress)
            ? QStringLiteral("Compression completed successfully.")
            : QStringLiteral("Decompression completed successfully.");
    }
    else
    {
        const QString engineReason = extractFirstMeaningfulLine(result.engineLog);
        result.statusMessage = engineReason.isEmpty()
            ? QStringLiteral("Operation failed.")
            : engineReason;
    }

    emit finished(result);
}
