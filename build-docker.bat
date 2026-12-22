@echo off
rem Windows: needs Docker Desktop. Double-click to build 3Dash.nds
cd /d "%~dp0"
docker build -t 3dash-ds-build . && docker run --rm -v "%cd%":/src 3dash-ds-build
pause
