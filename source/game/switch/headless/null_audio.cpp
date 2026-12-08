// Headless audio: pull the software mixer every 10 ms and drop its output.
// DirectSound's play cursors advance, so the title does not wait on an audio clock; nothing reaches the speakers.
#include <chrono>
#include <thread>
#include <vector>

#include "audio/audio.h"

namespace audio {

void StartOutput(std::function<void(float*, uint32_t)> render) {
    std::thread([render] {
        std::vector<float> buffer(size_t(kRate / 100) * 2);
        for (;;) {
            render(buffer.data(), kRate / 100);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }).detach();
}

}  // namespace audio
