#include "piperttsrunner.h"
#include <QDebug>
#include <QAudioFormat>
#include <QCoreApplication>
#include <QFile>
#include <QDir>
#include <QThread>
#include <QMutex>
#include <QMutexLocker>
#include <auroraapp.h>
#include <piper/piper.hpp>

class SynthesisWorker : public QObject
{
    Q_OBJECT
public:
    explicit SynthesisWorker(QObject *parent = nullptr);
    ~SynthesisWorker();

    void setPaths(const QString &modelPath, const QString &configPath, const QString &espeakDataPath);

public slots:
    void doInitialize();
    void doSynthesize(QString text);

signals:
    void initializationFinished(bool success, QString error);
    void synthesisFinished(const QByteArray &audioData, int sampleRate);
    void synthesisError(const QString &error);

private:
    piper::PiperConfig m_config;
    piper::Voice m_voice;
    std::optional<piper::SpeakerId> m_speakerId;
    QMutex m_mutex;
    bool m_initialized = false;
    QString m_modelPath;
    QString m_configPath;
    QString m_espeakDataPath;
};

SynthesisWorker::SynthesisWorker(QObject *parent)
    : QObject(parent)
{
}

SynthesisWorker::~SynthesisWorker()
{
    QMutexLocker locker(&m_mutex);
    if (m_initialized) {
        piper::terminate(m_config);
        m_initialized = false;
    }
}

void SynthesisWorker::setPaths(const QString &modelPath, const QString &configPath, const QString &espeakDataPath)
{
    m_modelPath = modelPath;
    m_configPath = configPath;
    m_espeakDataPath = espeakDataPath;
}

void SynthesisWorker::doInitialize()
{
    QMutexLocker locker(&m_mutex);

    try {
        m_config.eSpeakDataPath = m_espeakDataPath.toStdString();
        m_config.useESpeak = true;

        piper::initialize(m_config);

        m_speakerId = std::nullopt;
        piper::loadVoice(m_config,
                         m_modelPath.toStdString(),
                         m_configPath.toStdString(),
                         m_voice,
                         m_speakerId);

        m_initialized = true;
        emit initializationFinished(true, QString());
    } catch (const std::exception &e) {
        emit initializationFinished(false, QString::fromStdString(e.what()));
    }
}

void SynthesisWorker::doSynthesize(QString text)
{
    QMutexLocker locker(&m_mutex);

    if (!m_initialized) {
        emit synthesisError(QCoreApplication::translate("PiperTtsRunner", "TTS not initialized"));
        return;
    }

    try {
        std::vector<int16_t> audioBuffer;
        piper::SynthesisResult result;

        piper::textToAudio(m_config, m_voice, text.toStdString(),
                           audioBuffer, result, nullptr);

        QByteArray audioData;
        audioData.append(reinterpret_cast<const char*>(audioBuffer.data()),
                         static_cast<int>(audioBuffer.size() * sizeof(int16_t)));

        emit synthesisFinished(audioData, m_voice.synthesisConfig.sampleRate);
    } catch (const std::exception &e) {
        emit synthesisError(QString::fromStdString(e.what()));
    }
}

PiperTtsRunner::PiperTtsRunner(QObject *parent)
    : QObject(parent)
{
    m_worker = new SynthesisWorker();
    m_worker->moveToThread(&m_workerThread);

    connect(m_worker, &SynthesisWorker::initializationFinished,
            this, &PiperTtsRunner::onInitializationFinished);
    connect(m_worker, &SynthesisWorker::synthesisFinished,
            this, &PiperTtsRunner::onSynthesisFinished);
    connect(m_worker, &SynthesisWorker::synthesisError,
            this, &PiperTtsRunner::onSynthesisError);

    m_workerThread.start();

    QString modelsDir = Aurora::Application::pathTo(QStringLiteral("models")).toLocalFile();
    QString modelPath = modelsDir + "/ru_RU-ruslan-medium.onnx";
    QString configPath = modelsDir + "/ru_RU-ruslan-medium.onnx.json";
    QString espeakDataPath = modelsDir + "/espeak-ng-data";

    if (!QFile::exists(modelPath)) {
        setStatusText(QCoreApplication::translate("PiperTtsRunner", "Voice model not found: %1").arg(modelPath));
        return;
    }
    if (!QFile::exists(configPath)) {
        setStatusText(QCoreApplication::translate("PiperTtsRunner", "Voice config not found: %1").arg(configPath));
        return;
    }
    if (!QDir(espeakDataPath).exists()) {
        setStatusText(QCoreApplication::translate("PiperTtsRunner", "eSpeak data not found: %1").arg(espeakDataPath));
        return;
    }

    m_worker->setPaths(modelPath, configPath, espeakDataPath);
    QMetaObject::invokeMethod(m_worker, "doInitialize", Qt::QueuedConnection);

    setStatusText(QCoreApplication::translate("PiperTtsRunner", "Loading voice model..."));
}

PiperTtsRunner::~PiperTtsRunner()
{
    m_workerThread.quit();
    m_workerThread.wait();
    delete m_worker;

    if (m_audioOutput) {
        m_audioOutput->stop();
        delete m_audioOutput;
    }
    delete m_audioBuffer;
}

void PiperTtsRunner::speak(const QString &text)
{
    if (!m_ready || m_speaking || text.isEmpty())
        return;

    setSpeaking(true);
    setStatusText(QCoreApplication::translate("PiperTtsRunner", "Synthesizing..."));

    QMetaObject::invokeMethod(m_worker, "doSynthesize", Qt::QueuedConnection,
                              Q_ARG(QString, text));
}

void PiperTtsRunner::onInitializationFinished(bool success, QString error)
{
    if (success) {
        setReady(true);
        setStatusText(QCoreApplication::translate("PiperTtsRunner", "Ready"));
    } else {
        if (!error.isEmpty())
            setStatusText(QCoreApplication::translate("PiperTtsRunner", "Failed: %1").arg(error));
        else
            setStatusText(QCoreApplication::translate("PiperTtsRunner", "Failed to load voice model"));
    }
}

void PiperTtsRunner::onSynthesisFinished(const QByteArray &audioData, int sampleRate)
{
    QAudioFormat format;
    format.setSampleRate(sampleRate);
    format.setChannelCount(1);
    format.setSampleSize(16);
    format.setCodec("audio/pcm");
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setSampleType(QAudioFormat::SignedInt);

    QAudioDeviceInfo info(QAudioDeviceInfo::defaultOutputDevice());
    if (!info.isFormatSupported(format)) {
        qWarning() << "Default format not supported, trying to use nearest";
        format = info.nearestFormat(format);
    }

    if (m_audioOutput) {
        m_audioOutput->stop();
        delete m_audioOutput;
        m_audioOutput = nullptr;
    }
    if (m_audioBuffer) {
        delete m_audioBuffer;
        m_audioBuffer = nullptr;
    }

    m_audioBuffer = new QBuffer();
    m_audioBuffer->setData(audioData);
    m_audioBuffer->open(QIODevice::ReadOnly);

    m_audioOutput = new QAudioOutput(format, this);
    connect(m_audioOutput, &QAudioOutput::stateChanged,
            this, &PiperTtsRunner::onAudioStateChanged);

    m_audioOutput->start(m_audioBuffer);
    setStatusText(QCoreApplication::translate("PiperTtsRunner", "Speaking..."));
}

void PiperTtsRunner::onSynthesisError(const QString &error)
{
    qWarning() << "Synthesis error:" << error;
    setSpeaking(false);
    setStatusText(QCoreApplication::translate("PiperTtsRunner", "Error: %1").arg(error));
}

void PiperTtsRunner::onAudioStateChanged(QAudio::State state)
{
    if (state == QAudio::IdleState || state == QAudio::StoppedState) {
        if (m_audioOutput) {
            m_audioOutput->stop();
            delete m_audioOutput;
            m_audioOutput = nullptr;
        }
        if (m_audioBuffer) {
            m_audioBuffer->close();
            delete m_audioBuffer;
            m_audioBuffer = nullptr;
        }
        setSpeaking(false);
        setStatusText(QCoreApplication::translate("PiperTtsRunner", "Ready"));
    }
}

void PiperTtsRunner::setReady(bool ready)
{
    if (m_ready != ready) {
        m_ready = ready;
        emit readyChanged();
    }
}

void PiperTtsRunner::setSpeaking(bool speaking)
{
    if (m_speaking != speaking) {
        m_speaking = speaking;
        emit speakingChanged();
    }
}

void PiperTtsRunner::setStatusText(const QString &text)
{
    if (m_statusText != text) {
        m_statusText = text;
        emit statusTextChanged();
    }
}

#include "piperttsrunner.moc"
