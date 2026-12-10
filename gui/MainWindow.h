#pragma once

#include "CompressionWorker.h"

#include <QMainWindow>
#include <QThread>

class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QRadioButton;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

signals:
    void startProcessing(OperationMode mode,
                         const QString& inputPath,
                         const QString& outputPath);

private slots:
    void onModeChanged();
    void onBrowseInput();
    void onBrowseOutput();
    void onInputPathChanged(const QString& text);
    void onRunClicked();
    void onWorkerFinished(const CompressionResult& result);

private:
    void setupUi();
    void applyStyles();
    void updateModeUi();
    void setRunningState(bool running);
    void resetMetrics();
    void updateMetrics(const CompressionResult& result);
    void setStatus(const QString& message, const QString& stateTag);
    QString suggestOutputPath(const QString& inputPath, OperationMode mode) const;
    OperationMode currentMode() const;

    static QString formatSize(quint64 bytes);

    QRadioButton* m_compressRadio = nullptr;
    QRadioButton* m_decompressRadio = nullptr;

    QLineEdit* m_inputEdit = nullptr;
    QPushButton* m_browseInputBtn = nullptr;

    QLineEdit* m_outputEdit = nullptr;
    QPushButton* m_browseOutputBtn = nullptr;

    QPushButton* m_runBtn = nullptr;

    QProgressBar* m_progressBar = nullptr;
    QLabel* m_statusLabel = nullptr;

    QLabel* m_originalSizeValue = nullptr;
    QLabel* m_compressedSizeValue = nullptr;
    QLabel* m_ratioValue = nullptr;
    QLabel* m_spaceSavedValue = nullptr;

    QThread m_workerThread;
    CompressionWorker* m_worker = nullptr;
    bool m_isRunning = false;
    bool m_outputManuallyEdited = false;
};
