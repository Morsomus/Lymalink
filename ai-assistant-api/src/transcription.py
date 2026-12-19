#########################################################
# File: transcription.py
# Date: 2026-12-18
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Sends audio to configured transcription services
#########################################################

import re
from urllib.parse import urlsplit

import requests

#####################################################################

def transcribe(wav, config, filename="question.wav", content_type="audio/wav") -> str:
    # Validate the configured endpoint before sending recorded audio.
    endpoint = config["transcriptionUrl"]
    url = urlsplit(endpoint)
    if (url.scheme not in ("http", "https") or not url.hostname
            or url.username or url.password or url.query or url.fragment):
        raise ValueError("Invalid transcription URL.")

    language = config.get("spokenLanguage", "auto")
    protocol = config.get("transcriptionProtocol", "openai")
    if protocol not in ("whispercpp", "openai"):
        raise ValueError("Invalid transcription protocol.")
    api_key = config.get("transcriptionApiKey", "")
    data = {"response_format": "json"}
    if protocol == "whispercpp" or language != "auto":
        data["language"] = language
    if protocol == "openai":
        model = config.get("transcriptionModel", "whisper-1").strip()
        if not model:
            raise ValueError("Transcript model is required for OpenAI Compatible.")
        data["model"] = model
    headers = {"Authorization": f"Bearer {api_key}"} if api_key else {}

    # Upload recorded WAV directly from memory using multipart form data.
    try:
        with requests.post(
            endpoint,
            files={"file": (filename, wav, content_type)},
            data=data,
            headers=headers,
            timeout=120,
            allow_redirects=False,
        ) as response:
            if not 200 <= response.status_code < 300:
                raise ValueError(f"HTTP {response.status_code}: {response.text}")
            if len(response.content) > 1024 * 1024:
                raise ValueError("Transcription response exceeds 1 MiB.")

            # Require usable text and discard Whisper's blank-audio marker.
            result = response.json()
            text = result.get("text") if isinstance(result, dict) else None
            if not isinstance(text, str):
                raise ValueError("Speech service returned no text field.")
            text = re.sub(r"\[BLANK_AUDIO\]", "", text, flags=re.IGNORECASE).strip()
            if not text:
                raise ValueError("No speech detected. Check microphone selection, mute state and audio routing.")
            if len(text) > 16000:
                raise ValueError("Transcription exceeds 16,000 characters.")

    except (requests.RequestException, ValueError) as error:
        # Include the endpoint so connection errors can be traced to settings.
        message = f"Speech transcription failed ({endpoint}): {error}"
        if isinstance(error, requests.ConnectionError):
            message += " Check the transcription service and URL."
        if api_key:
            message = message.replace(api_key, "[redacted]")
        raise RuntimeError(message) from error

    return text
