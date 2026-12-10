#include "MainWindow.h"

#include <QButtonGroup>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QStyle>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    qRegisterMetaType<OperationMode>("OperationMode");
    qRegisterMetaType<CompressionResult>("CompressionResult");

    setupUi();
    applyStyles();
    updateModeUi();
    resetMetrics();
    setStatus(QStringLiteral("Ready. Select an input file and output location."),
              QStringLiteral("idle"));

    m_worker = new CompressionWorker();
    m_worker->moveToThread(&m_workerThread);

    connect(&m_workerThread, &QThread::finished,
            m_worker, &QObject::deleteLater);
    connect(this, &MainWindow::startProcessing,
            m_worker, &CompressionWorker::process);
    connect(m_worker, &CompressionWorker::finished,
            this, &MainWindow::onWorkerFinished);

    m_workerThread.start();
}

MainWindow::~MainWindow()
{
    m_workerThread.quit();
    m_workerThread.wait();
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Huffman File Compressor"));
    setMinimumSize(620, 480);
    resize(660, 510);

    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(24, 22, 24, 22);
    rootLayout->setSpacing(16);

    // Header
    auto* titleLabel = new QLabel(QStringLiteral("Huffman File Compressor"), central);
    titleLabel->setObjectName(QStringLiteral("titleLabel"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Lossless file compression and decompression using Huffman coding (.huf)"),
        central);
    subtitleLabel->setObjectName(QStringLiteral("subtitleLabel"));

    auto* headerLayout = new QVBoxLayout();
    headerLayout->setSpacing(3);
    headerLayout->addWidget(titleLabel);
    headerLayout->addWidget(subtitleLabel);
    rootLayout->addLayout(headerLayout);

    // Operation mode selector
    auto* modeCard = new QFrame(central);
    modeCard->setObjectName(QStringLiteral("card"));
    auto* modeLayout = new QHBoxLayout(modeCard);
    modeLayout->setContentsMargins(16, 12, 16, 12);
    modeLayout->setSpacing(12);

    auto* modeTitle = new QLabel(QStringLiteral("Operation:"), modeCard);
    modeTitle->setObjectName(QStringLiteral("sectionLabel"));

    m_compressRadio = new QRadioButton(QStringLiteral("Compress File"), modeCard);
    m_decompressRadio = new QRadioButton(QStringLiteral("Decompress File"), modeCard);
    m_compressRadio->setChecked(true);

    auto* modeGroup = new QButtonGroup(this);
    modeGroup->addButton(m_compressRadio);
    modeGroup->addButton(m_decompressRadio);

    modeLayout->addWidget(modeTitle);
    modeLayout->addSpacing(8);
    modeLayout->addWidget(m_compressRadio);
    modeLayout->addWidget(m_decompressRadio);
    modeLayout->addStretch();
    rootLayout->addWidget(modeCard);

    // File selection card
    auto* fileCard = new QFrame(central);
    fileCard->setObjectName(QStringLiteral("card"));
    auto* fileGrid = new QGridLayout(fileCard);
    fileGrid->setContentsMargins(16, 14, 16, 14);
    fileGrid->setHorizontalSpacing(10);
    fileGrid->setVerticalSpacing(10);

    auto* inputLabel = new QLabel(QStringLiteral("Input File"), fileCard);
    inputLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_inputEdit = new QLineEdit(fileCard);
    m_inputEdit->setPlaceholderText(QStringLiteral("Choose a file to process..."));
    m_browseInputBtn = new QPushButton(QStringLiteral("Browse..."), fileCard);
    m_browseInputBtn->setObjectName(QStringLiteral("secondaryBtn"));

    auto* outputLabel = new QLabel(QStringLiteral("Output Location"), fileCard);
    outputLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_outputEdit = new QLineEdit(fileCard);
    m_outputEdit->setPlaceholderText(QStringLiteral("Choose destination file path..."));
    m_browseOutputBtn = new QPushButton(QStringLiteral("Save As..."), fileCard);
    m_browseOutputBtn->setObjectName(QStringLiteral("secondaryBtn"));

    fileGrid->addWidget(inputLabel, 0, 0);
    fileGrid->addWidget(m_inputEdit, 0, 1);
    fileGrid->addWidget(m_browseInputBtn, 0, 2);
    fileGrid->addWidget(outputLabel, 1, 0);
    fileGrid->addWidget(m_outputEdit, 1, 1);
    fileGrid->addWidget(m_browseOutputBtn, 1, 2);
    fileGrid->setColumnStretch(1, 1);
    rootLayout->addWidget(fileCard);

    // Primary action button
    m_runBtn = new QPushButton(QStringLiteral("Compress File"), central);
    m_runBtn->setObjectName(QStringLiteral("primaryBtn"));
    m_runBtn->setMinimumHeight(40);
    rootLayout->addWidget(m_runBtn);

    // Metrics card
    auto* metricsCard = new QFrame(central);
    metricsCard->setObjectName(QStringLiteral("card"));
    auto* metricsLayout = new QGridLayout(metricsCard);
    metricsLayout->setContentsMargins(16, 14, 16, 14);
    metricsLayout->setHorizontalSpacing(20);
    metricsLayout->setVerticalSpacing(10);

    auto makeMetricTitle = [metricsCard](const QString& text) {
        auto* lbl = new QLabel(text, metricsCard);
        lbl->setObjectName(QStringLiteral("metricTitle"));
        return lbl;
    };
    auto makeMetricValue = [metricsCard]() {
        auto* lbl = new QLabel(QStringLiteral("—"), metricsCard);
        lbl->setObjectName(QStringLiteral("metricValue"));
        return lbl;
    };

    m_originalSizeValue = makeMetricValue();
    m_compressedSizeValue = makeMetricValue();
    m_ratioValue = makeMetricValue();
    m_spaceSavedValue = makeMetricValue();

    metricsLayout->addWidget(makeMetricTitle(QStringLiteral("Original Size")), 0, 0);
    metricsLayout->addWidget(m_originalSizeValue, 1, 0);

    metricsLayout->addWidget(makeMetricTitle(QStringLiteral("Compressed Size")), 0, 1);
    metricsLayout->addWidget(m_compressedSizeValue, 1, 1);

    metricsLayout->addWidget(makeMetricTitle(QStringLiteral("Compression Ratio")), 0, 2);
    metricsLayout->addWidget(m_ratioValue, 1, 2);

    metricsLayout->addWidget(makeMetricTitle(QStringLiteral("Space Saved")), 0, 3);
    metricsLayout->addWidget(m_spaceSavedValue, 1, 3);

    rootLayout->addWidget(metricsCard);

    // Progress & Status
    auto* statusLayout = new QVBoxLayout();
    statusLayout->setSpacing(6);

    m_progressBar = new QProgressBar(central);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(8);

    m_statusLabel = new QLabel(central);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    m_statusLabel->setWordWrap(true);

    statusLayout->addWidget(m_progressBar);
    statusLayout->addWidget(m_statusLabel);
    rootLayout->addLayout(statusLayout);

    rootLayout->addStretch();

    // Connections
    connect(m_compressRadio, &QRadioButton::toggled,
            this, &MainWindow::onModeChanged);
    connect(m_browseInputBtn, &QPushButton::clicked,
            this, &MainWindow::onBrowseInput);
    connect(m_browseOutputBtn, &QPushButton::clicked,
            this, &MainWindow::onBrowseOutput);
    connect(m_inputEdit, &QLineEdit::textChanged,
            this, &MainWindow::onInputPathChanged);
    connect(m_outputEdit, &QLineEdit::textEdited, this, [this]() {
        m_outputManuallyEdited = true;
    });
    connect(m_runBtn, &QPushButton::clicked,
            this, &MainWindow::onRunClicked);
}

void MainWindow::applyStyles()
{
    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget {
            background-color: #F5F7FA;
            color: #1E293B;
            font-family: "Segoe UI", sans-serif;
            font-size: 13px;
        }
        QLabel#titleLabel {
            font-size: 20px;
            font-weight: 600;
            color: #0F172A;
        }
        QLabel#subtitleLabel {
            font-size: 12px;
            color: #64748B;
        }
        QFrame#card {
            background-color: #FFFFFF;
            border: 1px solid #E2E8F0;
            border-radius: 8px;
        }
        QLabel#sectionLabel, QLabel#fieldLabel {
            font-weight: 600;
            color: #334155;
        }
        QLineEdit {
            background-color: #F8FAFC;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 6px 10px;
            color: #0F172A;
        }
        QLineEdit:focus {
            border-color: #2563EB;
            background-color: #FFFFFF;
        }
        QLineEdit:disabled {
            background-color: #F1F5F9;
            color: #94A3B8;
        }
        QPushButton#primaryBtn {
            background-color: #2563EB;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            font-weight: 600;
            font-size: 14px;
            padding: 8px 16px;
        }
        QPushButton#primaryBtn:hover {
            background-color: #1D4ED8;
        }
        QPushButton#primaryBtn:pressed {
            background-color: #1E40AF;
        }
        QPushButton#primaryBtn:disabled {
            background-color: #93C5FD;
        }
        QPushButton#secondaryBtn {
            background-color: #F1F5F9;
            color: #1E293B;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 6px 12px;
            font-weight: 500;
        }
        QPushButton#secondaryBtn:hover {
            background-color: #E2E8F0;
        }
        QPushButton#secondaryBtn:disabled {
            color: #94A3B8;
        }
        QLabel#metricTitle {
            font-size: 11px;
            font-weight: 600;
            color: #64748B;
        }
        QLabel#metricValue {
            font-size: 14px;
            font-weight: 600;
            color: #0F172A;
        }
        QProgressBar {
            background-color: #E2E8F0;
            border: none;
            border-radius: 4px;
        }
        QProgressBar::chunk {
            background-color: #2563EB;
            border-radius: 4px;
        }
        QLabel#statusLabel {
            padding: 6px 10px;
            border-radius: 6px;
            font-size: 12px;
        }
        QLabel#statusLabel[state="idle"] {
            background-color: #EEF2F6;
            color: #475569;
        }
        QLabel#statusLabel[state="running"] {
            background-color: #EFF6FF;
            color: #1D4ED8;
        }
        QLabel#statusLabel[state="success"] {
            background-color: #ECFDF5;
            color: #047857;
        }
        QLabel#statusLabel[state="error"] {
            background-color: #FEF2F2;
            color: #B91C1C;
        }
    )"));
}

OperationMode MainWindow::currentMode() const
{
    return m_compressRadio->isChecked()
        ? OperationMode::Compress
        : OperationMode::Decompress;
}

void MainWindow::updateModeUi()
{
    const bool isCompress = (currentMode() == OperationMode::Compress);
    m_runBtn->setText(isCompress
        ? QStringLiteral("Compress File")
        : QStringLiteral("Decompress File"));
    m_inputEdit->setPlaceholderText(isCompress
        ? QStringLiteral("Select a file to compress...")
        : QStringLiteral("Select a .huf file to decompress..."));
    m_outputEdit->setPlaceholderText(isCompress
        ? QStringLiteral("Select destination .huf file...")
        : QStringLiteral("Select destination restored file..."));
}

void MainWindow::onModeChanged()
{
    updateModeUi();
    m_outputManuallyEdited = false;

    const QString inputPath = m_inputEdit->text().trimmed();
    if (!inputPath.isEmpty())
    {
        m_outputEdit->setText(suggestOutputPath(inputPath, currentMode()));
    }
    resetMetrics();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    setStatus(QStringLiteral("Ready."), QStringLiteral("idle"));
}

void MainWindow::onBrowseInput()
{
    const QString filter = (currentMode() == OperationMode::Compress)
        ? QStringLiteral("All Files (*.*)")
        : QStringLiteral("Huffman Files (*.huf);;All Files (*.*)");

    const QString selected = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Select Input File"),
        m_inputEdit->text(),
        filter);

    if (!selected.isEmpty())
    {
        m_outputManuallyEdited = false;
        m_inputEdit->setText(selected);
    }
}

void MainWindow::onBrowseOutput()
{
    const QString filter = (currentMode() == OperationMode::Compress)
        ? QStringLiteral("Huffman Files (*.huf);;All Files (*.*)")
        : QStringLiteral("All Files (*.*)");

    const QString initialPath = !m_outputEdit->text().trimmed().isEmpty()
        ? m_outputEdit->text().trimmed()
        : suggestOutputPath(m_inputEdit->text().trimmed(), currentMode());

    const QString selected = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Select Output Location"),
        initialPath,
        filter);

    if (!selected.isEmpty())
    {
        m_outputManuallyEdited = true;
        m_outputEdit->setText(selected);
    }
}

void MainWindow::onInputPathChanged(const QString& text)
{
    if (!m_outputManuallyEdited)
    {
        const QString trimmed = text.trimmed();
        m_outputEdit->setText(trimmed.isEmpty()
            ? QString()
            : suggestOutputPath(trimmed, currentMode()));
    }
}

QString MainWindow::suggestOutputPath(const QString& inputPath, OperationMode mode) const
{
    if (inputPath.isEmpty())
        return QString();

    const QFileInfo info(inputPath);
    if (mode == OperationMode::Compress)
    {
        return inputPath + QStringLiteral(".huf");
    }

    if (inputPath.endsWith(QStringLiteral(".huf"), Qt::CaseInsensitive))
    {
        QString stripped = inputPath.left(inputPath.size() - 4);
        if (QFileInfo::exists(stripped))
        {
            const QFileInfo sInfo(stripped);
            const QString base = sInfo.completeBaseName();
            const QString ext = sInfo.suffix();
            const QString dir = sInfo.absolutePath();
            return ext.isEmpty()
                ? QStringLiteral("%1/%2_decompressed").arg(dir, base)
                : QStringLiteral("%1/%2_decompressed.%3").arg(dir, base, ext);
        }
        return stripped;
    }

    const QString dir = info.absolutePath();
    const QString base = info.completeBaseName();
    const QString ext = info.suffix();
    return ext.isEmpty()
        ? QStringLiteral("%1/%2_decompressed").arg(dir, base)
        : QStringLiteral("%1/%2_decompressed.%3").arg(dir, base, ext);
}

void MainWindow::onRunClicked()
{
    if (m_isRunning)
        return;

    const QString inputPath = m_inputEdit->text().trimmed();
    const QString outputPath = m_outputEdit->text().trimmed();

    QString validationError;
    if (!CompressionWorker::validatePaths(inputPath, outputPath, validationError))
    {
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(0);
        setStatus(validationError, QStringLiteral("error"));
        QMessageBox::warning(this, QStringLiteral("Invalid Input"), validationError);
        return;
    }

    resetMetrics();
    setRunningState(true);
    m_progressBar->setRange(0, 0);
    setStatus(currentMode() == OperationMode::Compress
        ? QStringLiteral("Compressing file...")
        : QStringLiteral("Decompressing file..."),
        QStringLiteral("running"));

    emit startProcessing(currentMode(), inputPath, outputPath);
}

void MainWindow::onWorkerFinished(const CompressionResult& result)
{
    setRunningState(false);

    if (result.success)
    {
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(100);
        updateMetrics(result);
        setStatus(result.statusMessage, QStringLiteral("success"));
    }
    else
    {
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(0);
        setStatus(result.statusMessage, QStringLiteral("error"));
        QMessageBox::warning(this, QStringLiteral("Operation Failed"), result.statusMessage);
    }
}

void MainWindow::setRunningState(bool running)
{
    m_isRunning = running;
    m_compressRadio->setEnabled(!running);
    m_decompressRadio->setEnabled(!running);
    m_inputEdit->setEnabled(!running);
    m_browseInputBtn->setEnabled(!running);
    m_outputEdit->setEnabled(!running);
    m_browseOutputBtn->setEnabled(!running);
    m_runBtn->setEnabled(!running);
}

void MainWindow::resetMetrics()
{
    m_originalSizeValue->setText(QStringLiteral("—"));
    m_compressedSizeValue->setText(QStringLiteral("—"));
    m_ratioValue->setText(QStringLiteral("—"));
    m_spaceSavedValue->setText(QStringLiteral("—"));
}

void MainWindow::updateMetrics(const CompressionResult& result)
{
    const quint64 originalBytes = (result.mode == OperationMode::Compress)
        ? result.inputSize
        : result.outputSize;
    const quint64 compressedBytes = (result.mode == OperationMode::Compress)
        ? result.outputSize
        : result.inputSize;

    m_originalSizeValue->setText(formatSize(originalBytes));
    m_compressedSizeValue->setText(formatSize(compressedBytes));

    if (originalBytes == 0 || compressedBytes == 0)
    {
        m_ratioValue->setText(QStringLiteral("N/A"));
        m_spaceSavedValue->setText(QStringLiteral("0.0%"));
        return;
    }

    const double ratio = static_cast<double>(originalBytes) / static_cast<double>(compressedBytes);
    const double savedPct = (1.0 - static_cast<double>(compressedBytes) / static_cast<double>(originalBytes)) * 100.0;

    m_ratioValue->setText(QStringLiteral("%1 : 1").arg(ratio, 0, 'f', 2));
    m_spaceSavedValue->setText(QStringLiteral("%1%").arg(savedPct, 0, 'f', 1));
}

void MainWindow::setStatus(const QString& message, const QString& stateTag)
{
    m_statusLabel->setText(message);
    m_statusLabel->setProperty("state", stateTag);
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

QString MainWindow::formatSize(quint64 bytes)
{
    if (bytes < 1024)
    {
        return QStringLiteral("%1 B").arg(bytes);
    }
    if (bytes < 1024ULL * 1024ULL)
    {
        return QStringLiteral("%1 KB (%2 B)")
            .arg(static_cast<double>(bytes) / 1024.0, 0, 'f', 2)
            .arg(bytes);
    }
    if (bytes < 1024ULL * 1024ULL * 1024ULL)
    {
        return QStringLiteral("%1 MB (%2 B)")
            .arg(static_cast<double>(bytes) / (1024.0 * 1024.0), 0, 'f', 2)
            .arg(bytes);
    }
    return QStringLiteral("%1 GB (%2 B)")
        .arg(static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2)
        .arg(bytes);
}
