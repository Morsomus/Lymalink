#########################################################
# File: microphone.py
# Date: 2026-12-19
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Discovers microphones and records one voice request
#########################################################

import io
import json
import logging
import os
import sys
import threading
import time
import wave

#####################################################################

def list_microphones() -> list[dict[str, str]]:
    # Exclude playback loopbacks from the settings device list.
    import soundcard

    return [{"id": device.id, "name": device.name}
            for device in soundcard.all_microphones(include_loopback=False)]

#####################################################################

def record_pcm(preferred, stop, emit) -> bytearray:
    if sys.platform == "linux":
        # Keep PipeWire routing policy from overriding the selected source.
        os.environ["PULSE_PROP_node.dont-move"] = "true"
        os.environ["PULSE_PROP_node.dont-fallback"] = "true"

    import numpy as np
    import soundcard

    logger = logging.getLogger("lymalink.ai-assistant")

    # Match the saved device ID or use the system's default microphone.
    devices = soundcard.all_microphones(include_loopback=False)
    selected = next((device for device in devices if device.id == preferred), None)
    if selected is None:
        selected = soundcard.default_microphone() if devices else None
        if preferred:
            logger.warning("Saved microphone unavailable. Using system default")
    if selected is None:
        raise RuntimeError("No microphone is available.")

    logger.debug("Microphone selected: id=%s name=%s", selected.id, selected.name)
    pcm = bytearray()
    input_peak = 0.0

    if not stop.is_set():
        # Capture device channels and downmix locally. WASAPI requires at least
        # two channels to avoid SoundCard's single-channel capture issue.
        channels = selected.channels
        if sys.platform == "win32":
            channels = max(2, channels)

        with selected.recorder(samplerate=16000, channels=channels, blocksize=1024) as recorder:
            logger.debug("Microphone opened: sampleRate=16000 channels=%s", channels)
            emit("recording")
            deadline = time.monotonic() + 60
            next_device_check = time.monotonic() + 1

            # Downmix short chunks to mono 16-bit PCM until release or timeout.
            while not stop.is_set() and time.monotonic() < deadline:
                chunk = recorder.record(numframes=320)
                input_peak = max(input_peak, float(np.max(np.abs(chunk), initial=0)))
                mono = np.nan_to_num(chunk.mean(axis=1), nan=0.0, posinf=1.0, neginf=-1.0)
                pcm.extend((np.clip(mono, -1, 1) * 32767).astype("<i2").tobytes())

                # Detect device removal without enumerating on every chunk.
                if time.monotonic() >= next_device_check:
                    if not any(device.id == selected.id for device in
                               soundcard.all_microphones(include_loopback=False)):
                        raise RuntimeError("Selected microphone disconnected.")
                    next_device_check = time.monotonic() + 1

    logger.debug("Microphone closed: bytes=%s inputPeak=%.6f", len(pcm), input_peak)
    return pcm

#####################################################################

def record(config, request_id, emit, input_stream) -> bytes | None:
    """Record until stop, cancellation, stdin EOF, or the 60-second limit."""
    if sys.platform == "win32":
        # Windows native imports can block while another thread reads stdin.
        # Load audio libraries before starting the blocking control reader.
        import numpy
        import soundcard

    stop = threading.Event()
    cancelled = threading.Event()
    control_errors = []

    # Listen for the backend's stop or cancel command while audio is captured.
    def read_control() -> None:
        try:
            line = input_stream.readline()
            if not line:
                cancelled.set()
            else:
                command = json.loads(line.decode("utf-8"))
                if command.get("requestId") != request_id:
                    raise ValueError("Unexpected recording request ID.")
                if command.get("type") == "cancel":
                    cancelled.set()
                elif command.get("type") != "stop":
                    raise ValueError("Unknown recording command.")
        except Exception as error:
            control_errors.append(error)
            cancelled.set()
        finally:
            stop.set()

    threading.Thread(target=read_control, daemon=True).start()
    pcm = record_pcm(config.get("microphone", ""), stop, emit)

    # Discard canceled or very short recordings before attempting transcription.
    if control_errors:
        raise control_errors[0]
    if cancelled.is_set() or len(pcm) < 3200:
        logging.getLogger("lymalink.ai-assistant").debug("Recording discarded: cancelled=%s bytes=%s", cancelled.is_set(), len(pcm))
        return None
    if not any(pcm):
        raise RuntimeError("No audio signal captured. Check microphone selection, mute state and audio routing.")

    # Encode the captured PCM entirely in memory.
    output = io.BytesIO()
    with wave.open(output, "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(16000)
        wav.writeframes(pcm)
    return output.getvalue()

#####################################################################

def print_microphones() -> int:
    """Keep JSON on stdout and library diagnostics on stderr."""
    protocol = sys.stdout
    sys.stdout = sys.stderr
    logger = logging.getLogger("lymalink.ai-assistant")
    try:
        devices = list_microphones()
        logger.debug("Discovered %s microphones", len(devices))
        result = {"microphones": devices}
        code = 0
    except Exception as error:
        logger.error("Microphone discovery failed: %s", error)
        result = {"microphones": [], "error": str(error)}
        code = 1

    protocol.write(json.dumps(result, ensure_ascii=False) + "\n")
    protocol.flush()
    return code
