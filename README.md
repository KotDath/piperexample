# Piper TTS Example for Aurora OS

A simple example application demonstrating [Piper](https://github.com/rhasspy/piper) neural text-to-speech (TTS) integration on **Aurora OS** (formerly Sailfish OS).

## Features

- **Neural TTS synthesis** using Piper engine
- **Russian voice model** (Ruslan) included
- **Simple UI** — enter text and tap "Speak"
- **Background synthesis** via worker thread
- **Audio playback** using Qt Multimedia

## Architecture

The app uses a worker thread (`SynthesisWorker`) to run Piper TTS synthesis off the main thread:

```
Main Thread (QML UI)
    ↓
PiperTtsRunner (QObject with properties)
    ↓
SynthesisWorker (moved to QThread)
    ↓
Piper C++ API → ONNX Runtime → Audio output
```

## Building

### Prerequisites

- Aurora OS SDK (Build Engine)
- Conan package manager (configured for Aurora)
- `mb2` or Qt Creator with Aurora plugin

### Dependencies (Conan)

- `piper/2023.11.14-2@aurora`
- `espeak-ng-data/1.52.0-rhasspy@aurora`

### Build

```bash
mb2 build
```

Or build from Qt Creator with the Aurora OS kit.

## Project Structure

```
piperexample/
├── CMakeLists.txt          # Main build file
├── conanfile.py            # Conan dependencies
├── src/
│   ├── main.cpp            # Application entry point
│   ├── piperttsrunner.h    # TTS controller (QObject)
│   └── piperttsrunner.cpp  # TTS implementation
├── qml/
│   ├── piperexample.qml    # Main window
│   └── pages/
│       └── MainPage.qml    # UI page
├── models/                 # Voice model files
│   ├── ru_RU-ruslan-medium.onnx
│   ├── ru_RU-ruslan-medium.onnx.json
│   └── espeak-ng-data/
├── icons/                  # App icons
├── rpm/                    # RPM packaging
└── translations/           # i18n files
```

## Usage

1. Launch the app
2. Enter Russian text in the input field
3. Tap **Speak**
4. The app synthesizes and plays the audio

## License

MIT License — see [LICENSE](LICENSE) file.

## Author

[KotDath](https://github.com/KotDath)
