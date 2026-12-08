#include "ui/ConversionController.h"

#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cstring>
#include <exception>
#include <thread>
#include <vector>

#include "color/Presets.h"

namespace {

constexpr int kChunkRows = 32;

// Converts the image in row chunks on several threads; stops early when cancel becomes true.
color::ConversionResult runConversion(const color::Converter& converter, const color::ImageBuffer& src,
                                      const std::atomic<bool>& cancel, bool& cancelled) {
    color::ConversionResult result = color::Converter::prepareResult(src);
    const int chunks = (src.height + kChunkRows - 1) / kChunkRows;
    std::atomic<int> nextChunk{0};
    std::atomic<std::size_t> count{0};

    auto worker = [&] {
        std::size_t local = 0;
        for (int c = nextChunk++; c < chunks && !cancel.load(std::memory_order_relaxed); c = nextChunk++)
            local += converter.convertRows(src, c * kChunkRows, (c + 1) * kChunkRows, result);
        count += local;
    };

    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    const int threads = std::clamp(static_cast<int>(hw), 1, std::max(chunks, 1));
    std::vector<std::thread> helpers;
    try {
        helpers.reserve(static_cast<std::size_t>(threads - 1));
        for (int i = 1; i < threads; ++i) helpers.emplace_back(worker);
    } catch (const std::exception&) {
        // Could not start (all) helper threads: the ones already running and this thread finish the work.
    }
    worker();
    for (auto& t : helpers) t.join();

    cancelled = cancel.load();
    result.outOfGamutCount = count.load();
    return result;
}

}  // namespace

ConversionController::ConversionController(QObject* parent)
    : QObject(parent),
      m_sourceProfile(*color::findPreset("sRGB")),
      m_targetProfile(*color::findPreset("sRGB")) {}

ConversionController::~ConversionController() {
    // Running tasks only touch their own shared state, but stop and wait for them so no work outlives us.
    cancelRunning();
    for (auto& f : m_running) f.waitForFinished();
}

color::ImageBuffer ConversionController::toBuffer(const QImage& image) {
    if (image.isNull()) return {};
    const QImage rgb = image.convertToFormat(QImage::Format_RGB888);
    color::ImageBuffer buf(rgb.width(), rgb.height());
    const std::size_t rowBytes = static_cast<std::size_t>(rgb.width()) * 3;
    for (int y = 0; y < rgb.height(); ++y)
        std::memcpy(buf.pixel(0, y), rgb.constScanLine(y), rowBytes);
    return buf;
}

QImage ConversionController::toQImage(const color::ImageBuffer& buffer) {
    if (buffer.empty()) return {};
    QImage img(buffer.width, buffer.height, QImage::Format_RGB888);
    if (img.isNull()) return {};  // allocation failed
    const std::size_t rowBytes = static_cast<std::size_t>(buffer.width) * 3;
    for (int y = 0; y < buffer.height; ++y)
        std::memcpy(img.scanLine(y), buffer.pixel(0, y), rowBytes);
    return img;
}

void ConversionController::setImage(const QImage& image) {
    if (image.isNull()) {
        m_source.reset();
        cancelRunning();
        ++m_generation;
        m_deliveredGeneration = m_generation;
        m_result = QImage();
        m_outOfGamut = 0;
        m_total = 0;
        emit resultCleared();
        return;
    }
    m_source = std::make_shared<const color::ImageBuffer>(toBuffer(image));
    restart();
}

void ConversionController::setSourceProfile(const color::ColorProfile& profile) {
    m_sourceProfile = profile;
    restart();
}

void ConversionController::setTargetProfile(const color::ColorProfile& profile) {
    m_targetProfile = profile;
    restart();
}

void ConversionController::setMode(color::GamutMode mode) {
    if (mode == m_mode) return;
    m_mode = mode;
    restart();
}

void ConversionController::setHighlightColor(const QColor& color) {
    if (!color.isValid() || color == m_highlight) return;
    m_highlight = color;
    restart();
}

void ConversionController::cancelRunning() {
    if (m_cancel) m_cancel->store(true);
    m_running.removeIf([](const QFuture<Output>& f) { return f.isFinished(); });
}

void ConversionController::restart() {
    if (!m_source) return;
    cancelRunning();

    const std::uint64_t generation = ++m_generation;
    auto cancel = std::make_shared<std::atomic<bool>>(false);
    m_cancel = cancel;
    const color::Converter converter(
        m_sourceProfile, m_targetProfile, m_mode,
        color::Rgb8{static_cast<std::uint8_t>(m_highlight.red()), static_cast<std::uint8_t>(m_highlight.green()),
                    static_cast<std::uint8_t>(m_highlight.blue())});
    std::shared_ptr<const color::ImageBuffer> source = m_source;

    // The task captures only values and shared pointers, never `this`.
    m_future = QtConcurrent::run([converter, source, cancel, generation]() {
        Output out;
        out.generation = generation;
        if (cancel->load()) {  // superseded while still queued
            out.cancelled = true;
            return out;
        }
        try {
            const color::ConversionResult r = runConversion(converter, *source, *cancel, out.cancelled);
            if (!out.cancelled) {
                out.image = toQImage(r.image);
                out.outOfGamut = static_cast<qsizetype>(r.outOfGamutCount);
                out.total = static_cast<qsizetype>(source->pixelCount());
                if (out.image.isNull()) out.failed = true;  // allocation failed
            }
        } catch (const std::exception&) {  // e.g. std::bad_alloc: drop the result, keep the GUI alive
            out = Output{};
            out.generation = generation;
            out.failed = true;
        }
        return out;
    });
    m_running.append(m_future);

    auto* watcher = new QFutureWatcher<Output>(this);
    connect(watcher, &QFutureWatcher<Output>::finished, this, [this, watcher] {
        deliver(watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(m_future);
}

void ConversionController::deliver(const Output& out) {
    // Stale (a newer request exists), cancelled, or already delivered by waitForFinished().
    if (out.cancelled || out.generation != m_generation || m_deliveredGeneration == m_generation) return;
    m_deliveredGeneration = out.generation;
    if (out.failed) {
        m_result = QImage();
        m_outOfGamut = 0;
        m_total = 0;
        emit resultCleared();
        return;
    }
    m_result = out.image;
    m_outOfGamut = out.outOfGamut;
    m_total = out.total;
    m_running.removeIf([](const QFuture<Output>& f) { return f.isFinished(); });
    emit resultReady(m_result, m_outOfGamut, m_total);
}

void ConversionController::waitForFinished() {
    if (!isBusy() || !m_future.isValid()) return;
    m_future.waitForFinished();
    deliver(m_future.result());
}
