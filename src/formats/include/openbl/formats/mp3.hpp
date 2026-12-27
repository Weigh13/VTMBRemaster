#pragma once

// MP3 audio (MPEG-1/2 Layer III), used by about 5,000 of the game's voice
// lines. Decoded with minimp3 (public domain). See docs/formats/audio.md.

#include "openbl/formats/wav.hpp"

#include <atomic>
#include <functional>
#include <memory>

#include <cstddef>
#include <span>

namespace openbl::formats {

// Decodes a whole file to interleaved 16-bit samples. Leading ID3v2 tags and
// junk between frames are skipped. Throws FormatError if no MP3 frame is found
// or the stream changes sample rate or channel count part way.
AudioClip decode_mp3(std::span<const std::byte> data);

// How long an MP3 file plays, in seconds, from its frame headers alone
// (Layer III frames counted, tags and junk skipped); without decoding it.
// 0 if no frame is found.
double mp3_seconds(std::span<const std::byte> data);

// decode_mp3 for a long file: `begun` is given the clip, of its whole length
// and silent, once its first `seconds_first` seconds are in it; the rest goes
// into it as it is decoded (AudioClip::decoded). Returns once all of it is,
// or `stop` is set. Throws FormatError as decode_mp3 does, before `begun` only.
void stream_mp3(std::span<const std::byte> data, double seconds_first, const std::atomic<bool>& stop,
                const std::function<void(std::shared_ptr<const AudioClip>)>& begun);

} // namespace openbl::formats
