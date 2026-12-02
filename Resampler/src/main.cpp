// kerosampler: UTAU-compatible resampler for OpenUtau's CLASSIC renderer.
//   1. render the note like OpenUtau's built-in worldline resampler
//   2. hard-tune it: snap to the scale, TD-PSOLA the rendered audio
// Every note gets all of this by default. Flags (set per project through expression defaults):
// Ta amount 0..100, Tk key 0..11, Ts scale 0 major / 1 minor / 2 chromatic, Tr retune ms,
// Tm custom notes (12-bit mask, bit 0 = C; overrides Tk/Ts).

#include <cstdio>
#include <exception>
#include <string>
#include <vector>

#include "autotune_stage.h"
#include "files.h"
#include "manifest_yaml.h"
#include "utau_args.h"
#include "worldline_stage.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <climits>
#endif

namespace {

std::string ExePath() {
#ifdef _WIN32
  wchar_t buf[32768];
  DWORD n = GetModuleFileNameW(nullptr, buf, 32768);
  if (n == 0) return {};
  int len = WideCharToMultiByte(CP_UTF8, 0, buf, static_cast<int>(n), nullptr, 0, nullptr, nullptr);
  std::string s(len, '\0');
  WideCharToMultiByte(CP_UTF8, 0, buf, static_cast<int>(n), s.data(), len, nullptr, nullptr);
  return s;
#else
  char buf[PATH_MAX];
  ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
  return n > 0 ? std::string(buf, n) : std::string();
#endif
}

// Drag-and-drop install copies only the exe; put the manifest next to it for the next start.
void EnsureManifest() {
  std::string exe = ExePath();
  size_t dot = exe.find_last_of('.'), slash = exe.find_last_of("/\\");
  if (exe.empty()) return;
  std::string yaml = (dot != std::string::npos && (slash == std::string::npos || dot > slash) ? exe.substr(0, dot) : exe) + ".yaml";
  if (kero::FileExists(yaml)) return;
  if (FILE* f = kero::OpenFile(yaml, "wb")) {
    std::fputs(kero::kManifestYaml, f);
    std::fclose(f);
  }
}

int Run(const std::vector<std::string>& args) {
  try {
    auto item = kero::ParseArgs(args);
    auto stage1 = kero::RenderWorldline(item);
    auto settings = kero::SettingsFromFlags(item);
    auto output = settings.amount > 0
        ? kero::ApplyAutotune(stage1.samples, stage1, item, settings)
        : stage1.samples;
    kero::WriteWavMono16(item.output_file, output);
    EnsureManifest();
    return 0;
  } catch (const std::exception& e) {
    std::fprintf(stderr, "kerosampler %s: %s\n", kero::kVersion, e.what());
    return 1;
  }
}

}  // namespace

#ifdef _WIN32
// Wide entry point so voicebank / cache paths with non-ASCII characters survive.
int wmain(int argc, wchar_t** argv) {
  std::vector<std::string> args;
  for (int i = 1; i < argc; ++i) {
    int n = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? n - 1 : 0, '\0');
    WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, s.data(), n, nullptr, nullptr);
    args.push_back(s);
  }
  return Run(args);
}
#else
int main(int argc, char** argv) {
  return Run(std::vector<std::string>(argv + 1, argv + argc));
}
#endif
