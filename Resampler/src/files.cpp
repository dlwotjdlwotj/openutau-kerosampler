#include "files.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

namespace kero {

FILE* OpenFile(const std::string& utf8_path, const char* mode) {
#ifdef _WIN32
  auto widen = [](const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
    return w;
  };
  return _wfopen(widen(utf8_path).c_str(), widen(mode).c_str());
#else
  return std::fopen(utf8_path.c_str(), mode);
#endif
}

bool FileExists(const std::string& utf8_path) {
  FILE* f = OpenFile(utf8_path, "rb");
  if (!f) return false;
  std::fclose(f);
  return true;
}

namespace {

struct FileCloser {
  void operator()(FILE* f) const { if (f) std::fclose(f); }
};
using File = std::unique_ptr<FILE, FileCloser>;

std::vector<uint8_t> ReadAll(const std::string& path) {
  File f(OpenFile(path, "rb"));
  if (!f) throw std::runtime_error("cannot open " + path);
  std::vector<uint8_t> data;
  uint8_t buf[65536];
  size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f.get())) > 0) data.insert(data.end(), buf, buf + n);
  return data;
}

template <typename T>
T Get(const std::vector<uint8_t>& d, size_t pos) {
  if (pos + sizeof(T) > d.size()) throw std::runtime_error("truncated file");
  T v;
  std::memcpy(&v, d.data() + pos, sizeof(T));  // little-endian hosts only (x86/ARM)
  return v;
}

std::vector<float> Resample(const std::vector<float>& x, int from, int to) {
  std::vector<float> y(static_cast<size_t>(static_cast<int64_t>(x.size()) * to / from));
  double step = static_cast<double>(from) / to;
  for (size_t i = 0; i < y.size(); ++i) {
    double pos = i * step;
    size_t k = static_cast<size_t>(pos);
    double t = pos - k;
    y[i] = k + 1 < x.size() ? static_cast<float>(x[k] * (1 - t) + x[k + 1] * t) : x.back();
  }
  return y;
}

}  // namespace

std::vector<float> ReadWavMono44k(const std::string& path) {
  auto d = ReadAll(path);
  if (d.size() < 12 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4)) {
    throw std::runtime_error("not a WAVE file: " + path);
  }
  int format = 0, channels = 0, rate = 0, bits = 0;
  size_t data_pos = 0, data_size = 0;
  for (size_t pos = 12; pos + 8 <= d.size();) {
    uint32_t size = Get<uint32_t>(d, pos + 4);
    if (!std::memcmp(d.data() + pos, "fmt ", 4)) {
      format = Get<uint16_t>(d, pos + 8);
      channels = Get<uint16_t>(d, pos + 10);
      rate = Get<int32_t>(d, pos + 12);
      bits = Get<uint16_t>(d, pos + 22);
      if (format == 0xFFFE && size >= 26) format = Get<uint16_t>(d, pos + 32);  // extensible
    } else if (!std::memcmp(d.data() + pos, "data", 4)) {
      data_pos = pos + 8;
      data_size = std::min<size_t>(size, d.size() - data_pos);
    }
    pos += 8 + size + (size & 1);
  }
  if (!data_pos || !channels || !bits) throw std::runtime_error("missing fmt or data chunk: " + path);

  size_t bytes = bits / 8, frames = data_size / (bytes * channels);
  std::vector<float> mono(frames);
  for (size_t i = 0; i < frames; ++i) {
    size_t p = data_pos + i * bytes * channels;
    if (format == 1 && bits == 8) mono[i] = (d[p] - 128) / 128.0f;
    else if (format == 1 && bits == 16) mono[i] = Get<int16_t>(d, p) / 32768.0f;
    else if (format == 1 && bits == 24) mono[i] = static_cast<int32_t>((d[p] << 8) | (d[p + 1] << 16) | (d[p + 2] << 24)) / 2147483648.0f;
    else if (format == 1 && bits == 32) mono[i] = Get<int32_t>(d, p) / 2147483648.0f;
    else if (format == 3 && bits == 32) mono[i] = Get<float>(d, p);
    else throw std::runtime_error("unsupported wav format");
  }
  return rate == kSampleRate ? mono : Resample(mono, rate, kSampleRate);
}

void WriteWavMono16(const std::string& path, const std::vector<float>& samples) {
  File f(OpenFile(path, "wb"));
  if (!f) throw std::runtime_error("cannot write " + path);
  auto put32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f.get()); };
  auto put16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f.get()); };
  uint32_t data_size = static_cast<uint32_t>(samples.size() * 2);
  std::fwrite("RIFF", 1, 4, f.get()); put32(36 + data_size);
  std::fwrite("WAVEfmt ", 1, 8, f.get()); put32(16);
  put16(1); put16(1); put32(kSampleRate); put32(kSampleRate * 2); put16(2); put16(16);
  std::fwrite("data", 1, 4, f.get()); put32(data_size);
  std::vector<int16_t> pcm(samples.size());
  for (size_t i = 0; i < samples.size(); ++i) {
    pcm[i] = static_cast<int16_t>(std::clamp(std::round(samples[i] * 32767.0), -32768.0, 32767.0));
  }
  std::fwrite(pcm.data(), 2, pcm.size(), f.get());
}

bool LoadFrq(const std::string& wav_path, Frq* frq) {
  size_t dot = wav_path.find_last_of('.');
  size_t slash = wav_path.find_last_of("/\\");
  if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return false;
  std::string frq_path = wav_path.substr(0, dot) + "_" + wav_path.substr(dot + 1) + ".frq";
  if (!FileExists(frq_path)) return false;
  try {
    auto d = ReadAll(frq_path);
    if (d.size() < 40 || std::memcmp(d.data(), "FREQ0003", 8)) return false;
    frq->hop_size = Get<int32_t>(d, 8);
    int length = Get<int32_t>(d, 36);
    frq->f0.resize(length);
    for (int i = 0; i < length; ++i) frq->f0[i] = Get<double>(d, 40 + i * 16);
    return frq->hop_size > 0 && length > 0;
  } catch (const std::exception&) {
    return false;
  }
}

}  // namespace kero
