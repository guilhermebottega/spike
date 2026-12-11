$ErrorActionPreference = 'Stop'
$projectPath = Split-Path -Parent $PSScriptRoot
python -m http.server 8765 --directory $projectPath