@echo off
setlocal
cd /d "%~dp0"
docker info >nul 2>&1
if errorlevel 1 (
    echo Starting Docker Desktop...
    docker desktop start --timeout 120
    if errorlevel 1 goto failed
)
docker compose -f compose.yaml up --build --detach --wait
if errorlevel 1 goto failed
echo Store is ready at http://localhost:8080/
start "" "http://localhost:8080/"
exit /b 0
:failed
echo Startup failed. Check Docker Desktop and make sure port 8080 is available.
pause
exit /b 1
