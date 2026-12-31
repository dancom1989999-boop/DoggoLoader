# Doggo Loader (PCVR)

A mod manager inside Attack on Quest PCVR 0.5.0: get mods, update them, switch them on and off and change their settings, without taking the headset off.

**Credit:** the idea comes from [AoQ Mod Manager](https://github.com/TreyoDev/AoQPCVRModManager) and [AoQ-Modloader](https://github.com/TreyoDev/AoQ-Modloader) by **Treyo (TreyoDev)**. Doggo Loader is written from scratch. The one file by Treyo in it is `ModMenuBridge.cs`, which he offers to all mods. How the game's own menu is put together was learned from his code too.

## Download
The newest `DoggoLoader-<version>.zip` in the list of files above.

## Install
1. Install BepInEx 5 (x64) and start the game once.
2. Close the game and unzip `DoggoLoader-<version>.zip` into the game folder (the one with `AttackOnQuest.exe`).
3. Open the game's menu and press **Mods** (the button with the paw, under Scores). Or **hold Y**, or press **F6** on the keyboard. Other buttons: *Settings*.

## The menu
* **Dock / Float** (at the top, in VR): *Dock* puts the menu on your left hand, and you point with the right one. *Float* puts it in front of you, and you move it by the strip under it: point at it and hold the trigger. It remembers which one you use. Sizes: *Settings*.
* **Tabs on the side:** every mod with settings has its own tab. All Doggo mods share one, **Doggo mods**, with their pages in it (Combat, Movement, Players..), also without AoQ Mod Manager and Doggo Menu. A mod's tab can be switched off on its page.

## Updates
Doggo Loader keeps itself up to date: when the game starts it looks at this page, loads a new version in the background, and has it the next time you start the game. If that version does not start, the one before comes back. *Settings*, **Doggo loader updates itself** switches it off.

Changes to mods happen the next time the game starts. If a new version does not start, the version before comes back.

## Together with AoQ Mod Manager
Both can be installed. Then the game's menu has his **Mods** button and no second one: press it, and **Doggo Loader** is a tab in his menu that opens this one. Only one menu is open at a time. With AoQ Mod Manager there, Doggo Loader only updates, removes or switches off mods that it installed itself. It never touches AoQ Mod Manager.

## The mod list
`mods.txt` is the list, and it says at the top how it works. Every download must be https and must match its SHA-256.
The mod reads it from `dancom1989999-boop/DoggoLoader` on GitHub, and uses the copy inside it when that can't be reached.
A mod can do anything on a PC, so only put mods on the list that you know.

## For making it
Change the version in both `.csproj` files and the line in `news.txt`, then run `build.bat`. `READY/github` is what goes on GitHub: the zip, the list with the new version in it, and this file.
