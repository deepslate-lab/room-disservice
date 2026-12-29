@echo off
rem Makes RoomDisservice.zip to send to a friend, without your own saves and settings.
cd /d "%~dp0"
echo Making RoomDisservice.zip. This takes a minute or so...
if exist RoomDisservice.zip del RoomDisservice.zip
"%SystemRoot%\System32\tar.exe" -a -c -f RoomDisservice.zip --exclude "Windows/RoomDisservice/Saved" --exclude "Windows/Engine/Saved" --exclude "Windows/Manifest_*" -C Packaged Windows
if errorlevel 1 (echo That did not work.) else (echo Done. Send RoomDisservice.zip, and tell your friend to unzip it before starting.)
if not "%1"=="quiet" pause
