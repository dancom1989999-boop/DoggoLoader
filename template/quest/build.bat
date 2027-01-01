@echo off
rem Builds your mod for the Quest. You need the Android NDK: https://developer.android.com/ndk/downloads
setlocal
cd /d "%~dp0"
if exist ndk-folder.txt set /p NDK=<ndk-folder.txt
if defined NDK goto known
echo Where is the Android NDK? Drag its folder (the one with ndk-build.cmd in it) onto this window and press Enter.
set /p "NDK=> "
if not defined NDK goto end
set "NDK=%NDK:"=%"
:known
if not exist "%NDK%\ndk-build.cmd" (
  echo There is no ndk-build.cmd in "%NDK%". Start this file again and choose the right folder.
  if exist ndk-folder.txt del ndk-folder.txt
  goto end
)
>ndk-folder.txt echo %NDK%
call "%NDK%\ndk-build.cmd" NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=jni/Android.mk NDK_APPLICATION_MK=jni/Application.mk
if errorlevel 1 (
  echo.
  echo IT DID NOT BUILD. What is wrong stands above, with the line it is in.
  goto end
)
echo.
echo DONE. Your mod is the .so file in libs\armeabi-v7a.
echo Copy it into DCIM/AoQMods/mods on the headset and start the game again.
:end
pause
