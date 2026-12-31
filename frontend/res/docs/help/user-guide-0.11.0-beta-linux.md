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
      - Select **Prefix Location** and choose `drive_c` or equivalent inside your Wine, Proton, or Bottle prefix which contains or will contain the emulator's achievement file.
      - Select **Game Executable**, Lymalink uses it to detect when the game is running.
      - For Tenoke, SOVEREIGN, ALI213 or NemirtingasGalaxyEmulator, enable **Install-dir emulator used** and select **Game Installation Directory** so Lymalink can scan its achievement files.
   2. **Specify achievement file manually (Advanced):**
      - Select the emulator type, choose the achievement file or folder, and select **Game Executable**.
5. Click **Confirm**.

###

Example prefix locations:

- **Wine:** `/home/<user>/.wine/drive_c`
- **Flatpak Bottles:** `/home/<user>/.var/app/com.usebottles.bottles/data/bottles/bottles/games/drive_c/`
- **Flatpak Heroic Launcher:** `/home/<user>/Games/Heroic/Prefixes/Helltaker/drive_c`
- **Heroic prefix scan root:** `/home/<user>/Games/Heroic/Prefixes`

###

Use the Heroic prefix scan root when you want Lymalink to scan all game prefixes below that folder.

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

It is highly recommended to verify that achievement overlay notifications are working correctly. First, configure any required launcher-specific environment variables as described below. After adding or modifying environment variables, or after updating Lymalink, restart the game launcher. If you are using Wine, you may alternatively restart the Wine environment with 'wineserver -k'
###
**Manually test notifications:** Start the game in windowed mode and use the **Send Test** button on the Settings page. A notification popup should appear inside the game. It is recommended to send several test notifications to verify stability and correct positioning.
###

**Automatic Startup Notification:** Lymalink will automatically flash a brief startup notification whenever you launch a tracked game. This serves as a quick confirmation that the overlay is hooked successfully and ready to display your achievements.

###
If notification popups cause crashes or other issues, please open an issue.
###

**Note:** Based on current testing, the best overall compatibility is achieved using the **Flatpak version of Heroic Launcher**.

**Note:** Replace **\<user\>** with your home directory username.

###
###

Type | Launcher | OpenGL setup |
| --- | --- | --- |
| **NATIVE** | **Wine command line** | Run: `lymalink-overlay wine "/path/to/game.exe"` |
| **NATIVE** | **Steam** | Add launch option: `lymalink-overlay %command%` |
| **FLATPAK** | **Heroic Launcher** - **Bottles** - **Any other Flatpak** | Add environment variable: `LD_PRELOAD=/usr/lib/extensions/vulkan/lymalink/lib/x86_64-linux-gnu/lymalink-overlay-preloader.so:/usr/lib/extensions/vulkan/lymalink/lib/i386-linux-gnu/lymalink-overlay-preloader.so` |
| **NATIVE** | **Heroic Launcher** - **Lutris** - **Any other native** | Add environment variable - replace **\<user\>**: `LD_PRELOAD=/home/<user>/.local/lib/lymalink-overlay-preloader.so:/home/<user>/.local/lib/i386-linux-gnu/lymalink-overlay-preloader.so` |

##
## AI Assistant API (Experimental)

Connects Lymalink to a local or external AI service for voice control, with text and web search results. Requires a configured AI service, a model and a separate speech transcription server.

###
### Requirements

- Running Lymalink background service and enabled AI Assistant API.
- Microphone, the PulseAudio client library and a running PulseAudio or PipeWire PulseAudio server. Library packages are `libpulse0` on Debian/Ubuntu, `pulseaudio-libs` on Fedora and `libpulse` on Arch.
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

Install Git, CMake, a C++ compiler, Make and curl using the distribution's package manager. Build [whisper.cpp](https://github.com/ggml-org/whisper.cpp/tree/master/examples/server), download a multilingual model and start the server:

```bash
git clone https://github.com/ggml-org/whisper.cpp.git
cd whisper.cpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_SERVER=ON
cmake --build build --target whisper-server --parallel
sh ./models/download-ggml-model.sh small
./build/bin/whisper-server -m models/ggml-small.bin --host 127.0.0.1 --port 8080 -l auto
```

###
### Use

Configure **Push to Talk Key** in Settings and approve the desktop binding if requested. Hold the key, wait for **Listening**, then speak. Release to submit. The AI service's text results appears in a popup.

Closing the popup during processing cancels the request. Hovering pauses the visibility countdown. **Web search** is off by default.

Enable **Track in Background** to continue using voice control and receiving text results after closing the Dashboard.

###

---

# Frequently Asked Questions & Troubleshooting

###
### How do achievements appear on the Dashboard?
They update automatically when `lymalinkd` is running and the game executable path, prefix path and installation directory paths are correctly configured.
- The prefix path **MUST** contain the achievement file within one of its subfolders.
- The executable path **MUST** be set correctly. The background service only scans when a game is actively being played; otherwise, it sleeps and only checks for the presence of the configured executables.
- The installation directory path **MUST** be set correctly. Path is used to detect install-dir based achievement files, including NemirtingasGalaxyEmulator, Tenoke, SOVEREIGN and ALI213.

###
### How do I check if I have configured my target correctly?
- Start the game and check the sidebar; the running game should be detected.
- Open the target details and check that 'Status' shows the 'Installed' state.
- Open the target details and check that 'Achievement data' shows the 'Found' state. Note that this may display 'Missing' until the game is launched for the first time and the emulator creates the achievement data. Just make sure that you have set correct **Prefix Location** for your target.

If all of the above conditions are met, you are good to go. If not, then double check the target settings.

###
### Where does Lymalink store achievement data?
Lymalink saves its own achievement data in a local SQLite database named `lymalink_database`.
- By default, it is stored at `${XDG_DATA_HOME:-~/.local/share}/Lymalink/lymalink_database`. If you selected a custom database location in Settings, the database is stored in that folder instead.
- The database contains your tracked targets, achievement lists, unlock states and dates, playtime, hidden target state, and the paths Lymalink uses to find emulator achievement files.

###
### Why are achievements not being detected?
If your progress does not update:
- Check the service status displayed on the sidebar; it should show a solid or breathing green indicator. You can also try restarting the background service on the Settings page.
- Ensure that your gaming session is detected by the service during gameplay by viewing the status on the sidebar. If it is not detected, verify that the executable path is set correctly by opening the target details and checking that the Status shows 'Installed'. You can change the executable installation path from the target details page by clicking the settings gear icon at the top and selecting "Edit Executable Location".
- Open the target details and check that the 'Achievement data' status shows 'Found'. If it shows 'Missing', ensure your prefix path is correct. The subfolders of the prefix path must contain the achievement data created by the emulator.
* **Note:** 'Achievement data' may display 'Missing' until the game is launched for the first time and the emulator creates the achievement data.

###
### I can hear the notification sound, but I don't see the achievement overlay. What's wrong?
If the sound plays but the visual notification is missing, consider the following:
- **OpenGL Games:** Unlike Vulkan games which usually work automatically, OpenGL games require an extra environment variable configuration to hook the overlay. Please refer to the **Achievement Notifications** section above and ensure the `LD_PRELOAD` environment variable or launcher options are set correctly.
- **Beta Phase Limitations:** The in-game notification overlay is complex and highly experimental. Since Lymalink is currently in beta, the overlay may require platform-specific tweaks to display correctly depending on your system configuration.
- **Tested Environment:** So far, this feature has only been tested in limited environments using the Flatpak versions of Heroic Games Launcher and Bottles, installed specifically to user directories (not system-wide). If you are using system-level installations or different launchers, compatibility may vary.
- **Test the Overlay:** You can trigger a manual test notification from the **Settings** page under the **Background Service** section. Note that for the test to work, your game **must be running** and correctly configured so that Lymalink detects your active gaming session.

If you encounter any bugs, rendering issues, or if the overlay does not appear on your specific setup, please report them in our repository's **Issues** section.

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
Check that the feature is enabled and the background service is running in a graphical desktop session. Verify both services' protocols, addresses, models and credentials, and confirm they are reachable. For capture errors, check the selected microphone, mute state and PulseAudio or PipeWire audio routing. For push-to-talk key errors, check desktop approval and the status shown in Settings, or choose another key combination. Push-to-talk key support depends on the desktop environment.

###
### Support & Development
Development updates, releases, and source code are available on our official GitHub repository. If you encounter any issues, please report them in the repository **Issues** section. You can access it by clicking the GitHub link on the sidebar.
