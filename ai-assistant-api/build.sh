#!/usr/bin/env bash
#########################################################
# File: build.sh
# Date: 2026-12-19
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Runs AI Assistant build and deployment commands
#########################################################

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec python3 "$SCRIPT_DIR/build.py" "$@"
