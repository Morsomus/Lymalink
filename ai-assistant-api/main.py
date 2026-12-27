#########################################################
# File: main.py
# Date: 2026-12-18
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Runs one AI Assistant turn over the backend JSON protocol
#########################################################

import json
import os
import re
import sys
import time
from typing import Any

from src.transcription import transcribe
from src.runtime_logging import configure_logging

#####################################################################

def split_answer_sources(answer, known_urls) -> tuple[str, list[str]]:
    """Keep cited tool URLs in order and move recognizable source lists out of the body."""
    lines = answer.splitlines(keepends=True)
    sources = []
    seen = set()
    headings = []
    fence = None
    url_pattern = re.compile(r"https?://[^\s<>\"'`\[\]]+")

    # Recognize source headings and cited URLs outside Markdown code blocks.
    for index, line in enumerate(lines):
        marker = re.match(r"^ {0,3}(`{3,}|~{3,})(.*)$", line)
        if fence:
            if (marker and marker[1][0] == fence[0]
                    and len(marker[1]) >= fence[1] and not marker[2].strip()):
                fence = None
            continue

        if marker:
            fence = (marker[1][0], len(marker[1]))
            continue

        if line.startswith(("    ", "\t")):
            continue

        if re.fullmatch(
            r"(?:#{1,6}\s+)?(?:\*\*|__)?(?:sources|references|citations)"
            r"\s*:?(?:\*\*|__)?\s*:?\s*(?:#+)?",
            line.strip(), re.IGNORECASE,
        ):
            headings.append(index)

        # Ignore inline code, and tolerate Markdown closing brackets and prose
        # punctuation without accepting a prefix of a different URL.
        text = re.sub(r"(`+).*?\1", "", line)
        for match in url_pattern.finditer(text):
            url = match[0]
            while url:
                if url in known_urls:
                    if url not in seen:
                        sources.append(url)
                        seen.add(url)
                    break
                if url[-1] not in ".,;:!?)]}":
                    break
                url = url[:-1]

    # Remove source-list lines while preserving any following prose.
    removed = set()
    for heading in headings:
        last_entry = None
        for index in range(heading + 1, len(lines)):
            text = lines[index].strip()
            if not text:
                continue
            bullet = re.match(r"(?:[-*+]|\d+[.)]|\[\d+\])\s+", text)
            if bullet:
                text = text[bullet.end():]

            # Accept bare URLs, autolinks, Markdown links, and labelled list
            # entries. Leave subsequent prose and code untouched. URL validity
            # controls the drawer's contents, not recognition of the source list.
            if ((bullet or text.startswith(("http://", "https://", "<http", "[")))
                    and url_pattern.search(text)):
                last_entry = index
            else:
                break
        if last_entry is not None:
            removed.update(range(heading, last_entry + 1))

    body = "".join(line for index, line in enumerate(lines) if index not in removed).strip()
    if body:
        return body, sources
    return answer, sources

#####################################################################

def main() -> int:
    # Keep protocol output separate from library diagnostics.
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
    protocol = sys.stdout
    sys.stdout = sys.stderr
    request_id = 0
    api_key = ""
    transcription_api_key = ""
    logger = configure_logging()
    started = time.monotonic()
    logger.debug("Voice request started")

    # Keep every protocol event tied to its request and redact error details.
    def emit(event, **fields) -> None:
        data = {"type": event, "requestId": request_id, **fields}
        if event == "error":
            for key in sorted({api_key, transcription_api_key}, key=len, reverse=True):
                if key:
                    data["error"] = data["error"].replace(key, "[redacted]")
        if event == "error":
            logger.error("Request %s: %s", request_id, data["error"], exc_info=True)
        elif event == "status":
            logger.debug("Request %s: %s", request_id, fields["status"])
        elif event == "transcript":
            logger.debug("Request %s transcript: %s", request_id, fields["text"])
        elif event == "completed":
            logger.debug("Request %s answer: %s", request_id, fields["answer"])
            logger.debug("Request %s completed", request_id)

        protocol.write(json.dumps(data, ensure_ascii=False) + "\n")
        protocol.flush()

    # Translate chat-core progress output into popup status events.
    def progress(*args, **kwargs) -> None:
        message = " ".join(str(value) for value in args).strip()
        for prefix, status in (("[Searching:", "Searching"), ("[Reading:", "Reading"),
                               ("[Forming final answer]", "Forming answer")):
            if message.startswith(prefix):
                emit("status", status=status)
                break

    try:
        # Unbuffered reads avoid prefetching control messages and allow the
        # daemon reader to remain blocked safely when the capture limit expires.
        input_stream = open(sys.stdin.fileno(), "rb", buffering=0, closefd=False)
        request = json.loads(input_stream.readline().decode("utf-8"))
        request_id = request["requestId"]
        config = request["config"]

        # Environment-based credentials take precedence over the saved value.
        api_key = config.get("apiKey", "")
        key_environment = config.get("apiKeyEnv")
        if key_environment:
            api_key = os.environ.get(key_environment, "")
        transcription_api_key = config.get("transcriptionApiKey", "")
        transcription_key_environment = config.get("transcriptionApiKeyEnv")
        if transcription_key_environment:
            transcription_api_key = os.environ.get(transcription_key_environment, "")
        configure_logging(api_key, transcription_api_key)
        if key_environment and not api_key:
            raise ValueError(f"Environment variable {key_environment} is not set.")
        if transcription_key_environment and not transcription_api_key:
            raise ValueError(f"Environment variable {transcription_key_environment} is not set.")
        config["transcriptionApiKey"] = transcription_api_key

        from src.microphone import record

        wav = record(config, request_id, emit, input_stream)
        if wav is None:
            emit("skipped")
            return 0

        emit("status", status="Transcribing")

        # Load chat/search libraries after capture so they do not delay opening the mic.
        from src import chat_core as core

        # Restore bounded conversation state and apply this request's settings.
        state = request.get("state", {})
        core.history = state.get("history", [])[-core.MAX_HISTORY_MESSAGES:]
        core.known_urls = set(state.get("knownUrls", []))
        core.LANGUAGE = ("the same language as the user's question"
                         if config["language"] == "auto" else config["language"])
        core.DEBUG = False
        core.ENABLE_TOOLS = config["webEnabled"]
        logger.debug("Request %s model=%s protocol=%s web=%s", request_id,
                     config["model"], config["protocol"], core.ENABLE_TOOLS)
        core.print = progress

        # Validate generation limits before constructing the API provider.
        max_tokens = config.get("maxTokens")
        if max_tokens is not None:
            max_tokens = int(max_tokens)
            if max_tokens <= 0:
                raise ValueError("--max-tokens must be positive")

        retries = int(config.get("rateLimitRetries", 0))
        if not 0 <= retries <= 5:
            raise ValueError("--rate-limit-retries must be between 0 and 5")

        provider_config = core.ProviderConfig(
            base_url=config["baseUrl"], model=config["model"], api_key=api_key,
            reasoning_effort=config.get("reasoningEffort"),
            final_reasoning_effort=config.get("finalReasoningEffort"),
            replay_reasoning=config.get("replayReasoning", False),
            max_tokens=max_tokens, rate_limit_retries=retries,
        )
        provider_type = core.OpenAICompatibleProvider if config["protocol"] == "openai" else core.OllamaProvider
        core.provider = provider_type(provider_config)
        complete = core.chat

        # Publish thinking and synthesis stages around model requests.
        def chat(messages, available_tools, think=True) -> dict[str, Any]:
            emit("status", status="Thinking" if think else "Forming answer")
            return complete(messages, available_tools, think=think)

        core.chat = chat

        # Transcribe the captured audio, then submit its text to the model.
        question = transcribe(wav, config)
        emit("transcript", text=question)
        answer = core.answer_question(question)
        if not answer:
            raise RuntimeError("API returned an empty final answer.")

        # Retain completed turns within the conversation history limit.
        core.history.extend([
            {"role": "user", "content": question},
            {"role": "assistant", "content": answer[:6000]},
        ])
        del core.history[:-core.MAX_HISTORY_MESSAGES]

        # Return clean answer text, collapsible sources and the next turn's state.
        body, sources = split_answer_sources(answer, core.known_urls)
        emit("completed", answer=body, sources=sources, state={
            "history": core.history, "knownUrls": sorted(core.known_urls),
        })
        return 0

    except Exception as error:
        emit("error", error=str(error) or type(error).__name__)
        return 1
    finally:
        logger.debug("Request %s duration=%.3fs", request_id, time.monotonic() - started)

#####################################################################

if __name__ == "__main__":
    # Device discovery and text CLI modes bypass the voice-request protocol.
    if sys.argv[1:] == ["--list-microphones"]:
        sys.stdout.reconfigure(encoding="utf-8")
        sys.stderr.reconfigure(encoding="utf-8")
        configure_logging()
        from src.microphone import print_microphones

        raise SystemExit(print_microphones())
    elif len(sys.argv) > 1:
        from src import chat_core as core

        if sys.argv[1] == "--cli":
            del sys.argv[1]
        core.main()
    else:
        raise SystemExit(main())
