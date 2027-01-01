# Make a mod for Doggo Loader

A small mod that works already. Change it into your own. It makes the mist in the game thicker, and has one of every kind of setting, so you can see how each looks in the menu.

* **PC (PCVR):** [download DoggoLoader-Template-PC.zip](../../../raw/main/template/DoggoLoader-Template-PC.zip). You write C#.
* **Quest:** [download DoggoLoader-Template-Quest.zip](../../../raw/main/template/DoggoLoader-Template-Quest.zip). You write C.

A mod for PC does not work on Quest, and the other way round. New to this? Start with PC, it is much easier.

Doggo Loader finds your mod by itself: you don't have to add anything for it. Mods made with this work with Treyo's loaders too.

## PC
**You need:** the game with Doggo Loader in it, and the [.NET SDK](https://dotnet.microsoft.com/download) (free). To write in: [Visual Studio Code](https://code.visualstudio.com) or just Notepad.

1. Extract the zip.
2. Open `Plugin.cs` and change the three lines under **Your mod**: `Guid`, `Name` and `Version`.
3. Give `MyMod.csproj` the name of your mod, such as `TitanTools.csproj`.
4. Double-click `build.bat`. The first time it asks where your game is: drag the folder with `AttackOnQuest.exe` in it onto the window and press Enter.
5. Start the game. Your mod is in Doggo Loader under **Mods**.

Changed something? Close the game, start `build.bat` again, start the game. Your mod's messages are in `BepInEx\LogOutput.log`.

### Settings
Every `Config.Bind` is a line in the menu.

| You write | The menu shows |
|---|---|
| `bool` | a switch |
| `bool` in the section `"Actions"` | a **Run** button. Your mod does it and sets it back to `false` |
| `float` or `int` | minus, plus and a number you can type |
| the same with `AcceptableValueRange` | a slider too |
| an `enum` | a choice |
| `string` | a text, with a keyboard |
| `Color`, `Vector3` | the parts of it |

### A page of your own
`ModMenuBridge.cs` is for that: switches, buttons, live numbers, lists and more, in your own order. It is made by **Treyo (TreyoDev)**, who offers it to all mods. Everything it can do is in [his guide](https://github.com/TreyoDev/AoQPCVRModManager/blob/main/docs/API.md). You don't have to use it: take out the part with `ModMenu` and the file, and your settings are still there.

### Changing the game
Look into `AttackOnQuest_Data\Managed\Assembly-CSharp.dll` with [ILSpy](https://github.com/icsharpcode/ILSpy) to see what the game has. Then write a patch, as at the end of `Plugin.cs`. How that works: [the Harmony guide](https://harmony.pardeike.net/articles/patching.html).

## Quest
**You need:** the patched game on your headset (see [Doggo Loader for Quest](../quest)), and one of these two to build with.

* **GitHub builds it, you install nothing:** make a new repository on GitHub, upload everything from the zip (the folder `.github` too), and open **Actions** at the top. Click the newest run and download **mod** at the bottom.
* **Your PC builds it:** get the [Android NDK](https://developer.android.com/ndk/downloads) (r26 or newer), extract it, and double-click `build.bat`.

Then:

1. Extract the zip.
2. Open `src/mymod.c` and change the lines under **Your mod**.
3. `FILE_NAME` has to fit `LOCAL_MODULE` in `jni/Android.mk`: with `LOCAL_MODULE := titantools` it is `"libtitantools.so"`.
4. Build it.
5. Copy the `.so` file into `DCIM/AoQMods/mods/` on the headset and start the game again. Your mod is in Doggo Loader under **Mods**.

What your mod says with `say("..")` is in `DCIM/AoQMods/logs/<name>.txt`.

### Settings
They are the list at the top of `mymod.c`.

| Kind | The menu shows | You read it with |
|---|---|---|
| `A_SWITCH` | a switch | `number("Name")`, 1 or 0 |
| `A_WHOLE`, `A_NUMBER` | minus, plus and a number you can type | `number("Name")` |
| `A_TEXT` | a text, with a keyboard | `text("Name")` |
| `A_BUTTON`, with a name that ends in `Now` | a **Run** button | `pressed("Name")`, 1 once |

### Changing the game
The game on Quest is not C# any more, so you ask for things by their name. `mymod.c` shows how: `engine(..)` for what belongs to Unity, `il2_method(..)` and `hook(..)` for what belongs to the game. The names of the classes are the same as on PC, so look them up there. Not everything of Unity is in the game: always look if you got something before you use it.

## Share your mod
Put the zip (PC) or the `.so` (Quest) on your own GitHub page. Everybody can install it by hand then.

**Do you want it under *Get mods* in Doggo Loader?** Open an [issue](../../../issues) here with the address of your GitHub page, **with the source**, and these lines. On PC `build.bat` writes them for you, in `READY\for-the-list.txt`.

PC:
```
[yourname.mymod]
name = My Mod
author = Your name
about = What it does, in one line.
version = 1.0.0
url = https://github.com/you/mymod/releases/download/1.0.0/MyMod-1.0.0.zip
sha256 = ..
size = ..
dll = MyMod.dll
news = What is new.
```
Quest:
```
[libmymod.so]
name = My Mod
author = Your name
about = What it does, in one line.
version = 1.0.0
url = https://github.com/you/mymod/releases/download/1.0.0/libmymod.so
sha256 = ..
size = ..
news = What is new.
```
`size` is in bytes. The address has to be https and always give that same file: put a new version at a new address. Every new version is looked at before it goes on the list.

**Please don't:** share files of the game, or make mods that ruin the game for others in a server.

## Credit
The idea of a mod manager for this game, `ModMenuBridge.cs`, and the way a Quest mod tells its name and settings come from **Treyo (TreyoDev)**: [PC](https://github.com/TreyoDev/AoQPCVRModManager), [Quest](https://github.com/TreyoDev/AoQ-Modloader). The hook code for Quest is Android-Inline-Hook by ele7enxxh.
