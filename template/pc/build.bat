@echo off
rem Builds your mod, puts it into your game, and packs the zip that you share.
setlocal
cd /d "%~dp0"
where dotnet >nul 2>&1
if errorlevel 1 (
  echo You need the .NET SDK first: https://dotnet.microsoft.com/download
  goto end
)
if exist game-folder.txt goto known
echo Where is your game? Drag the folder with AttackOnQuest.exe in it onto this window and press Enter.
set "G="
set /p "G=> "
if not defined G goto end
set "G=%G:"=%"
if "%G:~-1%"=="\" set "G=%G:~0,-1%"
>game-folder.txt echo %G%
:known
set /p G=<game-folder.txt
if not exist "%G%\AttackOnQuest_Data\Managed\Assembly-CSharp.dll" (
  echo The game is not in "%G%". Start this file again and choose the folder with AttackOnQuest.exe in it.
  del game-folder.txt
  goto end
)
if not exist "%G%\BepInEx\core\BepInEx.dll" (
  echo There is no BepInEx in "%G%". Install Doggo Loader there first.
  goto end
)
set "NAME="
for %%f in (*.csproj) do set "NAME=%%~nf"
set "VER="
for /f tokens^=2^ delims^=^" %%v in ('findstr /c:"const string Version" Plugin.cs') do set "VER=%%v"
set "ID="
for /f tokens^=2^ delims^=^" %%v in ('findstr /c:"const string Guid" Plugin.cs') do set "ID=%%v"
set "TITLE="
for /f tokens^=2^ delims^=^" %%v in ('findstr /c:"const string Name" Plugin.cs') do set "TITLE=%%v"
echo Building %NAME% %VER% ..
dotnet build "%NAME%.csproj" -c Release -nologo --no-incremental -p:GameDir="%G%" > build-log.txt 2>&1
if errorlevel 1 (
  findstr /c:"error" build-log.txt
  echo.
  echo IT DID NOT BUILD. What is wrong stands above, with the line it is in, and in build-log.txt.
  goto end
)
if exist obj\zip rmdir /s /q obj\zip
mkdir "obj\zip\BepInEx\plugins\%NAME%"
copy /y "bin\%NAME%.dll" "obj\zip\BepInEx\plugins\%NAME%\" >nul
if not exist READY mkdir READY
set "ZIP=READY\%NAME%-%VER%.zip"
if exist "%ZIP%" del "%ZIP%"
tar -a -c -f "%ZIP%" -C obj\zip BepInEx
powershell -NoProfile -Command "$f = Get-Item '%ZIP%'; [IO.File]::WriteAllLines((Join-Path (Get-Location) 'READY\for-the-list.txt'), [string[]]@('[%ID%]', 'name = %TITLE%', 'author = YOUR NAME', 'about = WHAT IT DOES, IN ONE LINE', 'version = %VER%', 'url = THE ADDRESS OF THE ZIP ON GITHUB', ('sha256 = ' + (Get-FileHash $f -Algorithm SHA256).Hash.ToLower()), ('size = ' + $f.Length), 'dll = %NAME%.dll', 'news = WHAT IS NEW'))"
if defined NOINSTALL (
  echo DONE: %ZIP%. It was not put into the game.
  goto end
)
if not exist "%G%\BepInEx\plugins\%NAME%" mkdir "%G%\BepInEx\plugins\%NAME%"
copy /y "bin\%NAME%.dll" "%G%\BepInEx\plugins\%NAME%\" >nul
if errorlevel 1 (
  echo It is built, but it could not be put into the game. Close the game and start this file again.
  goto end
)
echo.
echo DONE. It is in your game: start it and look in Doggo Loader, under Mods.
echo The zip to share: %ZIP%
:end
if not "%1"=="quiet" pause
