param(
  [string]$BuildDir = "out/build",
  [switch]$EnableCef
)

$configureArgs = @("-S", ".", "-B", $BuildDir)
if ($EnableCef) {
  $configureArgs += @("-DENABLE_CEF=ON", "-DCEF_ROOT=third_party/cef")
}

& cmake @configureArgs
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& cmake --build $BuildDir --config Debug
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& ctest --test-dir $BuildDir --output-on-failure -C Debug
