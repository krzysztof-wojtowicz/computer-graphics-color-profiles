#pragma once

#include <QColor>
#include <QFuture>
#include <QImage>
#include <QList>
#include <QObject>

#include <atomic>
#include <cstdint>
#include <memory>

#include "color/ColorProfile.h"
#include "color/Converter.h"
#include "color/ImageBuffer.h"

// Converts the loaded image from the source to the target profile off the GUI thread.
// Every change (image, profiles, mode, highlight color) starts a new run; runs that became stale are
// cancelled (checked between row chunks) and their results dropped, so resultReady() is emitted on the
// GUI thread only for the latest request.
class ConversionController : public QObject {
    Q_OBJECT
public:
    explicit ConversionController(QObject* parent = nullptr);
    ~ConversionController() override;

    // Image to convert (any format, converted to RGB888). A null image clears the result.
    void setImage(const QImage& image);
    void setSourceProfile(const color::ColorProfile& profile);
    void setTargetProfile(const color::ColorProfile& profile);
    void setMode(color::GamutMode mode);
    void setHighlightColor(const QColor& color);

    color::GamutMode mode() const { return m_mode; }
    QColor highlightColor() const { return m_highlight; }
    const color::ColorProfile& sourceProfile() const { return m_sourceProfile; }
    const color::ColorProfile& targetProfile() const { return m_targetProfile; }

    // Latest delivered result (null until the first run finishes).
    const QImage& result() const { return m_result; }
    qsizetype outOfGamutCount() const { return m_outOfGamut; }
    qsizetype totalPixels() const { return m_total; }
    // True while the latest request has not been delivered yet.
    bool isBusy() const { return m_deliveredGeneration != m_generation; }

    // Blocks until the latest request is finished and delivers its result (emits resultReady) right away.
    void waitForFinished();

    // QImage <-> core buffer (RGB888, row padding of QImage handled).
    static color::ImageBuffer toBuffer(const QImage& image);
    static QImage toQImage(const color::ImageBuffer& buffer);

signals:
    void resultReady(const QImage& image, qsizetype outOfGamutCount, qsizetype totalPixels);
    // Emitted when there is no result any more: the image was removed or the conversion failed.
    void resultCleared();

private:
    struct Output {
        std::uint64_t generation = 0;
        bool cancelled = false;
        bool failed = false;  // exception / out of memory: no result
        QImage image;
        qsizetype outOfGamut = 0;
        qsizetype total = 0;
    };

    void restart();
    void deliver(const Output& out);
    void cancelRunning();

    std::shared_ptr<const color::ImageBuffer> m_source;
    color::ColorProfile m_sourceProfile;
    color::ColorProfile m_targetProfile;
    color::GamutMode m_mode = color::GamutMode::Highlight;
    QColor m_highlight = QColor(255, 0, 255);

    std::uint64_t m_generation = 0;
    std::uint64_t m_deliveredGeneration = 0;
    std::shared_ptr<std::atomic<bool>> m_cancel;
    QFuture<Output> m_future;
    QList<QFuture<Output>> m_running;

    QImage m_result;
    qsizetype m_outOfGamut = 0;
    qsizetype m_total = 0;
};
