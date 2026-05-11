#include "useless_taper_core/audio_file.hpp"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <algorithm>
#include <array>

namespace useless_taper {

Result loadAudioFileAsStereo(const std::string& path, int targetSampleRate, StereoBuffer* output) {
  if (path.empty() || targetSampleRate <= 0 || output == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  ma_decoder_config config = ma_decoder_config_init(ma_format_f32, kChannels, static_cast<ma_uint32>(targetSampleRate));
  ma_decoder decoder;
  const ma_result initResult = ma_decoder_init_file(path.c_str(), &config, &decoder);
  if (initResult != MA_SUCCESS) {
    return {ErrorCode::InvalidArgument};
  }

  output->left.clear();
  output->right.clear();

  std::array<float, 4096 * kChannels> interleaved{};
  for (;;) {
    ma_uint64 framesRead = 0;
    const ma_result readResult =
        ma_decoder_read_pcm_frames(&decoder, interleaved.data(), interleaved.size() / kChannels, &framesRead);
    if (readResult != MA_SUCCESS && readResult != MA_AT_END) {
      ma_decoder_uninit(&decoder);
      output->left.clear();
      output->right.clear();
      return {ErrorCode::InvalidArgument};
    }
    if (framesRead == 0) {
      break;
    }

    const size_t oldSize = output->left.size();
    output->left.resize(oldSize + static_cast<size_t>(framesRead));
    output->right.resize(oldSize + static_cast<size_t>(framesRead));
    for (ma_uint64 frame = 0; frame < framesRead; ++frame) {
      const size_t in = static_cast<size_t>(frame) * kChannels;
      const size_t out = oldSize + static_cast<size_t>(frame);
      output->left[out] = interleaved[in];
      output->right[out] = interleaved[in + 1];
    }

    if (readResult == MA_AT_END) {
      break;
    }
  }

  ma_decoder_uninit(&decoder);
  if (output->left.empty() || output->left.size() != output->right.size()) {
    output->left.clear();
    output->right.clear();
    return {ErrorCode::InvalidArgument};
  }
  return {};
}

} // namespace useless_taper
