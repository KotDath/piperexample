#ifndef PIPERTTSRUNNER_H
#define PIPERTTSRUNNER_H

#include <QObject>
#include <QThread>
#include <QAudioOutput>
#include <QBuffer>

class SynthesisWorker;

class PiperTtsRunner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isReady READ isReady NOTIFY readyChanged)
    Q_PROPERTY(bool isSpeaking READ isSpeaking NOTIFY speakingChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)

public:
    explicit PiperTtsRunner(QObject *parent = nullptr);
    ~PiperTtsRunner();

    bool isReady() const { return m_ready; }
    bool isSpeaking() const { return m_speaking; }
    QString statusText() const { return m_statusText; }

    Q_INVOKABLE void speak(const QString &text);

signals:
    void readyChanged();
    void speakingChanged();
    void statusTextChanged();

private slots:
    void onInitializationFinished(bool success, QString error);
    void onSynthesisFinished(const QByteArray &audioData, int sampleRate);
    void onSynthesisError(const QString &error);
    void onAudioStateChanged(QAudio::State state);

private:
    void setReady(bool ready);
    void setSpeaking(bool speaking);
    void setStatusText(const QString &text);

    QThread m_workerThread;
    SynthesisWorker *m_worker = nullptr;
    QAudioOutput *m_audioOutput = nullptr;
    QBuffer *m_audioBuffer = nullptr;
    bool m_ready = false;
    bool m_speaking = false;
    QString m_statusText;
};

#endif // PIPERTTSRUNNER_H
