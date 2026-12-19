# Linux Installer Build

Builds a self-extracting, user-level Linux installer for Lymalink.

The generated `.run` installs into the current user's home directory. Do not run
it with `sudo`; the install script rejects root.

## Target

- Build hosts: Linux `x86_64` systems with the required build dependencies
- Install targets: compatible Linux `x86_64` systems
- Install scope: current user only
- Frontend Qt runtime: bundled privately from the build host, never lower than
  `6.8.0`
- Flatpak VulkanLayer extension branches: `25.08` and `26.08`
- Overlay architecture support: native x86_64, native i386, Flatpak
  x86_64, and Flatpak i386

The installer bundles the frontend Qt runtime manually from the build host
`qmake` paths, plus the ICU runtime libraries detected on the build host so Qt
can load the exact ICU SONAME it was built against. Frontend Qt libraries, Qt
plugins, and QML imports are private to the frontend wrapper. It does not bundle
system libraries such as OpenSSL, libstdc++, GL, D-Bus, or `systemd`.

Flatpak is required because the installer builds and installs Flatpak
VulkanLayer extensions used by Flatpak games. The matching Freedesktop i386 SDK
extensions are required for Flatpak i386 overlay libraries. Native i386 overlay
libraries are built separately against the build host's multilib toolchain and
i386 development libraries. If Flatpak or extension installation fails, the
installer fails.

## Build Requirements

Install component build requirements first:

- [Frontend requirements](../../frontend/README.md#dependencies)
- [Backend requirements](../../backend/README.md#dependencies)
- [Overlay requirements](../../backend-overlay/README.md#dependencies)
- [AI Assistant API requirements](../../ai-assistant-api/README.md#requirements)

Installer-only packages, using your distro package manager:

```bash
binutils coreutils flatpak makeself
```

## Build Installer

Run from repository root:

```bash
installer/linux/build.sh
```

`build.sh` detects the build host from `/etc/os-release` and writes that tag
into the generated installer filename. There is no distro whitelist.

Build flow:

1. Builds frontend, backend, AI Assistant API module, and native x86_64/i386 overlay release artifacts.
2. Builds Flatpak x86_64/i386 overlay artifacts.
3. Stages payload in `installer/linux/build/lymalink-release/`.
4. Bundles frontend Qt libraries, plugins, QML imports, and ICU runtime.
5. Stages the AI Assistant API bundle.
6. Stores frontend build Qt version in payload metadata.
7. Builds Flatpak VulkanLayer extension bundle with x86_64 and i386 libraries.
8. Creates self-extracting installer with `makeself`.

Version comes from root [VERSION](../../VERSION).

## Output

```text
installer/linux/build/
├── flatpak-work/
├── lymalink-release/
└── lymalink-installer-<VERSION>-<DISTRO>-x86_64.run
```

Distribute:

```text
installer/linux/build/lymalink-installer-<VERSION>-<DISTRO_VERSION>-x86_64.run
```

## Target Runtime Requirements

Target systems need:

- Flatpak
- Native runtime libraries needed by backend and overlay, such as Vulkan, GL,
  D-Bus, `systemd`, GDK Pixbuf, and sdbus-c++
- AI Assistant API voice input needs `libpulse` and a running PulseAudio-compatible
  server, including PipeWire's PulseAudio server
- 32-bit Vulkan/GL/GDK Pixbuf/libstdc++ runtime libraries for native 32-bit
  overlay support
- Frontend host libraries intentionally not bundled, such as OpenSSL,
  libstdc++, desktop display libraries, and GPU driver stack

Frontend Qt/QML must come from the bundled payload. When the payload is
incomplete, the installer reports a bad build payload and exits. When host
runtime libraries are missing, the installer prints missing `.so` names and a
best-effort package command for the detected package manager.

## Test Install

Run as normal desktop user:

```bash
chmod +x installer/linux/build/lymalink-installer-<VERSION>-<DISTRO>-x86_64.run
installer/linux/build/lymalink-installer-<VERSION>-<DISTRO>-x86_64.run
```

Install script checks before copying files:

- Required payload files
- Frontend private Qt runtime and QML payload
- ELF runtime dependencies with `ldd`, including frontend binary, Qt plugins,
  QML plugins, and native overlay libraries
- Flatpak extension bundle

The installer reloads user `systemd` units. It does not enable or start
`lymalinkd.service`; desktop app controls backend activation.

## Installed Files

| Payload | Destination |
|---------|-------------|
| `Lymalink`, `lymalinkd`, `lymalink-overlay`, `uninstall-lymalink` | `~/.local/bin/` |
| Frontend binary, Qt runtime, QML imports, plugins, ICU, and Qt build metadata | `~/.local/lib/lymalink/frontend/` |
| AI Assistant API executable, runtime and dependencies | `~/.local/lib/lymalink/ai-assistant/` |
| Native x86_64 and launcher overlay `.so` files | `~/.local/lib/` |
| Native i386 overlay `.so` files | `~/.local/lib/i386-linux-gnu/` |
| Vulkan manifests | `${XDG_DATA_HOME:-~/.local/share}/vulkan/implicit_layer.d/lymalink_overlay.x86_64.json`, `lymalink_overlay.x86.json` |
| Icon and desktop entry | `${XDG_DATA_HOME:-~/.local/share}/icons/`, `applications/` |
| Sounds and test icon | `${XDG_DATA_HOME:-~/.local/share}/Lymalink/` |
| `lymalinkd.service` | `${XDG_CONFIG_HOME:-~/.config}/systemd/user/` |
| Flatpak VulkanLayer extension with x86_64 and i386 libraries | User Flatpak installation |

If `~/.local/bin` is missing from `PATH`, installer adds a managed block to
`~/.bash_profile`, `~/.profile`, and `~/.bashrc`.

## Uninstall

```bash
~/.local/bin/uninstall-lymalink
```

Uninstaller removes installer-managed files, PATH blocks, notification sounds, generated images, logs, Flatpak extension, and user `systemd` unit. User configuration and database files are preserved.

## Notes

- Re-running generated installer updates existing user-level install.
- Prefer an installer built on the same or a compatible distro release.
- Release payload patches `HOME_PLACEHOLDER` to the installing user's home.
