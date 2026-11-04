// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "audio.hpp"

#include <algorithm>
#include <iostream>

namespace racer {

Audio::~Audio() {
    // Destroying the stream closes the device it was opened with.
    if (stream_) SDL_DestroyAudioStream(stream_);
    if (SDL_WasInit(SDL_INIT_AUDIO)) SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void Audio::callback(void* userdata, SDL_AudioStream* stream, int additional_amount, int /*total_amount*/) {
    // Mono, signed 16 bit: two bytes per sample. Feed as much as the device
    // wants right now, in small chunks.
    Synth* synth = static_cast<Synth*>(userdata);
    int16_t buffer[1024];
    int samples = additional_amount / 2;
    while (samples > 0) {
        const int n = std::min(samples, static_cast<int>(sizeof(buffer) / sizeof(buffer[0])));
        synth->render(buffer, n);
        SDL_PutAudioStreamData(stream, buffer, n * 2);
        samples -= n;
    }
}

bool Audio::init(Synth& synth) {
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        std::cerr << "Audio unavailable: " << SDL_GetError() << "\n";
        return false;
    }

#ifdef __EMSCRIPTEN__
    // the browser's audio needs a larger buffer to play without gaps
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "2048");
#else
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512"); // about 12 ms of latency
#endif

    // SDL converts to the device's format for us, so the synth always renders
    // what it expects.
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq = Synth::sample_rate;
    want.format = SDL_AUDIO_S16;
    want.channels = 1;

    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want, &Audio::callback, &synth);
    if (!stream_) {
        std::cerr << "Could not open an audio device: " << SDL_GetError() << "\n";
        return false;
    }
    SDL_ResumeAudioStreamDevice(stream_);
    return true;
}

} // namespace racer
