#########################################################
# File: build.py
# Date: 2026-12-18
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Builds the private AI Assistant executable
#              and runtime bundle
#########################################################

import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import sysconfig
import time
import venv

from src.runtime_logging import log_path

SOURCE = Path(__file__).resolve().parent
BUILD_ROOT = SOURCE / "build"

EXCLUDED_PACKAGES = {"regex", "dateparser", "htmldate"}
TRAFILATURA_ORIGINAL_SHA256 = "004fc61c2995f7b9eebe16d3038ae6dc640e2521138fe1f819da5a57094efebc"
TRAFILATURA_PATCHED_SHA256 = "9a578437e621f25c2edd75c563e93185a78bebc702a2d307f6fa489d097cbc48"
SOUNDCARD_ORIGINAL_SHA256 = "5ab62ea6bd3d3d2ae495241e5e7b9de5cdbd9076d4809ebbadb1ea03f463dde6"
SOUNDCARD_PATCHED_SHA256 = "2ec02a34ea392446676bd4f97ebf498c0e58e280edf06f0d71a593817cf0a147"

#####################################################################

def prepare_dependencies(environment: Path) -> None:
    metadata = next(environment.rglob("trafilatura-2.4.0.dist-info"))
    path = metadata.parent / "trafilatura" / "metadata.py"
    original = path.read_bytes()
    digest = hashlib.sha256(original).hexdigest()
    if digest == TRAFILATURA_PATCHED_SHA256:
        return
    if digest != TRAFILATURA_ORIGINAL_SHA256:
        raise RuntimeError("Trafilatura metadata.py differs from the reviewed 2.4.0 source.")

    patched = original.replace(b"from htmldate import find_date\n", b"", 1)
    patched = patched.replace(
        b"\nimport json\n",
        b"\n# Modified by Lymalink: defer publication-date dependency loading.\nimport json\n", 1,
    )
    patched = patched.replace(
        b"    # extract date with external module htmldate\n",
        b"    # Load date dependencies only when metadata extraction requests them.\n"
        b"    from htmldate import find_date\n\n"
        b"    # extract date with external module htmldate\n", 1,
    )
    if hashlib.sha256(patched).hexdigest() != TRAFILATURA_PATCHED_SHA256:
        raise RuntimeError("Trafilatura patch does not match the reviewed result.")
    path.write_bytes(patched)

#####################################################################

def prepare_windows_audio(environment: Path) -> None:
    metadata = next(environment.rglob("soundcard-0.4.6.dist-info"))
    path = metadata.parent / "soundcard" / "mediafoundation.py"
    original = path.read_bytes()
    digest = hashlib.sha256(original).hexdigest()
    if digest == SOUNDCARD_PATCHED_SHA256:
        return
    if digest != SOUNDCARD_ORIGINAL_SHA256:
        raise RuntimeError("SoundCard mediafoundation.py differs from the reviewed 0.4.6 source.")

    # Keep upstream's extensible-format checks and accept plain PCM/float headers
    # Plain WAVEFORMATEX buffers have no Samples or SubFormat fields to write
    start = original.index(b"        # It's a WAVEFORMATEXTENSIBLE")
    end = original.index(b"        channels = len(set(self.channelmap))", start)
    checks = original[start:end]
    patched = original.replace(checks,
        b"        # Modified by Lymalink: support plain WASAPI PCM/float mix formats.\n"
        b"        format_tag = ppMixFormat[0][0].Format.wFormatTag\n"
        b"        if format_tag == 0xFFFE:\n"
        + b"".join(b"    " + line if line.strip() else line
                   for line in checks.splitlines(keepends=True))
        + b"        elif format_tag in (1, 3):\n"
        b"            # Request float32 through WASAPI's existing conversion flags.\n"
        b"            ppMixFormat[0][0].Format.wFormatTag = 3\n"
        b"            ppMixFormat[0][0].Format.cbSize = 0\n"
        b"        else:\n"
        b"            _ole32.CoTaskMemFree(ppMixFormat[0])\n"
        b"            raise RuntimeError(f'Unsupported WASAPI mix format: tag=0x{format_tag:04x}')\n\n", 1,
    )
    patched = patched.replace(
        b"        ppMixFormat[0][0].Samples=dict(wValidBitsPerSample=32)\n",
        b"        if format_tag == 0xFFFE:\n"
        b"            ppMixFormat[0][0].Samples=dict(wValidBitsPerSample=32)\n", 1,
    )
    if hashlib.sha256(patched).hexdigest() != SOUNDCARD_PATCHED_SHA256:
        raise RuntimeError(f"SoundCard patch does not match the reviewed result: {hashlib.sha256(patched).hexdigest()}")
    path.write_bytes(patched)

#####################################################################

def write_dependency_versions(python: Path, output: Path, work: Path) -> None:
    frozen = subprocess.run(
        [str(python), "-m", "pip", "freeze"], capture_output=True, text=True, check=True,
    ).stdout
    (work / "requirements.build.lock.txt").write_text(frozen, encoding="utf-8")
    (output / "requirements.lock.txt").write_text(
        "".join(line + "\n" for line in frozen.splitlines()
                if line.split("==", 1)[0].lower() not in EXCLUDED_PACKAGES), encoding="utf-8",
    )

#####################################################################

def build(mode) -> Path:
    # Keep build outputs and the private environment inside this module
    source = SOURCE
    platform_root = BUILD_ROOT / "windows" if os.name == "nt" else BUILD_ROOT
    mode_root = platform_root / mode
    output = mode_root / "bin" / "ai-assistant"
    if not output.resolve().is_relative_to(BUILD_ROOT):
        raise ValueError("Build output must stay inside ai-assistant-api/build/.")

    work = mode_root / "work"
    environment = work / "venv"
    python = environment / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
    requirements = source / "requirements.txt"
    stamp = work / "requirements.sha256"

    # Refresh the private build environment when its inputs change
    signature = hashlib.sha256(
        requirements.read_bytes() + sys.version.encode() + Path(__file__).read_bytes()
    ).hexdigest()
    if not python.is_file() or not stamp.is_file() or stamp.read_text() != signature:
        if environment.exists():
            shutil.rmtree(environment)
        stamp.unlink(missing_ok=True)
        venv.EnvBuilder(with_pip=True).create(environment)
        subprocess.run([str(python), "-m", "pip", "install", "-r", str(requirements)], check=True)
    prepare_dependencies(environment)
    if os.name == "nt":
        prepare_windows_audio(environment)
    stamp.write_text(signature)

    # Build the private runtime
    command = [
        str(python), "-m", "PyInstaller", "--noconfirm", "--clean", "--onedir",
        "--name", "ai-assistant", "--distpath", str(output.parent),
        "--workpath", str(work / "objects"), "--specpath", str(work),
        "--paths", str(source), "--recursive-copy-metadata", "ddgs",
        "--copy-metadata", "trafilatura", "--collect-data", "trafilatura",
    ]
    for module in (*sorted(EXCLUDED_PACKAGES), "lxml.isoschematron",
                   "trafilatura.cli", "trafilatura.cli_utils", "trafilatura.meta"):
        command.extend(["--exclude-module", module])
    for package in ("ddgs", "primp", "certifi", "soundcard"):
        command.extend(["--collect-all", package])
    command.append(str(source / "main.py"))
    build_environment = dict(os.environ, PYINSTALLER_CONFIG_DIR=str(work / "cache"))
    subprocess.run(command, env=build_environment, check=True)

    # Record the build mode for runtime logging and name the deployed executable
    suffix = ".exe" if os.name == "nt" else ""
    (output / ("ai-assistant" + suffix)).rename(output / ("lymalink-ai-assistant" + suffix))
    (output / "build-mode.txt").write_text(mode, encoding="utf-8")

    write_dependency_versions(python, output, work)

    # Keep the installed packages' original notices with the Python runtime
    licenses = output / "licenses"
    licenses.mkdir(exist_ok=True)
    for metadata in environment.rglob("*.dist-info"):
        distribution = metadata.name.removesuffix(".dist-info")
        package = distribution.rsplit("-", 1)[0].replace("_", "-").lower()
        if package in EXCLUDED_PACKAGES:
            continue
        for path in metadata.rglob("*"):
            relative = path.relative_to(metadata)
            if path.is_file() and any(word in str(relative).lower()
                                      for word in ("license", "licence", "copying", "notice", "authors")):
                target = licenses / metadata.name / relative
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(path, target)
        extra_notices = source / "licenses" / distribution
        if extra_notices.is_dir():
            shutil.copytree(extra_notices, licenses / metadata.name, dirs_exist_ok=True)

    for path in (Path(sysconfig.get_path("stdlib")) / "LICENSE.txt",
                 Path(sys.base_prefix) / "LICENSE.txt"):
        if path.is_file():
            shutil.copyfile(path, licenses / "Python-LICENSE.txt")
            break
    else:
        raise FileNotFoundError("Python LICENSE.txt was not found.")

    return output

#####################################################################

def clean() -> None:
    if BUILD_ROOT.exists():
        shutil.rmtree(BUILD_ROOT)
    for directory, subdirectories, _ in os.walk(SOURCE):
        if "__pycache__" in subdirectories:
            shutil.rmtree(Path(directory) / "__pycache__")
            subdirectories.remove("__pycache__")
    print("AI Assistant build directory cleaned.")

#####################################################################

def install_directory() -> Path:
    if os.name == "nt":
        return Path(os.environ["LOCALAPPDATA"]) / "Programs" / "Lymalink" / "ai-assistant"

    return Path.home() / ".local" / "lib" / "lymalink" / "ai-assistant"

#####################################################################

def follow_logs() -> None:
    path = log_path()
    print(f"Following {path}", flush=True)
    position = 0
    identity = None
    try:
        while True:
            try:
                with path.open(encoding="utf-8", errors="replace") as stream:
                    status = os.fstat(stream.fileno())
                    current_identity = (status.st_dev, status.st_ino)

                    # Restart reading when rotation replaces or truncates the file
                    if current_identity != identity or status.st_size < position:
                        position = 0

                    identity = current_identity
                    stream.seek(position)
                    print(stream.read(), end="", flush=True)
                    position = stream.tell()
            except FileNotFoundError:
                pass

            time.sleep(0.5)
    except KeyboardInterrupt:
        pass

#####################################################################

def main() -> None:
    # Share the same commands between the Linux and Windows wrappers
    parser = argparse.ArgumentParser(description="Build and deploy AI Assistant.")
    commands = parser.add_subparsers(dest="command")
    for name in ("clean", "debug", "release", "uninstall", "logs"):
        commands.add_parser(name)
    deployment = commands.add_parser("deploy")
    deployment.add_argument("--debug", action="store_true")
    arguments = parser.parse_args()

    if arguments.command is None:
        parser.print_help()
    elif arguments.command == "clean":
        clean()
    elif arguments.command in ("debug", "release"):
        build(arguments.command)
    elif arguments.command == "deploy":
        # Replace the entire bundle so executable and dependencies stay together
        clean()
        output = build("debug" if arguments.debug else "release")
        destination = install_directory()
        if destination.exists():
            shutil.rmtree(destination)
        shutil.copytree(output, destination)
        print(f"Deployed AI Assistant to {destination}")
    elif arguments.command == "uninstall":
        # Remove the deployed bundle without touching logs or settings
        destination = install_directory()
        if destination.exists():
            shutil.rmtree(destination)
        print(f"Removed AI Assistant from {destination}")
    elif arguments.command == "logs":
        follow_logs()

#####################################################################

if __name__ == "__main__":
    main()
