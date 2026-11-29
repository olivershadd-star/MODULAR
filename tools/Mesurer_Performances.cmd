@echo off
cd /d "%~dp0"
echo Mesure du moteur audio en cours. Cela peut prendre quelques minutes.
bench_audio.exe --full > performance-PC.csv
if errorlevel 1 (
 echo Echec du banc audio.
 pause
 exit /b 1
)
bench_modules.exe > performance-modules-PC.csv
if errorlevel 1 (
 echo Echec du banc des modules.
 pause
 exit /b 1
)
echo Termine : performance-PC.csv et performance-modules-PC.csv
pause
