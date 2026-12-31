# Doggo Loader for Quest (test version)

A mod manager inside Attack on Quest 0.5.0 on the Meta Quest: get mods, update them, switch them on and off and change their settings, without taking the headset off.

**This is the first version, 1.0.0. It was tested with a pretend game, not on a headset yet.** Back up your save before you use it.

**Playing on PC?** Get [Doggo Loader for PCVR](../README.md) instead.

**Credit:** the idea comes from [AoQ-Modloader](https://github.com/TreyoDev/AoQ-Modloader) by **Treyo (TreyoDev)**. Doggo Loader is its own mod with its own code. `modapi.h`, which his loader offers to all mods, and the hook files come from his project.

## Install
You need Attack on Quest with Treyo's AoQ-Modloader. Doggo Loader gets DoggoLeveling and its maps by itself.

1. Install the game with [AoQ-Modloader 1.4.0](https://github.com/TreyoDev/AoQ-Modloader/releases/tag/v1.4.0) or newer. Follow the steps on his page, and **back up your save first**: uninstalling the normal game can delete it.
2. Start the game once and allow storage. Close it.
3. **[Download libdoggo_loader.so](../../../raw/main/quest/libdoggo_loader.so)**.
4. Connect the headset with SideQuest or a USB cable, and copy the file into `DCIM/AoQMods/mods/`.
5. Start the game with Wi-Fi on. Play until it says that the mods are ready. That is about 140 MB, so it can take a few minutes.
6. Close the game fully and start it again. Done!

**Open the menu:** hold **X**: DoggoLeveling opens, and Doggo Loader next to it. Or in Treyo's menu: *Mods*, *Configure Mods*, *Doggo Loader*, switch on **OpenMenu**.

## The menu
* **Pointing:** with the right hand. **Scrolling:** the right stick, the arrows, or pull the bar between them. You don't walk while the menu is open.
* **Dock / Float** (at the top): *Dock* puts the menu on your left hand. *Float* puts it in front of you, and you move it by the strip under it.
* **DoggoLeveling** is always the first mod on the side.

## Updates
Doggo Loader, DoggoLeveling and Doggo Maps load new versions by themselves while you play. You have them the next time you start the game. If a new version does not start, the one before comes back. You can switch this off in *Settings*. DoggoLeveling may still ask about an update itself too.

## If it doesn't work
Send `log.txt` from `DCIM/AoQMods/DoggoLoader/` on the headset. To remove Doggo Loader, delete `libdoggo_loader.so` from `DCIM/AoQMods/mods/`.

## For mod makers
[mods.txt](mods.txt) is the list the headset reads. Every download must be https and must match its SHA-256. The source is in [source](source).

The hook code is Android-Inline-Hook by ele7enxxh. Pictures: Font Awesome Free, CC BY 4.0. Letters: Fira Sans and Grenze, SIL Open Font License 1.1.
