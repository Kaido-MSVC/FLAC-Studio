#include "io.hpp"
#include "tak.hpp"
#include "playback.hpp"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <Windows.h>
#include <Psapi.h>
#include <barrier>
#include <future>
#include <iostream>
#include <stdexcept>

#pragma pack(push, 1)
#include <tak_deco_lib.h>
#pragma pack(pop)

namespace {
using namespace studio;
using namespace studio::detail;

void require(bool value, const char* message)
{
    if (!value) {
        throw std::runtime_error(message);
    }
}

std::int32_t checkSeek(const QString& path, std::uint64_t frame, std::barrier<>& simultaneous)
{
    QFile input;
    openSource(input, path);
    const Control control;
    auto reader = openTak(input, control, false);
    simultaneous.arrive_and_wait();
    require(!reader->seekFrame(reader->info.frames), "seek past end was accepted");
    require(reader->seekFrame(frame), "seek failed");
    const auto samples = reader->next();
    require(!samples.empty(), "seek returned no PCM");
    return samples.front();
}

QJsonObject checkSdk(const QString& path)
{
    // 先由核心驗證並載入測試目錄中的原廠 DLL，再取同一模組的匯出函式。
    QFile input;
    openSource(input, path);
    const Control control;
    const auto reader = openTak(input, control, false);
    const auto module = GetModuleHandleW(L"tak_deco_lib.dll");
    require(module != nullptr, "verified TAK module is absent");
    const auto function = [module]<typename Function>(const char* name) {
        const auto address = GetProcAddress(module, name);
        require(address != nullptr, name);
        return std::bit_cast<Function>(address);
    };
    const auto create = function.operator()<decltype(&tak_SSD_Create_FromFileW)>("tak_SSD_Create_FromFileW");
    const auto destroy = function.operator()<decltype(&tak_SSD_Destroy)>("tak_SSD_Destroy");
    const auto valid = function.operator()<decltype(&tak_SSD_Valid)>("tak_SSD_Valid");
    const auto state = function.operator()<decltype(&tak_SSD_State)>("tak_SSD_State");
    const auto read = function.operator()<decltype(&tak_SSD_ReadAudio)>("tak_SSD_ReadAudio");
    const auto getMd5 = function.operator()<decltype(&tak_SSD_GetMD5)>("tak_SSD_GetMD5");
    const auto fullPath = QFileInfo(path).absoluteFilePath().toStdWString();
    const TtakSSDOptions options{tak_Cpu_Any, tak_ssd_opt_SequentialRead | tak_ssd_opt_CheckMd5};
    const std::unique_ptr<void, decltype(destroy)> decoder(create(fullPath.c_str(), &options, nullptr, nullptr), destroy);
    require(decoder && valid(decoder.get()), "Create_FromFileW failed");
    Ttak_str_MD5 md5{};
    const auto status = getMd5(decoder.get(), md5);
    require(status == tak_res_Ok || status == tak_res_ssd_MetaDataMissing, "GetMD5 failed");
    alignas(8) std::array<char, 4096 * 8 * 3> bytes{};
    TtakInt32 count{};
    do {
        require(read(decoder.get(), bytes.data(), 4096, &count) == tak_res_Ok, "official SDK read/MD5 failed");
    } while (count != 0);
    require(state(decoder.get()) == tak_res_Ok, "official SDK final state is not OK");
    std::barrier simultaneous(2);
    auto first = std::async(std::launch::async, checkSeek, path, 127, std::ref(simultaneous));
    auto second = std::async(std::launch::async, checkSeek, path, 16407, std::ref(simultaneous));
    return {
        {"file_w", true}, {"md5_present", status == tak_res_Ok},
        {"seek_a", first.get()}, {"seek_b", second.get()}
    };
}

QJsonObject run(const QStringList& args)
{
    if (args.at(1) == "large-seek") {
        const auto path = args.at(2);
        bool ok{};
        const auto frame = args.at(3).toULongLong(&ok);
        require(ok, "invalid frame");
        QFile file;
        openSource(file, path);
        const Control control;
        const auto reader = openTak(file, control, false);
        require(reader->seekFrame(frame), "large file seek failed");
        const auto samples = reader->next();
        require(samples.size() >= reader->info.spec.channels, "large file seek returned no PCM");
        const auto position = file.pos();
        PlaybackSource playback(path);
        require(playback.seekFrame(frame), "large playback seek failed");
        const auto pcm = playback.nextPcm();
        QJsonArray firstFrame;
        for (const auto sample : samples.first(reader->info.spec.channels)) {
            firstFrame.append(sample);
        }
        return {{"file_bytes", file.size()}, {"physical_position", position}, {"frames", qint64(reader->info.frames)},
            {"frame", qint64(frame)}, {"samples", firstFrame},
            {"playback_first_frame", QString::fromLatin1(pcm.first(playback.outputBits() / 8 * reader->info.spec.channels).toHex())}};
    }
    if (args.at(1) == "sdk") {
        return checkSdk(args.at(2));
    }
    Control control;
    std::stop_source stop;
    control.stop = stop.get_token();
    if (args.at(1) == "cancel") {
        control.progress = [&](Progress p) {
            if (p.phase == Phase::verifying && p.completed != 0) {
                stop.request_stop();
            }
        };
    }
    EncoderOptions options;
    if (args.at(1) == "custom") {
        options.values.insert("subset", false);
    }
    const auto runtimeStart = std::chrono::steady_clock::now();
    const auto result = convertTakToFlac(args.at(2), args.at(3), options, control);
    require(GetModuleHandleW(L"tak_deco_lib.dll") == nullptr, "TAK module remained loaded after conversion");
    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - runtimeStart);
    PROCESS_MEMORY_COUNTERS memory{};
    require(GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof memory) != 0, "memory measurement failed");
    const auto& pcm = result.conversion.pcm;
    const auto& info = pcm.info;
    return {{"rate", int(info.spec.rate)}, {"bits", int(info.spec.bits)}, {"channels", int(info.spec.channels)},
        {"mask", int(info.spec.channelMask)}, {"frames", qint64(info.frames)},
        {"tak_md5", QString::fromLatin1(result.verifiedSourceMd5.toHex())},
        {"pcm_md5", QString::fromLatin1(pcm.pcmMd5.toHex())}, {"pcm_sha256", QString::fromLatin1(pcm.pcmSha256.toHex())},
        {"encode_us", result.conversion.encodeTime.count()}, {"total_us", elapsed.count()},
        {"peak_working_set", qint64(memory.PeakWorkingSetSize)}};
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    try {
        require(argc >= 3, "provide a test mode and input path");
        std::cout << QJsonDocument(run(app.arguments())).toJson(QJsonDocument::Compact).constData() << '\n';
        return 0;
    } catch (const studio::Cancelled&) {
        std::cerr << "cancelled\n";
        return 3;
    } catch (const studio::Error& error) {
        std::cerr << error.message.display().toUtf8().constData() << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
    }
    return 1;
}
