param(
  [ValidateSet("native", "esp32")]
  [string]$Environment = "native"
)

$projectRoot = Split-Path -Parent $PSScriptRoot
$platformio = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\platformio.exe"
$projectConfig = Join-Path $PSScriptRoot "platformio-test.ini"

if (-not (Test-Path $platformio)) {
  throw "PlatformIO CLI was not found at $platformio"
}

& $platformio test --project-dir $projectRoot --project-conf $projectConfig --environment $Environment
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}
