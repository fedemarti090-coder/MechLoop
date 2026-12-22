clear

cmake --build build

if ($LASTEXITCODE -eq 0) {
    .\build\MechLoop.exe
}