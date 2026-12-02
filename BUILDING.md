# Building kerosampler

- `Resampler`: `./build.sh windows` (MinGW-w64 cross build) or `./build.sh` (Linux/macOS). `fetch_deps.sh` fetches the dependencies at the commits OpenUtau uses.
- `Plugin`: `dotnet build -c Release -p:OpenUtauDir=<OpenUtau folder>`
- `Installer`: `OPENUTAU_DIR=<OpenUtau folder> ./build.sh` builds both and writes `dist/kerosampler-setup.exe`.
- `dev`: headless plugin migration test and pitch analysis scripts.

**Versioning**: `<OpenUtau version>-<release>`, e.g. `0.1.576-1` = built for OpenUtau 0.1.576, release 1. The release number changes only when a build is published. To release, set `VERSION`, build the installer and tag the commit with the same version.
