# AI Assistant API

Build and configuration information for the AI Assistant API module on Linux and Windows. Connects Lymalink to local or external AI and transcription services for voice control and web search, with text results from your configured AI service.

## Requirements

- An AI service compatible with Ollama or the OpenAI API, with an available model.
- A reachable whisper.cpp or OpenAI-compatible transcription service for voice input.
- A running [backend](../backend/README.md) in a graphical desktop session for push-to-talk and the response window.
- The [frontend](../frontend/README.md) for configuration under **Settings → AI Assistant API**.

The feature is disabled by default. Standalone CLI text chat requires neither the backend nor a transcription service.

## Linux

### Supported Build Host

- Linux `x86_64`

### Dependencies

- Python 3.10 or newer with pip and venv.
- PulseAudio client library for voice input: `libpulse0` on Debian/Ubuntu, `pulseaudio-libs` on Fedora or `libpulse` on Arch.
- A running PulseAudio or PipeWire PulseAudio server for microphone capture.

### Build Script

From repository root:

```bash
ai-assistant-api/build.sh clean
ai-assistant-api/build.sh debug
ai-assistant-api/build.sh release
```

Build outputs:

| Command | Bundle |
|---------|--------|
| `debug` | `ai-assistant-api/build/debug/bin/ai-assistant/` |
| `release` | `ai-assistant-api/build/release/bin/ai-assistant/` |

### Deploy

```bash
ai-assistant-api/build.sh deploy
ai-assistant-api/build.sh deploy --debug
ai-assistant-api/build.sh logs
ai-assistant-api/build.sh uninstall
```

Deploy installs the complete bundle to `~/.local/lib/lymalink/ai-assistant/`. Uninstall preserves settings and logs.

## Windows

### Supported Build Host

- Windows 10/11 `x86_64`

### Dependencies

- Python 3.10 or newer with pip and venv, available as `python`.
- PowerShell.
- Desktop-app microphone permission for voice input. Capture uses WASAPI.

### Build Script

From repository root:

```powershell
.\ai-assistant-api\build.ps1 clean
.\ai-assistant-api\build.ps1 debug
.\ai-assistant-api\build.ps1 release
```

Build outputs:

| Command | Bundle |
|---------|--------|
| `debug` | `ai-assistant-api\build\windows\debug\bin\ai-assistant\` |
| `release` | `ai-assistant-api\build\windows\release\bin\ai-assistant\` |

### Deploy

```powershell
.\ai-assistant-api\build.ps1 deploy
.\ai-assistant-api\build.ps1 deploy --debug
.\ai-assistant-api\build.ps1 logs
.\ai-assistant-api\build.ps1 uninstall
```

Deploy installs the complete bundle to `%LOCALAPPDATA%\Programs\Lymalink\ai-assistant\`. Uninstall preserves settings and logs.

## Configuration

### AI and Transcription Services

At Frontend enable **Settings → AI Assistant API** and configure the two connections separately:

| Connection | Configuration |
|------------|---------------|
| AI service | API protocol, base URL, model ID and any required AI API key |
| Transcription service | API protocol, complete transcription endpoint, model ID and any required Transcript API key |
| AI max tokens | Positive limit per model response, within the model's supported limit. Empty uses the service default |

Address and model examples:

| Protocol | Address | Model |
|----------|---------|-------|
| AI OpenAI Compatible | `http://localhost:11434/v1` | `qwen3.8:27b` |
| AI Ollama Native | `http://localhost:11434/api` | An installed model |
| Transcript OpenAI Compatible | `http://127.0.0.1:8080/v1/audio/transcriptions` | `whisper-1` |
| Transcript whisper.cpp | `http://127.0.0.1:8080/inference` | Loaded on the server |

AI and transcription default to **OpenAI Compatible**. Addresses and model IDs must match the configured services. Audio goes to the transcription service, while transcribed text goes to the AI service.

### API Keys

- Save AI and Transcript keys separately with an expiry of **1, 3, 7, 14, 30 or 60 days**.
- Applying an empty value clears the corresponding saved key. Services without authentication need no saved key.
- Environment credentials override their respective saved keys and are not subject to saved-key expiry.

### Additional Configuration

Settings are stored under `[AIAssistant]` in `config.ini`:

| Key | Default | Purpose |
|-----|---------|---------|
| `ApiKeyEnv` | Unset | Environment variable containing the AI API key |
| `TranscriptionApiKeyEnv` | Unset | Environment variable containing the transcription API key |
| `TranscriptionProtocol` | `openai` | `openai` or `whispercpp` |
| `TranscriptionUrl` | `http://127.0.0.1:8080/v1/audio/transcriptions` | Complete transcription endpoint |
| `TranscriptionModel` | `whisper-1` | OpenAI-compatible transcription model ID |
| `ReasoningEffort` | Unset | Provider reasoning setting |
| `FinalReasoningEffort` | Unset | Reasoning setting for final synthesis |
| `ReplayReasoning` | `false` | Replay reasoning fields for providers that require them |
| `MaxTokens` | Unset | Maps to OpenAI `max_completion_tokens` or Ollama `num_predict` |
| `RateLimitRetries` | `0` | Rate-limit retry count, from `0` to `5` |

Save encrypted keys through Settings rather than writing plaintext credentials to `config.ini`.

## Voice Input

1. Deploy the module and backend, then make the AI and transcription services reachable.
2. Configure **Push to Talk Key**, microphone and languages in Settings.
3. Hold the configured key, wait for **Listening**, then speak. Release to submit.
4. Read the AI service's text answer in the response window.

### Request Handling

- Pressing the configured **Push to Talk Key** starts one helper process for microphone capture, transcription and the AI response. Capture ends 0.5 seconds after releasing the key or after 60 seconds of recording.
- Recorded audio is uploaded directly from memory as multipart `audio/wav`: 16 kHz, 16-bit PCM, mono.
- **Microphone → Auto** uses the system default input device, also used if the selected microphone is unavailable. **Spoken language → Auto** detects the recording's language. **Answer language → Auto** uses the question's language for the response.
- Clicking **Cancel** in the AI Assistant window, or closing that window during processing, stops the helper process and releases the microphone.
- Clicking **Clear conversation** in the AI Assistant result window removes the current conversation history and remembered source URLs used by subsequent requests.
- Hovering over the AI Assistant response window pauses its automatic dismissal countdown. Moving the pointer outside the window resumes it.
- Turning off **AI Assistant API** in Settings cancels the active request and stops microphone discovery.
- Enabling **Track in Background** under **Settings → Background Service** keeps the backend running and voice input available after closing the frontend.

### Defaults

| Setting | Default |
|---------|---------|
| Feature and web search | Disabled |
| Microphone, spoken language and answer language | Auto |
| Window theme and position | Charcoal, top right |
| Window width and maximum height | 480 × 600 logical pixels |
| Visibility | 15 seconds |
| Show errors | Enabled |

Results and errors fit their content up to the configured maximum height, then scroll. Hiding errors suppresses error popups while retaining log entries. Defaults apply to unset settings.

## Standalone CLI

Examples below use the Linux release bundle. On Windows, use `ai-assistant-api\build\windows\release\bin\ai-assistant\lymalink-ai-assistant.exe`.

### Text Chat and Discovery

```bash
ai-assistant-api/build/release/bin/ai-assistant/lymalink-ai-assistant --cli --provider ollama
ai-assistant-api/build/release/bin/ai-assistant/lymalink-ai-assistant --provider ollama --list-models
ai-assistant-api/build/release/bin/ai-assistant/lymalink-ai-assistant --list-microphones
```

### File Transcription

Local OpenAI-compatible endpoint, using the default example address and model:

```bash
ai-assistant-api/build/release/bin/ai-assistant/lymalink-ai-assistant --transcribe question.wav
```

Local whisper.cpp:

```bash
ai-assistant-api/build/release/bin/ai-assistant/lymalink-ai-assistant --transcribe question.wav --transcription-protocol whispercpp
```

External OpenAI-compatible service, with placeholder address and model ID:

```bash
ai-assistant-api/build/release/bin/ai-assistant/lymalink-ai-assistant --transcribe question.wav --transcription-protocol openai --transcription-url https://example.com/v1/audio/transcriptions --transcription-model MODEL_ID --transcription-api-key-env TRANSCRIPTION_API_KEY
```

- `--transcription-api-key-env` names an environment variable containing the transcription API key.
- `--spoken-language` accepts a language code such as `en`, or `auto` (default).
- File transcription prints the transcript to stdout and errors to stderr. It opens no microphone and makes no AI request.
- Standalone CLI settings come from command-line arguments rather than backend configuration. `--help` lists all options.

## Transcription Setup

External services require their complete transcription endpoint, model ID and credentials. Local whisper.cpp setup is shown below.

### Linux

Dependencies on Fedora:

```bash
sudo dnf install git cmake gcc-c++ make curl
```

Dependencies on Debian/Ubuntu:

```bash
sudo apt install build-essential cmake git curl
```

Build, download a multilingual model and start the server:

```bash
git clone https://github.com/ggml-org/whisper.cpp.git
cd whisper.cpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_SERVER=ON
cmake --build build --target whisper-server --parallel
sh ./models/download-ggml-model.sh small
./build/bin/whisper-server -m models/ggml-small.bin --host 127.0.0.1 --port 8080 -l auto
```

### Windows

Requires Git, CMake and Visual Studio 2022 C++ Build Tools. Run in PowerShell:

```powershell
git clone https://github.com/ggml-org/whisper.cpp.git
cd whisper.cpp
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_SERVER=ON
cmake --build build --config Release --target whisper-server --parallel
Invoke-WebRequest -Uri https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-small.bin -OutFile models/ggml-small.bin
.\build\bin\Release\whisper-server.exe -m models\ggml-small.bin --host 127.0.0.1 --port 8080 -l auto
```

For these commands, select **whisper.cpp** with `http://127.0.0.1:8080/inference` in Lymalink. Keep `-l auto` on the server. **Spoken language** controls automatic detection or the requested language per recording, without restarting the server.

## Runtime Logs

| Platform | Log |
|----------|-----|
| Linux | `${XDG_STATE_HOME:-~/.local/state}/lymalink/lymalink-ai-assistant.log` |
| Windows | `%LOCALAPPDATA%\Lymalink\logs\lymalink-ai-assistant.log` |

- Release logs include warnings, errors and CLI lifecycle messages. Voice request lifecycle and microphone selection messages use debug logging.
- Debug builds also log transcripts, model answers, progress and timings. Deploy with `--debug` to enable them. Running sources directly uses release logging.
- Audio and authorization headers are excluded. Configured API keys are redacted. Logs rotate at 5 MiB with two backups.
- Backend logs cover push-to-talk, helper startup and response window errors. See the [backend README](../backend/README.md).

## AI Assistant Layout

```text
ai-assistant-api
├── build.ps1
├── build.py
├── build.sh
├── main.py
├── README.md
├── requirements.txt
└── src
    ├── __init__.py
    ├── chat_core.py
    ├── microphone.py
    ├── runtime_logging.py
    └── transcription.py
```
