# Doggo Loader (PCVR)

A mod manager inside Attack on Quest PCVR 0.5.0: get mods, update them, switch them on and off and change their settings, without taking the headset off.

**Credit:** the idea comes from [AoQ Mod Manager](https://github.com/TreyoDev/AoQPCVRModManager) and [AoQ-Modloader](https://github.com/TreyoDev/AoQ-Modloader) by **Treyo (TreyoDev)**. Doggo Loader is written from scratch. The one file by Treyo in it is `ModMenuBridge.cs`, which he offers to all mods. How the game's own menu is put together was learned from his code too.

## The already modded game
A copy of the game with Doggo Loader, DoggoLeveling and the maps already in it. You make it on your own PC with one double-click:

1. Download the game, **AoQ_PCVR_v0_5_0.zip**, from [its page on itch.io](https://aoq.itch.io/attack-on-quest). It is free. Leave it in *Downloads*.
2. **[Download Doggo-AoQ-Maker.zip](../../raw/main/Doggo-AoQ-Maker.zip)** and unzip it.
3. Double-click **Make AoQ with Doggo mods**. Windows warns you because the file came from the internet and is not signed: press *Run* (or *More info*, *Run anyway*). To not see it: before you unzip, right-click the zip, *Properties*, tick *Unblock*, *OK*. You can read what the file does by opening it in Notepad.
4. Wait until it says DONE. The modded game is on your desktop: **AoQ_PCVR_v0_5_0_Doggo**. Start `AttackOnQuest.exe` in it.

It only copies the game, so the one you have stays as it is. Is the game somewhere else? Drag its zip or its folder onto the file. The game itself is not on this page, because it belongs to its makers (AoQ).

## Install into the game you have
You only install this. It gets DoggoLeveling and its maps, and keeps itself and them up to date.

1. **[Download DoggoLoader-Setup.zip](../../raw/main/DoggoLoader-Setup.zip)**. BepInEx is in it.
2. Close the game. Open the folder of the game: the one with `AttackOnQuest.exe`.
3. Unzip everything into that folder, and say yes if it asks to replace or merge.
4. Start the game and wait until it says that DoggoLeveling is ready (about 140 MB). Then close the game and start it again.
5. Open the game's menu and press **Mods** (the button with the paw, under Scores). Or **hold X**: DoggoLeveling opens, and Doggo Loader next to it. On the keyboard: **F6**.

You have BepInEx 5 already? Then you can take the small `DoggoLoader-<version>.zip` instead.

## The menu
* **Dock / Float** (at the top, in VR): *Dock* puts the menu on your left hand, and you point with the right one. *Float* puts it in front of you, and you move it by the strip under it: point at it and hold the trigger. It remembers which one you use. Sizes: *Settings*.
* **Pointing:** only with the right hand, here and in the menu of DoggoLeveling. **Scrolling:** the right stick up and down, the arrows, or press and pull the bar between them. With both menus open the stick scrolls the one you point at. You don't walk while a menu is open.
* **Tabs on the side:** every mod with settings has its own tab. All Doggo mods share one, **Doggo mods**, with their pages in it (Combat, Movement, Players..), also without AoQ Mod Manager and Doggo Menu. **DoggoLeveling** also has a tab of its own right above it, always the first. A mod's tab can be switched off on its page.

## Updates
Doggo Loader keeps itself up to date: when the game starts it looks at this page, loads new versions of itself, DoggoLeveling and Doggo Maps in the background, and has them the next time you start the game. If that version does not start, the one before comes back. *Settings*, **Doggo loader updates itself** and **Keep doggo leveling** switch it off. If you remove DoggoLeveling it stays away.

Changes to mods happen the next time the game starts. If a new version does not start, the version before comes back.

## Together with AoQ Mod Manager
Both can be installed. Then the game's menu has his **Mods** button and no second one: press it, and **Doggo Loader** is a tab in his menu that opens this one. Only one menu is open at a time. With AoQ Mod Manager there, Doggo Loader only updates, removes or switches off mods that it installed itself, and DoggoLeveling with its maps. It never touches AoQ Mod Manager.

## The mod list
`mods.txt` is the list, and it says at the top how it works. Every download must be https and must match its SHA-256.
The mod reads it from `dancom1989999-boop/DoggoLoader` on GitHub, and uses the copy inside it when that can't be reached.
A mod can do anything on a PC, so only put mods on the list that you know.

## For making it
Change the version in both `.csproj` files and the line in `news.txt`, then run `build.bat`. `READY/github` is what goes on GitHub: the zip, the list with the new version in it, and this file.

`DoggoLoader-Setup.zip` is the same mod together with [BepInEx](https://github.com/BepInEx/BepInEx) 5.4.23.2 (MIT licence, by Bepis and others), unchanged. BepInEx starts through [UnityDoorstop](https://github.com/NeighTools/UnityDoorstop) (LGPL-2.1). Both licences are in the zip.
