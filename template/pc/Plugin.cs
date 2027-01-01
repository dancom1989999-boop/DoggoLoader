// Your mod. This example makes the mist in the game thicker, and shows every kind of setting Doggo Loader can show.
// Change the three lines under "Your mod" first, then write your own things.
using AoQMM;                        // ModMenuBridge.cs: your own page in the menu. Made by Treyo (TreyoDev), who offers it to all mods
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using UnityEngine;

namespace MyMod
{
    [BepInPlugin(Guid, Name, Version)]
    public class Plugin : BaseUnityPlugin
    {
        // ---- Your mod ----
        public const string Guid = "yourname.mymod";        // small letters, nobody else may have the same. Never change it later
        public const string Name = "My Mod";
        public const string Version = "1.0.0";              // make this higher for every new version

        internal static ManualLogSource Log;
        private ConfigEntry<bool> on, hello;
        private ConfigEntry<float> mist;
        private ConfigEntry<Kind> kind;
        private ConfigEntry<string> words;
        private enum Kind { Grey, Blue, Red }

        private void Awake()                                // once, when the game starts
        {
            Log = Logger;

            // ---- Settings: Doggo Loader shows them by itself ----
            on = Config.Bind("Mist", "Enabled", true, "More mist.");                                                  // a switch
            mist = Config.Bind("Mist", "Amount", 3f, new ConfigDescription("How many times as much mist as the game has.", new AcceptableValueRange<float>(0f, 10f)));      // a slider
            kind = Config.Bind("Mist", "Colour", Kind.Grey, "The colour of the mist.");                               // a choice
            words = Config.Bind("Hello", "Words", "Hello!", "What the button below says.");                           // a text
            hello = Config.Bind("Actions", "SayHello", false, "Says hello.");                                         // in the section "Actions": a button
            hello.SettingChanged += (s, e) => { if (hello.Value) { hello.Value = false; Hello(); } };                 // it has to switch itself off again

            // ---- A page of your own (you can leave this out) ----
            ModMenu.Menu(Guid, Name).Description("An example mod.")
                .Page("main", "Mist")
                .Toggle("More mist", on)
                .Float("Amount", mist, 0f, 10f, 0.5f)
                .Trigger("Say hello", Hello, "Hello")
                .Status("The mist now", () => RenderSettings.fogDensity.ToString("0.0000"));

            // ---- Changing the game itself: see Patches below ----
            new Harmony(Guid).PatchAll();
            Log.LogInfo(Name + " " + Version + " loaded");
        }

        private void Hello()
        {
            Log.LogInfo(words.Value);                       // in BepInEx\LogOutput.log
            ModMenu.Toast(words.Value, ToastKind.Info);     // in the menu
        }

        // ---- What it does ----

        private bool changed;
        private float was;
        private Color wasColour;
        private string level;

        private void Update()                               // in every frame: keep it short
        {
            string now = UnityEngine.SceneManagement.SceneManager.GetActiveScene().name;
            if (now != level) { level = now; changed = false; }                       // another level has its own mist
            if (!on.Value) { if (changed) { RenderSettings.fogDensity = was; RenderSettings.fogColor = wasColour; changed = false; } return; }      // everything back as it was
            if (!changed) { was = RenderSettings.fogDensity; wasColour = RenderSettings.fogColor; changed = true; }
            RenderSettings.fogDensity = was * mist.Value;
            RenderSettings.fogColor = kind.Value == Kind.Blue ? new Color(0.3f, 0.45f, 0.7f) : kind.Value == Kind.Red ? new Color(0.6f, 0.25f, 0.2f) : wasColour;
        }
    }

    // ---- Patches: your code before (Prefix) or after (Postfix) something the game does ----
    // Look into AttackOnQuest_Data\Managed\Assembly-CSharp.dll with a program like dnSpy or ILSpy to see what the game has.
    // This one only writes a line in the log when you appear in a level. Take it out, or put your own here.
    [HarmonyPatch(typeof(OVRPlayerController), "Start")]
    internal static class PlayerStarts
    {
        private static void Postfix(OVRPlayerController __instance) => Plugin.Log.LogInfo("You are in the level: " + __instance.name);
    }
}
