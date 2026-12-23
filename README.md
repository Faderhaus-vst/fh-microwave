# FH Microwave

Distortion with six modes in an eighties microwave: Clipper, Fast Dist, Tube Amp, Thermal Clip, Blackout, Wavefold.

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/Z6C22C3YPM)

![FH Microwave](docs/screenshot.png)

Part of [Faderhaus](https://github.com/Faderhaus-vst), the free open-source plugin suite for Windows. The easiest way to install it is the Faderhaus app.

## Build

Requirements: Windows 10/11, Visual Studio 2022 (Desktop development with C++), CMake 3.22 or newer, Git.

```
git clone --recursive https://github.com/Faderhaus-vst/fh-microwave.git
cd fh-microwave
cmake -S . -B build -A x64
cmake --build build --config Release
```

The `--recursive` matters: JUCE and the other libraries come in as git submodules. The built files land under `build\..._artefacts\Release\`.

By default the build also copies the VST3 to `%LOCALAPPDATA%\Programs\Common\VST3`; add `-DMICROWAVE_INSTALL_AFTER_BUILD=OFF` to the first cmake call to skip that.

## License

FH Microwave is licensed under the [GNU Affero General Public License v3.0](LICENSE).

Third-party code:

- [JUCE](https://github.com/juce-framework/JUCE) (AGPLv3 / commercial dual licence) as a git submodule in `libs/JUCE`. JUCE bundles the Steinberg VST3 SDK (MIT).
- [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) (MIT) as a git submodule in `libs/clap-juce-extensions`, with its own submodules clap and clap-helpers (MIT).
- `design/` is a copy of the [Design System](https://github.com/Faderhaus-vst/design-system) (AGPLv3); it is changed there, not here.

## Contributing

Issues welcome; this repo is maintained by the owner, pull requests may not be merged.
