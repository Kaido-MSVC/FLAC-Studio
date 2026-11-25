#include <FLAC/stream_encoder.h>
#include <QtCore/qglobal.h>
#include <cstdio>
#include <cstring>
#include <memory>

int main()
{
    std::unique_ptr<FLAC__StreamEncoder, decltype(&FLAC__stream_encoder_delete)>
        encoder(FLAC__stream_encoder_new(), FLAC__stream_encoder_delete);
    if (!encoder || std::strcmp(FLAC__VERSION_STRING, "1.5.0") ||
        std::strcmp(qVersion(), "6.12.1")) {
        return 1;
    }
    const auto status = FLAC__stream_encoder_set_num_threads(encoder.get(), 2);
    std::printf("libFLAC %s, Qt %s, set_num_threads(2) = %u\n",
                FLAC__VERSION_STRING, qVersion(), status);
    return status == FLAC__STREAM_ENCODER_SET_NUM_THREADS_OK &&
        FLAC__stream_encoder_get_num_threads(encoder.get()) == 2 ? 0 : 1;
}
