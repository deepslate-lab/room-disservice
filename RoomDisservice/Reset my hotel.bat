@echo off
rem Forgets the saved money, nights and upgrades.
choice /m "Start the hotel again from night 1"
if errorlevel 2 exit /b
del "%~dp0Saved\SaveGames\Hotel.sav" 2>nul
echo Done.
pause
