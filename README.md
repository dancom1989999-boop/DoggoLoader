# Doggo Loader (PCVR)

**Playing on a Quest without a PC?** Go to [Doggo Loader for Quest](quest).

A mod manager inside Attack on Quest PCVR 0.5.0: get mods, update them, switch them on and off and change their settings, without taking the headset off.

**Credit:** the idea comes from [AoQ Mod Manager](https://github.com/TreyoDev/AoQPCVRModManager) and [AoQ-Modloader](https://github.com/TreyoDev/AoQ-Modloader) by **Treyo (TreyoDev)**. Doggo Loader is written from scratch. The one file by Treyo in it is `ModMenuBridge.cs`, which he offers to all mods. How the game's own menu is put together was learned from his code too.

## Install
You only install the game and this. Doggo Loader gets DoggoLeveling and its maps by itself, and keeps itself up to date. DoggoLeveling asks you in the game when it has a new version.

1. **Get the game.** Download `AoQ_PCVR_v0_5_0.zip` from [Attack on Quest on itch.io](https://aoq.itch.io/attack-on-quest) (free, made by AoQ). Right-click it, *Extract All*. Have you got the game already? Go to step 2.
2. **Start the game once without mods.** Open the game's folder and start `AttackOnQuest.exe`. When you are in the main menu and it works, close the game.
3. **[Download DoggoLoader-Setup.zip](../../raw/main/DoggoLoader-Setup.zip)**.
4. Open it and drag everything in it into the game's folder, next to `AttackOnQuest.exe`. If Windows asks to replace files, say yes. my directory is (C:\Users\doggo\Desktop\AoQ_PCVR_v0_5_0\AoQ_PCVR_v0_5_0)
   **Check it:** you now see a folder `BepInEx` and a file `winhttp.dll` right next to `AttackOnQuest.exe`. BepInEx is what starts the mods, and it is in this zip already, so you don't download it yourself. No `BepInEx` there? Then you have the wrong zip, or it is in the wrong folder.
5. Start the game again. Wait in it until it says that the mods are ready. That is about 140 MB, so it can take a few minutes.
6. Close the game and start it one more time. Done!

**Open the menu:** hold **X**: DoggoLeveling opens, and Doggo Loader next to it. Or press **Mods** (the button with the paw, under Scores) in the game's menu, or **F6** on the keyboard.

### If you already have BepInEx
You use other mods already, but not Treyo's AoQ Mod Manager? Then you only add Doggo Loader. Your other mods and their settings stay.

1. **[Download DoggoLoader.zip](../../raw/main/DoggoLoader.zip)**. This is the small one, without BepInEx.
2. Close the game if it is running. Open the game's folder, the one with `AttackOnQuest.exe` and `BepInEx` in it.
3. Open `DoggoLoader.zip` and drag the `BepInEx` folder in it into the game's folder. If Windows asks to replace files, say yes. It goes together with the `BepInEx` folder you have.
   **Check it:** there is now a folder `DoggoLoader` in `BepInEx`, `plugins`.
4. Start the game and wait until it says that the mods are ready. That is about 140 MB, so it can take a few minutes.
5. Close the game and start it again. Done!

**Open the menu:** hold **X**, or press **Mods** (the button with the paw) in the game's menu.

It has to be BepInEx **5**, not 6. Do you want the newest BepInEx too? Then use [DoggoLoader-Setup.zip](../../raw/main/DoggoLoader-Setup.zip) instead and drag everything in it next to `AttackOnQuest.exe`. Your mods stay then too.

Do you only want DoggoLeveling, without Doggo Loader? Do [option 2](#option-2-only-doggoleveling) below. It works without Treyo's manager too.

### If you have Treyo's AoQ Mod Manager
You keep it, whichever you pick. BepInEx is there already.

#### Option 1: Doggo Loader and DoggoLeveling
Doggo Loader gets DoggoLeveling and its maps the first time. After that DoggoLeveling asks you in the game when there is a new version.

1. **[Download DoggoLoader.zip](../../raw/main/DoggoLoader.zip)**.
2. Close the game if it is running. Open the game's folder, the one with `AttackOnQuest.exe` in it.
3. Open `DoggoLoader.zip` and drag the `BepInEx` folder in it into the game's folder. If Windows asks to replace files, say yes. Your other mods stay.
4. Start the game and wait until it says that the mods are ready. If you have DoggoLeveling and its maps already, there is nothing to wait for.
5. Close the game and start it again. Done!

**Open the menu:** hold **X**: DoggoLeveling opens, and Doggo Loader next to it. Or press **Mods** in the game's menu and then the **Doggo Loader** tab in Treyo's menu. With his old version 1 there is a button **Doggo mods** in the game's menu instead.

#### Option 2: only DoggoLeveling
No Doggo Loader. Treyo's menu stays your only mod manager.

1. Download the newest `DoggoLeveling` zip from [the DoggoLeveling page](https://github.com/dancom1989999-boop/DoggoLeveling), and *Extract All*.
2. Close the game if it is running. Open the game's folder, and in it `BepInEx`, then `plugins`.
3. Drag the folder with `DoggoLeveling.dll` in it into `plugins`. Delete an older DoggoLeveling there.
4. Start the game. It asks if you want the better maps (*Doggo Maps*): say yes, and it gets them.

**Open the menu:** hold **X**, or press **Mods** in the game's menu and then the **DoggoLeveling** tab in Treyo's menu. When there is a new version, DoggoLeveling asks you in the game.

## The menu
* **Dock / Float** (at the top, in VR): *Dock* puts the menu on your left hand, and you point with the right one. *Float* puts it in front of you, and you move it by the strip under it: point at it and hold the trigger. It remembers which one you use. Sizes: *Settings*.
* **Pointing:** only with the right hand, here and in the menu of DoggoLeveling. **Scrolling:** the right stick up and down, the arrows, or press and pull the bar between them. With both menus open the stick scrolls the one you point at. You don't walk while a menu is open.
* **Mods:** everything you have. The switch on the right turns a mod on or off, and pressing the mod opens its settings. At the bottom of a mod's page you can remove it.
* **Get mods:** new versions at the top, then every mod on the list.
* **Settings:** of Doggo Loader itself.
* Below the line every mod with settings has its own tab. **DoggoLeveling** is always the first.
* **Your own tabs:** under *Mods*, press **Choose** next to *Tabs on the side*. Each mod can have its own tab, no tab, or share a tab with other mods. **New tab** makes one with a name you choose, then pick that name for other mods too, with the arrows. Opening it shows all its mods and their pages. DoggoLeveling and the other Doggo mods always keep their places.
* **Close game:** changes are there when you start the game again. The button is green when something waits for that.
* Something that a mod does when you press it, like spawning a titan, has a **Run** button.

## Updates
Doggo Loader keeps itself up to date: when the game starts it looks at this page, loads its own new version in the background, and has it the next time you start the game. If that version does not start, the one before comes back. *Settings*, **Doggo loader updates itself** switches it off.

DoggoLeveling and Doggo Maps come by themselves the first time only. Doggo Loader does not update them: DoggoLeveling opens its own window when there is a new version, and you tick there what you want. *Settings*, **Keep doggo leveling** switches the first install off. If you remove DoggoLeveling it stays away.

Changes to mods happen the next time the game starts. If a new version does not start, the version before comes back.

## Together with AoQ Mod Manager
Both can be installed. Then the game's menu has his **Mods** button and no second one: press it, and **Doggo Loader** is a tab in his menu that opens this one. Only one menu is open at a time. The pages that mods make themselves are in both menus. With AoQ Mod Manager there, Doggo Loader only updates, removes or switches off mods that it installed itself, and DoggoLeveling with its maps. It never touches AoQ Mod Manager.

## Make your own mod
There is a [template with a guide](template), for PC and for Quest: a small mod that works already, which you change into your own.

## The mod list
`mods.txt` is the list, and it says at the top how it works. Every download must be https and must match its SHA-256.
The mod reads it from `dancom1989999-boop/DoggoLoader` on GitHub, and uses the copy inside it when that can't be reached.
A mod can do anything on a PC, so only put mods on the list that you know.

## For making it
Change the version in both `.csproj` files and the line in `news.txt`, then run `build.bat`. `READY/github` is what goes on GitHub: the zip, the list with the new version in it, and this file.

`DoggoLoader-Setup.zip` is the same mod together with [BepInEx](https://github.com/BepInEx/BepInEx) 5.4.23.6 (MIT licence, by Bepis and others), unchanged. BepInEx starts through [UnityDoorstop](https://github.com/NeighTools/UnityDoorstop) (LGPL-2.1). Both licences are in the zip.
