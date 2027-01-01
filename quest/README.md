# Doggo Loader for Quest (test version)

A mod manager inside Attack on Quest 0.5.0 on the Meta Quest: get mods, update them, switch them on and off and change their settings, without taking the headset off.

**This is an early version. It was tested with a pretend game, not on a headset yet.** Back up your save before you use it.

**Playing on PC?** Get [Doggo Loader for PCVR](../README.md) instead.

**Credit:** the idea comes from [AoQ-Modloader](https://github.com/TreyoDev/AoQ-Modloader) by **Treyo (TreyoDev)**. Doggo Loader is its own mod with its own code. `modapi.h`, which his loader offers to all mods, and the hook files come from his project.

## Install
Pick one. Both get DoggoLeveling, its maps and its bosses by themselves the first time. After that DoggoLeveling asks you in the game when there is a new version.

* **Option 1: the patched game.** The easiest: Doggo Loader is in it already.
* **Option 2: Treyo's patched game.** If you have it and want to keep his loader.

> The APK of option 1 is not up yet, so its download link does not work. Use option 2 until then.

### Option 1, version 1: the patched game
You need cx file exploere

1. **[Download AoQ-0.5.0-Doggo.apk](../../../releases/latest/download/AoQ-0.5.0-Doggo.apk)** (about 340 MB).



### Option 1, version 2: the patched game
You need [SideQuest](https://sidequestvr.com) on your PC, and a cable to your headset.

1. **[Download AoQ-0.5.0-Doggo.apk](../../../releases/latest/download/AoQ-0.5.0-Doggo.apk)** (about 340 MB).
2. Open SideQuest and connect your headset.
3. **Have you got the normal game on your headset? Keep your save first.** Click **Currently Installed Apps** (the grid at the top), find *Attack on Quest*, click the cog and choose **Backup Game Data**. When it is done, uninstall the game. If you have a patched game already, Treyo's or this one, you don't have to uninstall it.
4. Drag `AoQ-0.5.0-Doggo.apk` onto the SideQuest window.
5. Did you make a backup? Go back to **Currently Installed Apps**, find *Attack on Quest* and choose **Restore Game Data**.
6. Start the game with Wi-Fi on, and **allow storage** when it asks.
7. Play until it says that the mods are ready. That is about 150 MB, so it can take a few minutes.
8. Close the game fully and start it again. Done!

**Open the menu:** hold **X**: DoggoLeveling opens, and Doggo Loader next to it. Or press **Mods** (the button with the paw, under Scores) in the game's menu.

Attack on Quest is made by AoQ, not by me. The original is on [itch.io](https://aoq.itch.io/attack-on-quest).

### Option 2: Treyo's patched game
1. Install the game with [AoQ-Modloader 1.4.0](https://github.com/TreyoDev/AoQ-Modloader/releases/tag/v1.4.0) or newer. Follow the steps on his page, and **back up your save first**: uninstalling the normal game can delete it.
2. Start the game once and allow storage. Close it.
3. **[Download libdoggo_loader.so](../../../raw/main/quest/libdoggo_loader.so)**.
4. Connect the headset with SideQuest or a USB cable, and copy the file into `DCIM/AoQMods/mods/`.
5. Start the game with Wi-Fi on. Play until it says that the mods are ready. That is about 150 MB, so it can take a few minutes.
6. Close the game fully and start it again. Done!

### Option 3: replace Treyo's with mine
   Backup
   
1. Close the game, plug the headset into your PC, and press Allow in the headset.
2. Copy the folder DCIM\AoQMods from the headset to your desktop. Your levels and mods are in there.
3. Open SideQuest and check that the dot at the top left is green.
4. Click Currently Installed Apps, then the cog next to Attack on Quest, then Backup Game Data.

Install

1. Drag AoQ-0.5.0-Doggo.apk onto the SideQuest window and wait until it says it's done. Don't uninstall the old game.
2. Unplug, start the game with Wi-Fi on, and allow storage if it asks.
3. Play until it says the mods are ready, then close the game fully and start it again.
4. Look for the Mods button with a paw, or hold X.

**Open the menu:** hold **X**: DoggoLeveling opens, and Doggo Loader next to it. Or in Treyo's menu: *Mods*, *Configure Mods*, *Doggo Loader*, switch on **OpenMenu**.

### Other mods
Copy the `.so` file of the mod into `DCIM/AoQMods/mods/` on the headset and start the game again. The game makes this folder the first time you start it. Mods made for Treyo's loader go there too.

## The menu
* **Pointing:** with the right hand. **Scrolling:** the right stick, the arrows, or pull the bar between them. You don't walk while the menu is open.
* **Dock / Float** (at the top): *Dock* puts the menu on your left hand. *Float* puts it in front of you, and you move it by the strip under it.
* **Mods:** everything you have. The switch on the right turns a mod on or off, and pressing the mod opens its settings. At the bottom of a mod's page you can remove it.
* **Get mods:** new versions at the top, then every mod on the list. **Settings:** of Doggo Loader itself.
* Below the line every mod with settings has its own tab. **DoggoLeveling** is always the first.
* **Your own tabs:** under *Mods*, press **Choose** next to *Tabs on the side*. Each mod can have its own tab, no tab, or share a tab with other mods. **New tab** makes one with a name you choose, then pick that name for other mods too, with the arrows. Opening it shows all its mods and their pages. DoggoLeveling and the other Doggo mods always keep their places.
* **Close game:** changes are there when you start the game again. The button is green when something waits for that.
* Something that a mod does when you press it, like spawning a titan, has a **Run** button on the mod's page.

## Updates
Doggo Loader loads its own new versions by itself while you play. You have them the next time you start the game. If a new version does not start, the one before comes back. You can switch this off in *Settings*.

DoggoLeveling, Doggo Maps and Doggo Bosses come by themselves the first time only. Doggo Loader does not update them by itself: DoggoLeveling opens its own window when there is a new version. You can still press *Update* for them under *Get mods*.

## If it doesn't work
* **The game does not install:** the normal game is still on the headset. Do step 3 of option 1 first.
* **No mods:** in the headset go to *Settings*, *Apps*, *Attack on Quest*, *Permissions*, *Storage*, *Allow*. Then start the game again.
* **Something else:** send `log.txt` from `DCIM/AoQMods/DoggoLoader/` on the headset, and `start.txt` too if you have the patched game.

To remove Doggo Loader from Treyo's game, delete `libdoggo_loader.so` from `DCIM/AoQMods/mods/`.

## For mod makers
There is a [template with a guide](../template) for your own mod.

[mods.txt](mods.txt) is the list the headset reads. Every download must be https and must match its SHA-256. The source is in [source](source).

The hook code is Android-Inline-Hook by ele7enxxh. Pictures: Font Awesome Free, CC BY 4.0. Letters: Fira Sans and Grenze, SIL Open Font License 1.1.
