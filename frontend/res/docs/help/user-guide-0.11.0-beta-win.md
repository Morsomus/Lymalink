# User Guide

###

## Interface Overview

###

### 🧭 Sidebar & Menus

|  |  |
| --- | --- |
| **Dashboard** | View tracked targets and achievement progress. |
| **Statistics** | View playtime, achievement progress, and activity for Emulator and Steam Import targets. |
| **Settings** | Configure app, display, background service, customization, notifications, Steam import, AI Assistant API, and updates. |
| **Currently Playing** | Displays the active tracked game. |
| **Service Status** | Shows background service status. Click to open Settings. |
| **Update Available** | Opens the latest release when automatic update checks find one. |
| **GitHub** | Opens the Lymalink GitHub repository. |
| **System Tray** | Right-click the tray icon to restore the window or fully exit Lymalink. |

###
### 🖥️ Dashboard

|  |  |
| --- | --- |
| **Search & Filters** | Find targets by name/ID, or filter by status (Completed, Uncompleted, Emulator, Steam, Hidden, Installed, Not Installed). |
| **View & Sort** | Change layouts (List, Details, Small, Default card) and sort by title, progress, recent unlock, playtime, last played, or date added. |
| **Dashboard Settings** | Reload missing metadata or unhide all Emulator or Steam targets. |
| **Add Target** | Setup new Emulator targets or import/sync your Steam progress. |
| **Target Card** | Click to access game details, achievement lists, and target settings. |
| **Refresh** | Reloads dashboard data or refreshes the open target. |

###
### 🎯 Target Details

|  |  |
| --- | --- |
| **Back Arrow** | Return to Dashboard (or press `Backspace` / `Escape`). |
| **Settings Gear** | Reload metadata, sync Steam progress, edit paths, edit the cover image, hide, or delete the target entirely. |
| **Display Options** | Filter, sort, and order the displayed achievements. |
| **Achievement Icon** | Click to manually lock/unlock an achievement. |
| **Hidden Achievement** | Click a hidden achievement row to reveal or conceal its details. |

###
### 📊 Statistics

|  |  |
| --- | --- |
| **Overview** | View total playtime, unlocked and total achievements, completion progress, and completed games. |
| **Activity & Highlights** | View your most played and recently played games, latest and recent unlocks, and rarest unlocked achievements. Rarity uses available Steam global unlock percentages. |
| **Game List** | View each game's completion, achievement counts, playtime, last played date, and latest unlock date. |
| **Search & Sort** | Search games by title. Sort by Title, Playtime, Completion, Last Played, or Latest Unlock in ascending or descending order. |
| **Update Global Percentages** | Fetch current Steam global achievement percentages for both Emulator and Steam Import targets. This requires an internet connection and may take a while for larger libraries. |

---

###
### ⌨️ Keyboard Navigation

|  |  |
| --- | --- |
| `Up` / `Down` | Scroll the current view. |
| `Page Up` / `Page Down` | Scroll steps up / down. |
| `Left` / `Right` | Change pages on the Dashboard. |

---

###
## 🎮 Managing Emulator Targets

In Lymalink, a **Target** refers to any tracked item. The Emulator mode focuses on **Steam** based achievement file targets and may work with achievement files created by CODEX, RUNE, GOLDBERG, RELOADED, SmartSteamEmu, Tenoke, SOVEREIGN, ALI213 and NemirtingasGalaxyEmulator.

###
### ➕ Add an Emulator Target

1. Open **Dashboard** and click **Add Target**.
2. Select **Emulator**.
3. Search for the game and select it from results. You can also enable **enter manually** and enter game ID and name yourself.
4. Choose **Achievement data source**:
   1. **Automatic detection:**
      - Select **Game Executable**, Lymalink uses it to detect when the game is running.
      - For Tenoke, SOVEREIGN, ALI213 or NemirtingasGalaxyEmulator, enable **Install-dir emulator used** and select **Game Installation Directory** so Lymalink can scan its achievement files.
   2. **Specify achievement file manually (Advanced):**
      - Select the emulator type, choose the achievement file or folder, and select **Game Executable**.
5. Click **Confirm**.

###

You can change the detection mode or paths later from **Target Details** -> **Settings gear** -> **Edit Target Paths**.

###
### 🗑️ Remove an Emulator Target

**Warning:** Deleting a target will remove it from Lymalink, along with all downloaded assets and achievement data.

1. Open target card from **Dashboard**.
2. Click **Settings gear**.
3. Click **Delete**.
4. Type `delete`.
5. Click **Confirm**.

---

##
## 🌐 Managing Steam Import Targets

You can import your official Steam library and sync achievements directly. This feature requires configuring your Steam ID and API key.

###
### 🔑 Before Use

* Please configure both your **Steam ID** and **Web API key** in **Settings**.
* Please ensure your **Steam profile privacy** is set to **Public**.

###
### ➕ Add / Import Steam Games

1. Open **Dashboard** and click **Add Target**.
2. Select **Steam Import / Sync**.
3. Click **Load Steam Library**.
4. Enter your passcode.
5. Select games to import (or uncheck to remove).
6. Click **Apply Selection**.

###
### 🔄 Update Steam Library & Achievements

1. Open **Dashboard** and click **Add Target**.
2. Select **Steam Import / Sync**.
3. Press **Sync**.

Automatic Steam progress sync can be enabled from **Settings**.

Or at Target Details:
1. Open target card from **Dashboard**.
2. Click **Settings gear**.
3. Click **Sync Steam Progress**.

###
### 🗑️ Remove Steam Import Games

1. Open **Dashboard** and click **Add Target**.
2. Select **Steam Import / Sync**.
3. Click **Load Steam Library**.
4. Enter your passcode.
5. Uncheck the games you want to remove.
6. Click **Apply Selection**.

*(Note: You can also delete an imported Steam game individually by using the Settings gear -> Delete -> type `delete` on its target card).*

---

##
## 👁️ General Target Options (Hide / Show)

Hide targets you do not want to see on Dashboard without deleting their data. Works for both Emulator and Steam targets.

1. Open target card from **Dashboard**.
2. Click **Settings gear**.
3. Click **Hide**.

Hidden targets disappear from normal Dashboard view. To show one again:

1. Open Dashboard **Filter**.
2. Select **Hidden**.
3. Open hidden target card.
4. Click **Settings gear**, then **Unhide**.

You can also use **Dashboard Settings** to unhide all Emulator or all Steam targets at once.

---

###
### 🔔 Achievement Notifications

It is highly recommended to verify that achievement overlay notifications are working correctly.
###
**Manually test notifications:** Start the game in windowed mode and use the **Send Test** button on the Settings page. A notification popup should appear inside the game. It is recommended to send several test notifications to verify stability and correct positioning.
###

**Automatic Startup Notification:** Lymalink will automatically flash a brief startup notification whenever you launch a tracked game. This serves as a quick confirmation that the overlay is hooked successfully and ready to display your achievements.

###
If notification popups cause crashes or other issues, please open an issue.
###

##
## AI Assistant API (Experimental)

Connects Lymalink to a local or external AI service for voice control, with text and web search results. Requires a configured AI service, a model and a separate speech transcription server.

###
### Requirements

- Running Lymalink background service and enabled AI Assistant API.
- Microphone with Windows desktop-app microphone access enabled.
- Local or external AI service supporting the OpenAI-compatible or Ollama API, with an available model.
- Reachable whisper.cpp or OpenAI-compatible transcription service, with a speech recognition model.

###
### Configure the AI Service

- **External service:** Configure the provider's protocol, base URL, model ID and API key under **Settings → AI Assistant API**.
- **Local service:** Requires a compatible model server and a downloaded model suitable for the hardware. [Ollama](https://docs.ollama.com/api/introduction) uses **Ollama Native** at `http://localhost:11434/api` or **OpenAI Compatible** at `http://localhost:11434/v1`, with the downloaded model's name. Default local Ollama requires no API key.
- **AI max tokens:** Empty uses the service default. Explicit limits must be positive and supported by the model.

###
### Configure Speech Transcription

- **Transcript API address** requires the complete transcription endpoint URL.
- **External service:** Use **OpenAI Compatible** with the service's complete transcription endpoint, model ID and required API key.
- **Local whisper.cpp:** Use the server's endpoint, such as `http://127.0.0.1:8080/inference`, with the model and authentication configured on the server.

Install Git, CMake and Visual Studio 2022 C++ Build Tools. In PowerShell, build [whisper.cpp](https://github.com/ggml-org/whisper.cpp/tree/master/examples/server), download a multilingual model and start the server:

```powershell
git clone https://github.com/ggml-org/whisper.cpp.git
cd whisper.cpp
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_SERVER=ON
cmake --build build --config Release --target whisper-server --parallel
Invoke-WebRequest -Uri https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-small.bin -OutFile models/ggml-small.bin
.\build\bin\Release\whisper-server.exe -m models\ggml-small.bin --host 127.0.0.1 --port 8080 -l auto
```

###
### Use

Configure **Push to Talk Key** in Settings. Hold the key, wait for **Listening**, then speak. Release to submit. The AI service's text results appears in a popup.

Closing the popup during processing cancels the request. Hovering pauses the visibility countdown. **Web search** is off by default.

Enable **Track in Background** to continue using voice control and receiving text results after closing the Dashboard.

###

---

# Frequently Asked Questions & Troubleshooting

###
### How do achievements appear on the Dashboard?
They update automatically when `lymalinkd` is running and the game executable and installation directory paths are correctly configured.
- The executable path **MUST** be set correctly. The background service only scans when a game is actively being played; otherwise, it sleeps and only checks for the presence of the configured executables.
- The installation directory path **MUST** be set correctly. Path is used to detect install-dir based achievement files, including NemirtingasGalaxyEmulator, Tenoke, SOVEREIGN and ALI213.

###
### How do I check if I have configured my target correctly?
- Start the game and check the sidebar; the running game should be detected.
- Open the target details and check that 'Status' shows the 'Installed' state.
- Open the target details and check that 'Achievement data' shows the 'Found' state. Note that this may display 'Missing' until the game is launched for the first time and the emulator creates the achievement data.

If all of the above conditions are met, you are good to go. If not, then double check the target settings.

###
### Where does Lymalink store achievement data?
Lymalink saves its own achievement data in a local SQLite database named `lymalink_database`.
- By default, it is stored at `%APPDATA%\Lymalink\lymalink_database`. If you selected a custom database location in Settings, the database is stored in that folder instead.
- The database contains your tracked targets, achievement lists, unlock states and dates, playtime, hidden target state, and the paths Lymalink uses to find emulator achievement files.

###
### Why are achievements not being detected?
If your progress does not update:
- Check the service status displayed on the sidebar; it should show a solid or breathing green indicator. You can also try restarting the background service on the Settings page.
- Ensure that your gaming session is detected by the service during gameplay by viewing the status on the sidebar. If it is not detected, verify that the executable path is set correctly by opening the target details and checking that the Status shows 'Installed'. You can change the executable installation path from the target details page by clicking the settings gear icon at the top and selecting "Edit Executable Location".
- Open the target details and check that the 'Achievement data' status shows 'Found'.
* **Note:** 'Achievement data' may display 'Missing' until the game is launched for the first time and the emulator creates the achievement data.

###
### I can hear the notification sound, but I don't see the achievement overlay. What's wrong?
If the sound plays but the visual notification is missing, consider the following:
- **Overlay support:** The Windows overlay currently supports Vulkan, OpenGL, Direct3D 9, Direct3D 10, Direct3D 11, and Direct3D 12.
- **Beta Phase Limitations:** The in-game notification overlay is complex and highly experimental. Since Lymalink is currently in beta, the overlay may require platform-specific tweaks to display correctly depending on your system configuration.
- **Test the Overlay:** You can trigger a manual test notification from the **Settings** page under the **Background Service** section. Note that for the test to work, your game **must be running** and correctly configured so that Lymalink detects your active gaming session.
- **Administrator privileges:** Prefer running games without administrator privileges. If a game must run as administrator, Lymalink and background service must also run as administrator for the overlay to work.

If you encounter any bugs, rendering issues, or if the overlay does not appear on your specific setup, please report them in our repository's **Issues** section.

###
### Why does Windows Defender flag Lymalink backend files?
This can happen as a false positive with programs that provide in-game overlays or run in the background.

- Lymalink's backend updates current-user Windows settings so the background service can start with Windows, and it also registers the Vulkan overlay so achievement popups can appear inside games. The `lymalink-overlay-injector.exe` helper program is used to load the overlay into the running game process. Antivirus tools sometimes treat this kind of behavior as suspicious because similar techniques can also be used by unwanted software.
- Lymalink uses these actions only for background achievement tracking and in-game notifications. If you are unsure, you can always review the source code and compile Lymalink yourself from the official Lymalink repository.

###
### Can I use Lymalink without the Dashboard?
Yes. In Settings, you can allow the background service to run independently by enabling 'Track in Background'. The Dashboard is entirely optional once tracking has been configured.
AI Assistant API voice control and text results also remain available while the background service is running and the configured AI and transcription services are reachable.

###
### Lymalink was not active during gameplay, and I may have missed an achievement!
No worries. Lymalink scans your achievement file every time you launch the game, so your progress will automatically update.

TIP: You can manually "unlock" achievements on the target details page. Simply click the achievement icon and set the desired date and time.

###
### Which emulator created achievement files are currently supported?
Lymalink currently fully/partially supports parsing local achievement files generated by emulators listed below:
- **CODEX**
- **RUNE**
- **GOLDBERG**
- **RELOADED**
- **SmartSteamEmu**
- **Tenoke**
- **SOVEREIGN**
- **ALI213**
- **NemirtingasGalaxyEmulator 1.4.2/1.9.2 (GOG - Requires Steam equivalent achievements)**

###
### Do I need a Steam API key?
* **For Steam Import:** **Yes.** If you want to use the Steam Import feature to fetch your library and official achievements, you must configure your Steam ID and Steam Web API key in the Settings menu.
* **For Emulator created achievement files:** No. Achievement file tracking does not require a Steam API key, as covers and baseline achievement lists are downloaded from publicly accessible APIs.

###
### Why is AI Assistant API not responding?
Check that the feature is enabled and the background service is running. Verify both services' protocols, addresses, models and credentials, and confirm they are reachable. For capture errors, check the selected microphone, mute state and Windows desktop-app microphone permission. If the push-to-talk key is unavailable, choose another key combination in Settings.

###
### Support & Development
Development updates, releases, and source code are available on our official GitHub repository. If you encounter any issues, please report them in the repository **Issues** section. You can access it by clicking the GitHub link on the sidebar.
