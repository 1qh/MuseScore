/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "notation/inotationelements.h"
#include <memory>
#include "io/iodevice.h"
#include "audio/common/audiotypes.h"
#include <QImage>
#include "notation/inotationpainting.h"
#include "draw/painter.h"
#include "engraving/dom/score.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/engravingitem.h"
#include <vector>
#include "thirdparty/kors_logger/src/logstream.h"
#include <QList>
#include <QtNumeric>
#include <QJsonValue>
#include <QByteArray>
#include <QtEnvironmentVariables>
#include <QString>
#include <iostream>
#include <string>
#include "videowriter.h"
#include "practicevideoconstants.h"
#include "videoexporttypes.h"
#include "engraving/types/types.h"
#include "engraving/dom/mscore.h"
#include "midi/miditypes.h"
#include "ui/uitypes.h"
#include "modularity/ioc.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QIODevice>
#include <QPainter>
#include <QProcess>
#include <QRectF>
#include <QThread>
#include <Qt>
#include <QVariant>
#include "iapplication.h"
#ifdef MUE_VIDEOEXPORT_PRACTICE
#include <QQmlContext>
#include <QQmlEngine>
#include "draw/types/geometry.h"
#include "notation/inotationplayback.h"
#include "notationscene/inotationsceneconfiguration.h"
#include "notationscene/qml/MuseScore/NotationScene/pianokeyboard/pianokeyboardview.h"
#endif

#include "global/concurrency/concurrent.h"
#include "io/buffer.h"
#include "io/file.h"

#include "engraving/dom/page.h"
#include "engraving/dom/repeatlist.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/system.h"
#include "engraving/style/styledef.h"

#include "notation/imasternotation.h"
#include "notation/notationtypes.h"

#include "notationscene/qml/MuseScore/NotationScene/playbackcursor.h"

#include "draw/fontmetrics.h"

#include "defer.h"
#include "log.h"
#include "settings.h"

using namespace mu::iex::videoexport;
using namespace mu::project;
using namespace mu::notation;
using namespace muse::draw;
using namespace muse::midi;

static muse::String notationTitle(const INotationPtr notation)
{
    muse::String title;
    mu::engraving::Score* score = notation->elements()->msScore();
    mu::engraving::Score* masterScore = notation->masterNotation()->masterScore();

    if (const mu::engraving::Text* text = score->getText(mu::engraving::TextStyleType::TITLE)) {
        title = text->plainText();
    }

    if (title.isEmpty()) {
        if (const mu::engraving::Text* text = masterScore->getText(mu::engraving::TextStyleType::TITLE)) {
            title = text->plainText();
        }
    }

    if (title.isEmpty()) {
        title = masterScore->metaTag(u"workTitle");
    }

    return title;
}

static muse::String notationSubtitle(const INotationPtr notation)
{
    if (notation->isMaster()) {
        return muse::String();
    }

    return notation->name();
}

std::vector<INotationWriter::UnitType> VideoWriter::supportedUnitTypes() const
{
    return { UnitType::PER_PART };
}

bool VideoWriter::supportsUnitType(UnitType unitType) const
{
    std::vector<UnitType> unitTypes = supportedUnitTypes();
    return std::find(unitTypes.cbegin(), unitTypes.cend(), unitType) != unitTypes.cend();
}

muse::Ret VideoWriter::write(INotationPtr notation, muse::io::IODevice& device, const Options& options)
{
    std::string filePath = device.meta("file_path");
    IF_ASSERT_FAILED(!filePath.empty()) {
        return make_ret(muse::Ret::Code::InternalError);
    }

    bool withAudio = muse::value(options, OptionKey::WITH_AUDIO, muse::Val(true)).toBool();

    Config cfg = makeConfig();
    if (cfg.viewMode == ViewMode::Practice) {
        return writePractice(notation, device, cfg);
    }

    muse::io::path_t finalPath(filePath);
    muse::io::path_t tempAudioPath = finalPath + ".tmp_audio.aac";

    auto encoder = videoEncodeResolver()->currentVideoEncoder();
    if (!encoder) {
        LOGE() << "FFmpeg not found, video export is not available. "
               << "Install FFmpeg or specify the path to its libraries in the preferences";
        return make_ret(muse::Ret::Code::NotSupported);
    }

    muse::media::IVideoEncoder::Options encoderOptions;
    encoderOptions.format = "mp4";
    encoderOptions.width = cfg.width;
    encoderOptions.height = cfg.height;
    encoderOptions.bitrate = cfg.bitrate;
    encoderOptions.gop = cfg.fps / 2;
    encoderOptions.fps = cfg.fps;

    if (!encoder->open(finalPath, encoderOptions)) {
        LOGE() << "failed to open video encoder";
        return make_ret(muse::Ret::Code::UnknownError);
    }

    m_isCompleted = false;
    m_audioCompleted = false;
    m_abort = false;
    m_writeRet = muse::Ret();
    m_audioRet = muse::Ret();

    m_waitForAsyncExport = true;
    DEFER->void {
        m_waitForAsyncExport = false;
    };
    startVideoExport(encoder, notation, cfg);

    if (withAudio) {
        startAudioExport(notation, tempAudioPath, cfg);
    } else {
        m_audioCompleted = true;
        m_audioRet = muse::make_ok();
    }

    while (!m_isCompleted || !m_audioCompleted) {
        application()->processEvents();
        QThread::yieldCurrentThread();
    }

    if (m_audioWriter) {
        m_audioWriter->progress()->finished().disconnect(this);
        m_audioWriter = nullptr;
    }

    muse::Ret result = m_writeRet;

    encoder->finishEncode();

    // Release the device's file handle before add audio replaces the file
    device.close();

    if (withAudio) {
        if (result && m_audioRet) {
            if (!encoder->addAudio(tempAudioPath)) {
                result = make_ret(muse::Ret::Code::UnknownError);
            }
        } else if (!result) {
            // keep video error
        } else {
            result = m_audioRet;
        }

        muse::io::File::remove(tempAudioPath);
    }

    encoder->close();

    return result;
}

VideoWriter::Config VideoWriter::makeConfig() const
{
    Config cfg;

    cfg.fps = configuration()->fps();

    std::string resolution = configuration()->resolution();
    if (resolution == "2160p") {
        cfg.width = 3840;
        cfg.height = 2160;
    } else if (resolution == "1440p") {
        cfg.width = 2560;
        cfg.height = 1440;
    } else if (resolution == "1080p") {
        cfg.width = 1920;
        cfg.height = 1080;
    } else if (resolution == "720p") {
        cfg.width = 1280;
        cfg.height = 720;
    } else if (resolution == "480p") {
        cfg.width = 854;
        cfg.height = 480;
    } else if (resolution == "360p") {
        cfg.width = 640;
        cfg.height = 360;
    } else {
        cfg.width = 1920;
        cfg.height = 1080;
    }

    // compute bitrate according to Google recommended settings
    // https://support.google.com/youtube/answer/1722171?hl=en
    float br = 8;
    if (cfg.height == 2160) {
        br = cfg.fps < 35 ? 40 : 60;
    } else if (cfg.height == 1440) {
        br = cfg.fps < 35 ? 16 : 24;
    } else if (cfg.height == 1080) {
        br = cfg.fps < 35 ? 10 : 15;
    } else if (cfg.height == 720) {
        br = cfg.fps < 35 ? 5 : 7.5;
    } else if (cfg.height == 480) {
        br = cfg.fps < 35 ? 2.5 : 4;
    } else if (cfg.height == 360) {
        br = cfg.fps < 35 ? 1 : 1.5;
    }
    cfg.bitrate = int(br * 1000000);

    cfg.leadingSec = configuration()->leadingSec();
    cfg.trailingSec = configuration()->trailingSec();

    cfg.viewMode = configuration()->viewMode();
    if (cfg.viewMode == ViewMode::Practice) {
        cfg.width = practice::WIDTH;
        cfg.height = practice::HEIGHT;
        cfg.fps = practice::FPS;
        cfg.bitrate = practice::BITRATE;
        cfg.leadingSec = 0;
        cfg.trailingSec = 2;
    }

    return cfg;
}

#ifdef MUE_VIDEOEXPORT_PRACTICE
namespace {
constexpr int MIXER_START_TIMEOUT_MS = 10000;
constexpr int MIXER_FINISH_TIMEOUT_MS = 300000;
constexpr double MILLISECONDS_PER_SECOND = 1000.0;

auto practiceVocalRefusal(const std::string& message) -> muse::Ret
{
    std::cerr << "Vocal mix refused: " << message << '\n';
    return muse::Ret(static_cast<int>(muse::Ret::Code::BadData), message);
}

auto practiceVocalConfiguration(const muse::io::path_t& outputPath, QString& vocal, double& gain) -> muse::Ret
{
    QFile file(qEnvironmentVariable("MUSE_VOCAL_MIXES"));
    if (!file.open(QIODevice::ReadOnly)) {
        return practiceVocalRefusal("Cannot open vocal mix configuration: " + file.fileName().toStdString());
    }
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    const QJsonValue entry = document.object().value(QString::fromStdString(outputPath.toStdString()));
    if (error.error != QJsonParseError::NoError || !document.isObject() || !entry.isObject()) {
        return practiceVocalRefusal("Vocal mix entry missing or invalid: " + outputPath.toStdString());
    }
    const QJsonObject mix = entry.toObject();
    vocal = mix.value("file").toString();
    gain = mix.value("gain_db").toDouble();
    if (vocal.isEmpty() || !QFileInfo(vocal).isFile() || !mix.value("gain_db").isDouble() || !std::isfinite(gain)) {
        return practiceVocalRefusal("Vocal file and finite gain are required: " + vocal.toStdString());
    }
    return muse::make_ok();
}

auto mixPracticeVocal(const muse::io::path_t& playbackPath,
                      const muse::io::path_t& mixedPath, double countInSec, const muse::io::path_t& outputPath) -> muse::Ret
{
    QString vocal;
    double gain = 0.0;
    if (muse::Ret valid = practiceVocalConfiguration(outputPath, vocal, gain); !valid) {
        return valid;
    }
    const QString filter = QString("[1:a]adelay=%1:all=1,volume=%2dB[v];[0:a][v]amix=inputs=2:duration=first:normalize=0[a]")
                           .arg(qRound64(countInSec * MILLISECONDS_PER_SECOND)).arg(gain, 0, 'f', 6);
    QProcess mixer;
    mixer.start("/opt/homebrew/bin/ffmpeg", { "-v", "error", "-y", "-i", QString::fromStdString(playbackPath.toStdString()),
                                              "-i", vocal, "-filter_complex", filter, "-map", "[a]", "-c:a", "aac", "-b:a", "320k",
                                              QString::fromStdString(mixedPath.toStdString()), });
    if (!mixer.waitForStarted(MIXER_START_TIMEOUT_MS)
        || (mixer.state() != QProcess::NotRunning && !mixer.waitForFinished(MIXER_FINISH_TIMEOUT_MS))
        || mixer.exitStatus() != QProcess::NormalExit || mixer.exitCode() != 0) {
        LOGE() << "Vocal mixer failed: " << mixer.errorString().toStdString() << "; " << mixer.readAllStandardError().toStdString();
        mixer.kill();
        if (mixer.state() != QProcess::NotRunning && !mixer.waitForFinished(MIXER_START_TIMEOUT_MS)
            && mixer.state() != QProcess::NotRunning) {
            LOGE() << "Vocal mixer did not stop within timeout";
        }
        return muse::Ret(static_cast<int>(muse::Ret::Code::UnknownError), "Vocal mixer failed; see stderr");
    }
    std::cerr << "Vocal mixed: " << vocal.toStdString() << "; gain " << gain << "; count-in " << countInSec << '\n';
    return muse::make_ok();
}
}
#endif

#ifdef MUE_VIDEOEXPORT_PRACTICE
namespace {
namespace engraving = mu::engraving;
constexpr double MILLIMETERS_PER_METER = 1000.0;
constexpr double PRACTICE_MARGIN = 96.0;

using PracticeSystemPosition = std::pair<const engraving::System*, std::uint64_t>;

using PracticeSystemBounds = std::map<const engraving::System*, muse::RectF>;

struct PracticeLayout
{
    std::vector<PracticeSystemPosition> positions;
    PracticeSystemBounds bounds;
};

auto practiceSystemBounds(const engraving::System& system, double padding) -> muse::RectF
{
    muse::RectF rect = system.canvasBoundingRect();
    auto* page = system.page();
    for (const auto* item : page->items(page->ldata()->bbox())) {
        if (item->visible() && item->findAncestor(engraving::ElementType::SYSTEM) == &system) {
            rect = rect.united(item->canvasBoundingRect());
        }
    }
    return rect.adjusted(-padding, -padding, padding, padding);
}

auto practiceLayout(engraving::Score& score, const engraving::RepeatList& repeats) -> PracticeLayout
{
    PracticeLayout layout;
    for (const auto* repeat : repeats) {
        for (const auto* measure : repeat->measureList()) {
            const auto* displayedMeasure = score.tick2measureMM(measure->tick());
            const auto* system = displayedMeasure != nullptr ? displayedMeasure->system() : nullptr;
            if (system == nullptr || system->page() == nullptr) {
                continue;
            }
            if (layout.positions.empty() || layout.positions.back().first != system) {
                layout.positions.emplace_back(system, static_cast<tick_t>(repeat->utick + measure->tick().ticks() - repeat->tick));
            }
            const auto bound = layout.bounds.try_emplace(system);
            if (bound.second) {
                const double padding = score.style().spatium() * 4;
                bound.first->second = practiceSystemBounds(*system, padding);
            }
        }
    }
    return layout;
}

void paintPracticeSystem(Painter& painter, const engraving::System* system, const INotationPtr& notation,
                         const PracticeSystemBounds& bounds, const QRectF& sheetArea, int slot,
                         PlaybackCursor& cursor, double scale)
{
    if (system == nullptr) {
        return;
    }
    const auto& rect = bounds.at(system);
    const double slotHeight = sheetArea.height() / 2;
    painter.save();
    painter.translate((sheetArea.width() - (rect.width() * scale)) / 2,
                      sheetArea.y() + (slot * slotHeight) + ((slotHeight - (rect.height() * scale)) / 2));
    painter.scale(scale, scale);
    painter.translate(-rect.topLeft());
    painter.setClipRect(rect);
    notation->painting()->paintSystem(&painter, system);
    if (slot == 0) {
        cursor.paint(&painter);
    }
    painter.restore();
}

auto paintPracticeFrame(const INotationPtr& notation, const INotationPlaybackPtr& playback,
                        const engraving::InstrumentTrackIdSet& audibleTracks, const engraving::RepeatList& repeats,
                        const PracticeLayout& layout, double slotHeight, PianoKeyboardView& keyboard, PlaybackCursor& cursor,
                        Painter& painter, QPainter& canvas, const QImage& frame, std::size_t& position, double time) -> muse::Ret
{
    const bool countingIn = time < 0;
    const tick_t playedTick = countingIn ? 0
                              : std::min(playback->secToPlayedTick(time), static_cast<tick_t>(repeats.ticks() - 1));
    while (position + 1 < layout.positions.size() && playedTick >= layout.positions.at(position + 1).second) {
        ++position;
    }
    const auto* first = layout.positions.at(position).first;
    const auto* next = position + 1 < layout.positions.size() ? layout.positions.at(position + 1).first : nullptr;
    const auto& firstRect = layout.bounds.at(first);
    const auto nextRect = next != nullptr ? layout.bounds.at(next) : firstRect;
    const QRectF sheetArea(0, keyboard.height(), frame.width(), slotHeight * 2);
    const double scale = std::min((sheetArea.width() - PRACTICE_MARGIN) / std::max(firstRect.width(), nextRect.width()),
                                  ((sheetArea.height() / 2) - PRACTICE_MARGIN) / std::max(firstRect.height(), nextRect.height()));
    if (!std::isfinite(scale) || scale <= 0) {
        return make_ret(muse::Ret::Code::BadData);
    }
    canvas.fillRect(frame.rect(), Qt::black);
    keyboard.paintPlayback(&canvas, playback, audibleTracks,
                           countingIn ? std::nullopt : std::optional<muse::audio::secs_t>(time));
    cursor.setVisible(!countingIn);
    cursor.move(static_cast<tick_t>(repeats.utick2tick(static_cast<int>(playedTick))));
    paintPracticeSystem(painter, first, notation, layout.bounds, sheetArea, 0, cursor, scale);
    paintPracticeSystem(painter, next, notation, layout.bounds, sheetArea, 1, cursor, scale);
    return muse::make_ok();
}
}
#endif

auto VideoWriter::writePractice(INotationPtr notation, muse::io::IODevice& device, Config config) -> muse::Ret
{
#ifndef MUE_VIDEOEXPORT_PRACTICE
    (void)notation;
    (void)device;
    (void)config;
    return muse::Ret(static_cast<int>(muse::Ret::Code::NotSupported), "Practice video requires the notation scene QML module");
#else
    const muse::io::path_t outputPath(device.meta("file_path"));
    const bool withVocal = qEnvironmentVariableIsSet("MUSE_VOCAL_MIXES");
    if (withVocal) {
        QString vocal;
        double gain = 0.0;
        muse::Ret valid = practiceVocalConfiguration(outputPath, vocal, gain);
        if (!valid) {
            return valid;
        }
    }
    if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
        return muse::Ret(static_cast<int>(muse::Ret::Code::NotSupported), "Practice video must run on the GUI thread");
    }
    if (!uiConfiguration() || !notationConfiguration() || !playbackController()) {
        return make_ret(muse::Ret::Code::InternalError);
    }
    m_abort = false;
    m_isCompleted = true;
    m_audioCompleted = true;
    muse::settings()->beginTransaction(false);
    DEFER->void {
        muse::settings()->rollbackTransaction(false);
    };
    uiConfiguration()->setCurrentTheme(muse::ui::HIGH_CONTRAST_BLACK_THEME_CODE);
    notationConfiguration()->setScoreInversionEnabled(true);
    notationConfiguration()->setOnlyInvertInDarkTheme(false);
    notationConfiguration()->setIsMetronomeEnabled(true);
    if (uiConfiguration()->currentTheme().codeKey != muse::ui::HIGH_CONTRAST_BLACK_THEME_CODE
        || !notationConfiguration()->shouldInvertScore()) {
        return make_ret(muse::Ret::Code::InternalError);
    }
    auto restoreData = prepareScore(notation, config);
    if (!restoreData) {
        return make_ret(muse::Ret::Code::BadData);
    }
    DEFER->void {
        restoreScore(notation, *restoreData);
    };
    const auto playback = notation->masterNotation()->playback();
    const double countInSec = playback->setExportCountIn(true);
    if (countInSec <= 0) {
        return muse::Ret(static_cast<int>(muse::Ret::Code::BadData), "Cannot generate practice count-in");
    }
    DEFER->void {
        playback->setExportCountIn(false);
    };
    const muse::io::path_t audioPath = outputPath + ".tmp_audio.aac";
    const muse::io::path_t vocalMixPath = outputPath + ".tmp_vocal.aac";
    DEFER->void {
        if (m_audioWriter) {
            m_audioWriter->progress()->finished().disconnect(this);
            m_audioWriter = nullptr;
        }
        muse::io::File::remove(audioPath);
        muse::io::File::remove(vocalMixPath);
    };
    m_audioCompleted = false;
    m_audioRet = muse::Ret();
    startAudioExport(notation, audioPath, config);
    const QDeadlineTimer audioDeadline(MIXER_FINISH_TIMEOUT_MS);
    while (!m_audioCompleted) {
        if (audioDeadline.hasExpired()) {
            abort();
            return muse::Ret(static_cast<int>(muse::Ret::Code::UnknownError), "Practice audio export exceeded its five-minute deadline");
        }
        application()->processEvents();
        QThread::yieldCurrentThread();
    }
    playback->setExportCountIn(false);
    if (m_abort) {
        return make_ret(muse::Ret::Code::Cancel);
    }
    if (!m_audioRet) {
        return m_audioRet;
    }
    if (withVocal) {
        muse::Ret mixed = mixPracticeVocal(audioPath, vocalMixPath, countInSec, outputPath);
        if (!mixed) {
            return mixed;
        }
    }
    auto encoder = videoEncodeResolver()->currentVideoEncoder();
    if (!encoder) {
        return make_ret(muse::Ret::Code::NotSupported);
    }
    muse::media::IVideoEncoder::Options encoderOptions;
    encoderOptions.format = "mp4";
    encoderOptions.width = static_cast<unsigned int>(config.width);
    encoderOptions.height = static_cast<unsigned int>(config.height);
    encoderOptions.fps = static_cast<unsigned int>(config.fps);
    encoderOptions.gop = static_cast<unsigned int>(config.fps / 2);
    encoderOptions.bitrate = static_cast<unsigned int>(config.bitrate);
    encoderOptions.hevcVideoToolbox = true;
    DEFER->void {
        encoder->close();
    };
    if (!encoder->open(outputPath, encoderOptions)) {
        return muse::Ret(static_cast<int>(muse::Ret::Code::NotSupported), "Cannot open hevc_videotoolbox for practice video");
    }
    m_progress.start();
    muse::Ret result = generatePracticeFrames(encoder, notation, config, countInSec);
    encoder->finishEncode();
    device.close();
    if (result && !encoder->addAudio(withVocal ? vocalMixPath : audioPath)) {
        result = make_ret(muse::Ret::Code::UnknownError);
    }
    m_progress.finish(result);
    return result;
#endif
}

auto VideoWriter::generatePracticeFrames(const muse::media::IVideoEncoderPtr& encoder, const INotationPtr& notation,
                                         const Config& config, double countInSec) -> muse::Ret
{
#ifndef MUE_VIDEOEXPORT_PRACTICE
    (void)encoder;
    (void)notation;
    (void)config;
    (void)countInSec;
    return make_ret(muse::Ret::Code::NotSupported);
#else
    QQmlEngine engine;
    muse::QmlIoCContext qmlContext(&engine);
    qmlContext.ctx = iocContext();
    engine.rootContext()->setContextProperty("ioc_context", QVariant::fromValue(&qmlContext));
    PianoKeyboardView keyboard;
    QQmlEngine::setContextForObject(&keyboard, engine.rootContext());
    keyboard.setNumberOfKeys(DEFAULT_PIANO_KEYBOARD_NUMBER_OF_KEYS);
    keyboard.setWidth(config.width);
    keyboard.init();
    keyboard.setHeight(std::ceil(keyboard.fittedHeight()));
    auto* score = notation->elements()->msScore();
    const auto playback = notation->masterNotation()->playback();
    const auto& repeats = notation->masterNotation()->masterScore()->repeatList(notationConfiguration()->isPlayRepeatsEnabled());
    const PracticeLayout layout = practiceLayout(*score, repeats);
    if (layout.positions.empty() || repeats.ticks() <= 0 || keyboard.height() >= config.height) {
        return make_ret(muse::Ret::Code::BadData);
    }
    QImage frame(config.width, config.height, QImage::Format_RGB32);
    if (frame.isNull()) {
        return make_ret(muse::Ret::Code::InternalError);
    }
    frame.setDotsPerMeterX(static_cast<int>(std::lrint(engraving::DPI * MILLIMETERS_PER_METER / engraving::INCH)));
    frame.setDotsPerMeterY(static_cast<int>(std::lrint(engraving::DPI * MILLIMETERS_PER_METER / engraving::INCH)));
    QPainter canvas(&frame);
    if (!canvas.isActive()) {
        return make_ret(muse::Ret::Code::InternalError);
    }
    canvas.setRenderHint(QPainter::Antialiasing);
    canvas.setRenderHint(QPainter::TextAntialiasing);
    Painter painter(&canvas, "practice_video");
    PlaybackCursor cursor(iocContext());
    cursor.setNotation(notation);
    const auto previousNotation = globalContext()->currentNotation();
    playbackController()->setNotation(notation);
    const auto audibleTracks = playbackController()->audibleInstrumentTrackIds();
    DEFER->void {
        playbackController()->setNotation(previousNotation);
    };
    const double duration = playback->totalPlayTime();
    const int songFrames = static_cast<int>(std::ceil((countInSec + duration) * config.fps));
    const int trailingFrames = static_cast<int>(config.trailingSec * static_cast<float>(config.fps));
    const int totalFrames = songFrames + trailingFrames;
    size_t position = 0;
    const double slotHeight = (config.height - keyboard.height()) / 2;
    for (int frameIndex = 0; frameIndex < totalFrames; ++frameIndex) {
        if (m_abort) {
            return make_ret(muse::Ret::Code::Cancel);
        }
        m_progress.progress(frameIndex, totalFrames);
        if (frameIndex < songFrames) {
            const double time = (static_cast<double>(frameIndex) / config.fps) - countInSec;
            muse::Ret painted = paintPracticeFrame(notation, playback, audibleTracks, repeats, layout, slotHeight,
                                                   keyboard, cursor, painter, canvas, frame, position, time);
            if (!painted) {
                return painted;
            }
        }
        if (!encoder->encodeImage(frame)) {
            return make_ret(muse::Ret::Code::UnknownError);
        }
        application()->processEvents();
    }
    return muse::make_ok();
#endif
}

void VideoWriter::startVideoExport(muse::media::IVideoEncoderPtr encoder, INotationPtr notation, const Config& cfg)
{
    muse::Concurrent::run([this, encoder, notation, cfg]() {
        doGenerate(encoder, notation, cfg);
    });
}

void VideoWriter::startAudioExport(INotationPtr notation, const muse::io::path_t& audioPath, const Config& cfg)
{
    m_audioWriter = writers()->writer("aac");
    if (!m_audioWriter) {
        LOGE() << "aac writer not found";
        m_audioRet = make_ret(muse::Ret::Code::InternalError);
        m_audioCompleted = true;
        return;
    }

    m_audioWriter->progress()->finished().onReceive(this, [this](const muse::ProgressResult& res) {
        m_audioRet = res.ret;
        m_audioCompleted = true;
    });

    Options audioOpts;
    audioOpts[OptionKey::WAIT_FOR_COMPLETION] = muse::Val(false);
    audioOpts[OptionKey::LEADING_SILENCE_SEC] = muse::Val(static_cast<double>(cfg.leadingSec));
    audioOpts[OptionKey::TRAILING_SILENCE_SEC] = muse::Val(static_cast<double>(cfg.trailingSec));

    muse::io::Buffer audioDevice;
    audioDevice.setMeta("file_path", audioPath.toStdString());
    audioDevice.open(muse::io::IODevice::WriteOnly);

    muse::Ret ret = m_audioWriter->write(std::move(notation), audioDevice, audioOpts);
    if (ret.valid() && !ret && !m_audioCompleted) {
        m_audioRet = std::move(ret);
        m_audioCompleted = true;
    }
}

muse::Ret VideoWriter::writeList(const INotationPtrList&, muse::io::IODevice&, const Options&)
{
    NOT_SUPPORTED;
    return make_ret(muse::Ret::Code::NotSupported);
}

muse::Progress* VideoWriter::progress()
{
    return &m_progress;
}

void VideoWriter::abort()
{
    m_abort = true;

    if (m_audioWriter) {
        m_audioWriter->abort();
    }
    if (!m_waitForAsyncExport) {
        m_audioCompleted = true;
        return;
    }

    // Wait abort completion
    while (!m_isCompleted || !m_audioCompleted) {
        application()->processEvents();
        QThread::yieldCurrentThread();
    }
}

std::optional<VideoWriter::ScoreRestoreData> VideoWriter::prepareScore(INotationPtr notation, Config& config)
{
    ScoreRestoreData result;
    engraving::Score* score = notation->elements()->msScore();

    result.style = score->style();

    result.layoutMode = score->layoutMode();

    result.showFrames = score->showFrames();
    result.showInstrumentNames = score->showInstrumentNames();
    result.showInvisible = score->isShowInvisible();
    result.showPageborders = score->showPageborders();
    result.showUnprintable = score->showUnprintable();
    result.showVBox = score->layoutOptions().isShowVBox;

    score->setLayoutMode(engraving::LayoutMode::PAGE);

    score->setShowFrames(false);
    score->setShowInvisible(false);
    score->setShowPageborders(false);
    score->setShowUnprintable(false);

    if (config.viewMode == ViewMode::Flexible) {
        score->setShowInstrumentNames(false);
        score->setShowVBox(false);
    }
    if (config.viewMode == ViewMode::Practice) {
        score->setShowVBox(false);
        score->style().set(engraving::Sid::showHeader, false);
        score->style().set(engraving::Sid::showFooter, false);
    }

    score->doLayout();

    PageList pages = notation->elements()->pages();
    if (pages.empty()) {
        LOGE() << "No pages";
        restoreScore(notation, result);
        return std::nullopt;
    }

    const Page* page = pages.front();
    if (config.viewMode == ViewMode::Practice) {
        return result;
    }

    if (config.viewMode == ViewMode::PageFull) {
        double scaleX = config.width / page->width();
        double scaleY = config.height / page->height();
        double scale = std::min(scaleX, scaleY);
        config.canvasDpi = scale * engraving::DPI;
        config.moveToCenter = muse::PointF(0.5 * (config.width / scale - page->width()), 0.5 * (config.height / scale - page->height()));
        return result;
    }

    if (score->staves().size() > 3) {
        //! NOTE: Calculate the dpi to display all page elements
        double originalPageHeight = page->height() - score->style().styleD(engraving::Sid::pageOddTopMargin)
                                    - score->style().styleD(engraving::Sid::pageOddBottomMargin);
        double margin = 100.0;
        double ttboxHeight = originalPageHeight + margin * 2;
        double scale = config.height / ttboxHeight;
        config.canvasDpi = scale * engraving::DPI;
    }

    score->style().set(engraving::Sid::pageHeight, config.height / config.canvasDpi);
    score->style().set(engraving::Sid::pageWidth, config.width / config.canvasDpi);
    score->style().set(engraving::Sid::pagePrintableWidth, score->style().styleD(engraving::Sid::pageWidth)
                       - score->style().styleD(engraving::Sid::pageOddLeftMargin)
                       - score->style().styleD(engraving::Sid::pageEvenLeftMargin));

    score->style().set(engraving::Sid::pageEvenTopMargin, 0.0);
    score->style().set(engraving::Sid::pageEvenBottomMargin, 0.0);
    score->style().set(engraving::Sid::pageOddTopMargin, 0.0);
    score->style().set(engraving::Sid::pageOddBottomMargin, 0.0);
    score->style().set(engraving::Sid::pageTwosided, false);
    score->style().set(engraving::Sid::showHeader, false);
    score->style().set(engraving::Sid::showFooter, false);

    score->style().set(engraving::Sid::minSystemDistance, engraving::Spatium(10));
    score->style().set(engraving::Sid::maxSystemDistance, engraving::Spatium(10));
    score->style().set(engraving::Sid::staffLowerBorder, engraving::Spatium(5));
    score->style().set(engraving::Sid::staffUpperBorder, engraving::Spatium(7));

    score->setLayoutAll();
    score->doLayout();

    return result;
}

void VideoWriter::restoreScore(INotationPtr notation, const ScoreRestoreData& data)
{
    engraving::Score* score = notation->elements()->msScore();

    score->style() = data.style;

    score->setShowFrames(data.showFrames);
    score->setShowInstrumentNames(data.showInstrumentNames);
    score->setShowInvisible(data.showInvisible);
    score->setShowPageborders(data.showPageborders);
    score->setShowUnprintable(data.showUnprintable);
    score->setShowVBox(data.showVBox);

    score->setLayoutMode(data.layoutMode);

    score->setLayoutAll();
    score->update();
}

void VideoWriter::doGenerate(muse::media::IVideoEncoderPtr encoder, INotationPtr notation, const Config& config)
{
    Config actualConfig = config;
    auto restoreData = prepareScore(notation, actualConfig);
    if (!restoreData) {
        m_writeRet = make_ret(muse::Ret::Code::UnknownError);
        m_isCompleted = true;
        return;
    }

    DEFER {
        restoreScore(notation, restoreData.value());
        m_isCompleted = true;
    };

    // Setup painting
    QImage frame(actualConfig.width, actualConfig.height, QImage::Format_RGB32);
    frame.setDotsPerMeterX(std::lrint((actualConfig.canvasDpi * 1000) / engraving::INCH));
    frame.setDotsPerMeterY(std::lrint((actualConfig.canvasDpi * 1000) / engraving::INCH));

    QPainter qp(&frame);
    qp.setRenderHint(QPainter::Antialiasing, true);
    qp.setRenderHint(QPainter::TextAntialiasing, true);

    Painter painter(&qp, "video_writer");

    // Setup duration
    INotationPlaybackPtr playback = notation->masterNotation()->playback();
    float totalPlayTimeSec = playback->totalPlayTime();

    int leadingFrameCount = static_cast<int>(actualConfig.leadingSec * actualConfig.fps);
    int scoreFrameCount = static_cast<int>(totalPlayTimeSec * actualConfig.fps);
    int trailingFrameCount = static_cast<int>(actualConfig.trailingSec * actualConfig.fps);
    int totalFrameCount = leadingFrameCount + scoreFrameCount + trailingFrameCount;
    LOGI() << "totalPlayTime: " << totalPlayTimeSec << " sec" << " frame count " << totalFrameCount;

    m_progress.start();

    // Add score title
    if (!generateLeadingFrames(encoder, notation, painter, frame, actualConfig, totalFrameCount)) {
        return;
    }

    // Add score frames
    if (!generateScoreFrames(encoder, notation, painter, frame, actualConfig, totalPlayTimeSec, leadingFrameCount, totalFrameCount)) {
        return;
    }

    // Add "Made with MuseScore"
    if (!generateTrailingFrames(encoder, actualConfig)) {
        return;
    }

    m_writeRet = muse::make_ok();
    m_progress.finish(muse::make_ok());
}

bool VideoWriter::generateLeadingFrames(muse::media::IVideoEncoderPtr encoder, INotationPtr notation,
                                        Painter& painter, QImage& frame,
                                        const Config& config, int totalFrameCount)
{
    int leadingFrameCount = static_cast<int>(config.leadingSec * config.fps);
    if (leadingFrameCount <= 0) {
        return true;
    }

    muse::String title = notationTitle(notation);
    muse::String subtitle = notationSubtitle(notation);

    auto scaledFontPointSize = [&config](double basePixelSize) {
        double pixelSize = basePixelSize * config.height / 1080.0;
        return pixelSize * 72.0 / engraving::DPI;
    };

    Font titleFont(Font::FontFamily(u"Muse Sans"), Font::Type::Text);
    titleFont.setPointSizeF(scaledFontPointSize(128.0));
    titleFont.setWeight(Font::Weight::Medium);

    Font subtitleFont(titleFont);
    subtitleFont.setPointSizeF(scaledFontPointSize(48.0));

    muse::RectF frameRect = muse::RectF::fromQRectF(QRectF(frame.rect()));

    const double maxTextWidth = frameRect.width() * 0.9;
    const double textLeft = (frameRect.width() - maxTextWidth) / 2.0;

    auto lineCount = [&](const FontMetrics& fm, const muse::String& text) {
        if (text.isEmpty()) {
            return 0;
        }
        double textWidth = fm.horizontalAdvance(text);
        return std::max(1, static_cast<int>(std::ceil(textWidth / maxTextWidth)));
    };

    FontMetrics titleFontMetrics(titleFont);
    const int titleLines = lineCount(titleFontMetrics, title);
    const double titleHeight = titleLines * titleFontMetrics.lineSpacing();

    FontMetrics subtitleFontMetrics(subtitleFont);
    const int subtitleLines = lineCount(subtitleFontMetrics, subtitle);
    const double subtitleHeight = subtitleLines * subtitleFontMetrics.lineSpacing();

    double centerY = frameRect.center().y();
    double titleTop = centerY - titleHeight / 2.0;
    muse::RectF titleRect(textLeft, titleTop, maxTextWidth, titleHeight);

    const double subtitleOffset = config.height / 20.0;
    double subtitleTop = titleRect.bottom() + subtitleOffset;
    muse::RectF subtitleRect(textLeft, subtitleTop, maxTextWidth, subtitleHeight);

    const int textFlags = AlignCenter | TextWordWrap;

    for (int f = 0; f < leadingFrameCount; f++) {
        if (m_abort) {
            m_writeRet = make_ret(muse::Ret::Code::Cancel);
            m_progress.finish(m_writeRet);
            return false;
        }

        m_progress.progress(f, totalFrameCount);

        painter.fillRect(frameRect, Color::BLACK);
        painter.setPen(Color::WHITE);
        painter.setFont(titleFont);
        painter.drawText(titleRect, textFlags, title);

        if (!subtitle.isEmpty()) {
            painter.setFont(subtitleFont);
            painter.drawText(subtitleRect, textFlags, subtitle);
        }

        encoder->encodeImage(frame);
    }

    return true;
}

bool VideoWriter::generateTrailingFrames(muse::media::IVideoEncoderPtr encoder, const Config& config)
{
    int trailingFrameCount = static_cast<int>(config.trailingSec * config.fps);
    if (trailingFrameCount <= 0) {
        return true;
    }

    static const muse::io::path_t RESOURCE_PATH = ":/videoexport/internal/resources/video_made_with.mp4";

    muse::io::File resource(RESOURCE_PATH);
    if (!resource.open(muse::io::File::ReadOnly)) {
        return true;
    }

    muse::ByteArray videoData = resource.readAll();
    resource.close();

    encoder->encodeVideo(videoData, trailingFrameCount);

    return true;
}

bool VideoWriter::generateScoreFrames(muse::media::IVideoEncoderPtr encoder, INotationPtr notation,
                                      Painter& painter, QImage& frame,
                                      const Config& config, float totalPlayTimeSec,
                                      int leadingFrameCount, int totalFrameCount)
{
    int scoreFrameCount = static_cast<int>(totalPlayTimeSec * config.fps);
    if (scoreFrameCount <= 0) {
        return true;
    }

    PageList pages = notation->elements()->pages();
    auto painting = notation->painting();
    INotationPlaybackPtr playback = notation->masterNotation()->playback();
    muse::RectF frameRect = muse::RectF::fromQRectF(QRectF(frame.rect()));

    auto pageByTick = [](const PageList& pages, tick_t tick) -> const Page* {
        for (const Page* p : pages) {
            if (tick < static_cast<tick_t>(p->endTick().ticks())) {
                return p;
            }
        }
        return nullptr;
    };

    const Color CURSOR_COLOR = Color(2, 109, 203, 127);

    PlaybackCursor cursor(iocContext());
    cursor.setNotation(notation);

    for (int f = 0; f < scoreFrameCount; f++) {
        if (m_abort) {
            m_writeRet = make_ret(muse::Ret::Code::Cancel);
            m_progress.finish(m_writeRet);
            return false;
        }

        m_progress.progress(leadingFrameCount + f, totalFrameCount);

        float currentTimeSec = static_cast<float>(f) / config.fps;
        if (currentTimeSec > totalPlayTimeSec) {
            currentTimeSec = totalPlayTimeSec;
        }

        tick_t tick = playback->secToTick(currentTimeSec);

        const Page* page = pageByTick(pages, tick);
        if (!page) {
            break;
        }

        if (!page->firstMeasure()) {
            // Skip pages with no notation
            continue;
        }

        INotationPainting::Options opt;
        opt.fromPage = static_cast<int>(page->pageNumber());
        opt.toPage = opt.fromPage;
        opt.deviceDpi = config.canvasDpi;

        painter.fillRect(frameRect, Color::BLACK);

        painter.save();
        painter.translate(config.moveToCenter);

        painting->paintPrint(&painter, opt);

        cursor.move(tick);

        muse::RectF cursorRect = cursor.rect();
        muse::PointF pagePos = page->pos();
        muse::RectF cursorAbsRect = cursorRect.translated(-pagePos);

        painter.fillRect(cursorAbsRect, CURSOR_COLOR);

        painter.restore();

        encoder->encodeImage(frame);
    }

    return true;
}
