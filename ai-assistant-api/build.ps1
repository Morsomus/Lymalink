#########################################################
# File: build.ps1
# Date: 2026-12-19
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Runs AI Assistant build and deployment commands
#########################################################

param(
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$BuildArguments
)

$ErrorActionPreference = "Stop"

& python (Join-Path $PSScriptRoot "build.py") @BuildArguments
exit $LASTEXITCODE
