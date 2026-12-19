#########################################################
# File: build.py
# Date: 2026-12-18
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Builds the private AI Assistant executable and runtime bundle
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

#####################################################################

def build(mode) -> Path:
    # Keep build outputs and the private environment inside this module.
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

    # Reinstall dependencies only when requirements or the Python version change.
    signature = hashlib.sha256(requirements.read_bytes() + sys.version.encode()).hexdigest()
    if not python.is_file():
        venv.EnvBuilder(with_pip=True).create(environment)
    if not stamp.is_file() or stamp.read_text() != signature:
        subprocess.run([str(python), "-m", "pip", "install", "-r", str(requirements)], check=True)
        stamp.write_text(signature)

    # Keep package metadata, dynamically loaded search engines and extraction data.
    command = [
        str(python), "-m", "PyInstaller", "--noconfirm", "--clean", "--onedir",
        "--name", "ai-assistant", "--distpath", str(output.parent),
        "--workpath", str(work / "objects"), "--specpath", str(work),
        "--paths", str(source), "--recursive-copy-metadata", "ddgs",
        "--recursive-copy-metadata", "trafilatura"
    ]
    for package in ("ddgs", "trafilatura", "primp", "lxml", "certifi", "soundcard"):
        command.extend(["--collect-all", package])
    command.append(str(source / "main.py"))
    build_environment = dict(os.environ, PYINSTALLER_CONFIG_DIR=str(work / "cache"))
    subprocess.run(command, env=build_environment, check=True)

    # Record the build mode for runtime logging and name the deployed executable.
    suffix = ".exe" if os.name == "nt" else ""
    (output / ("ai-assistant" + suffix)).rename(output / ("lymalink-ai-assistant" + suffix))
    (output / "build-mode.txt").write_text(mode, encoding="utf-8")

    # Ship the exact resolved dependency versions and their license files.
    with (output / "requirements.lock.txt").open("w") as lock:
        subprocess.run([str(python), "-m", "pip", "freeze"], stdout=lock, check=True)
    licenses = output / "licenses"
    licenses.mkdir(exist_ok=True)
    for metadata in environment.rglob("*.dist-info"):
        for path in metadata.rglob("*"):
            if path.is_file() and any(word in path.name.lower() for word in ("license", "copying", "notice")):
                target = licenses / metadata.name / path.relative_to(metadata)
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(path.read_bytes())

    for path in (Path(sysconfig.get_path("stdlib")) / "LICENSE.txt",
                 Path(sys.base_prefix) / "LICENSE.txt"):
        if path.is_file():
            (licenses / "Python-LICENSE.txt").write_bytes(path.read_bytes())
            break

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

                    # Restart reading when rotation replaces or truncates the file.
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
    # Share the same commands between the Linux and Windows wrappers.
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
        # Replace the entire bundle so executable and dependencies stay together.
        clean()
        output = build("debug" if arguments.debug else "release")
        destination = install_directory()
        if destination.exists():
            shutil.rmtree(destination)
        shutil.copytree(output, destination)
        print(f"Deployed AI Assistant to {destination}")
    elif arguments.command == "uninstall":
        # Remove the deployed bundle without touching logs or settings.
        destination = install_directory()
        if destination.exists():
            shutil.rmtree(destination)
        print(f"Removed AI Assistant from {destination}")
    elif arguments.command == "logs":
        follow_logs()

#####################################################################

if __name__ == "__main__":
    main()
