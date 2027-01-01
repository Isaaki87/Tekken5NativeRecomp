// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The game's own files as the launcher edits them: user/tekken5.ini and user/ironcheats.ini. One key at a time, the
// rest of the file as it was; the values are those of host/play/settings.cpp, which checks them again when it starts.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;

namespace T5Launcher
{
    sealed class GameSettings
    {
        static readonly Dictionary<string, string> Defaults = new Dictionary<string, string>
        {
            { "window", "fullscreen" }, { "output", "1080" }, { "scale", "2" }, { "api", "auto" }, { "profile", "0" }, { "aspect", "4:3" }, { "video", "525p" }, { "upscale", "bilinear" },
            { "sharpness", "off" }, { "fxaa", "0" }, { "present", "mailbox" }, { "isa", "auto" }, { "fast_boot", "1" }, { "memory_card", "1" }, { "volume", "100" }, { "audio_ms", "45" },
            { "rumble", "1" }, { "deadzone", "8" }, { "diagnostics", "0" }, { "monitor", "off" },
        };
        public static readonly string[] Scales = { "1", "1.25", "1.5", "1.75", "2", "3", "4", "5", "6", "7", "8" };
        public static readonly string[] Damages = { "0.5", "1", "1.5", "2", "3", "5", "10" };
        public static readonly string[] Toggles = { "p1.infinite_health", "p2.infinite_health", "p1.one_hit_ko", "p2.one_hit_ko", "infinite_time" };

        readonly Paths p;
        Ini game, cheats;

        public GameSettings(Paths p) { this.p = p; Reload(); }

        public void Reload()
        {
            game = Open(p);
            cheats = new Ini(CheatsFile);
        }

        string CheatsFile { get { return Path.Combine(p.Game, "ironcheats.ini"); } }

        // tekken5.ini, or what a new install starts with. Bilinear is the choice since v0.2.0 and is written down at once:
        // a file without that line comes from an older version, whose picture was FSR's, and keeps it.
        public static Ini Open(Paths p)
        {
            var ini = new Ini(p.GameIni);
            if (!File.Exists(p.GameIni)) ini.Set("upscale", Defaults["upscale"]);
            return ini;
        }

        string Default(string key) { return key == "video" ? p.Edition.Video : Defaults[key]; }

        public string this[string key]
        {
            get
            {
                // Until v0.2.0 the file named the disc's interlaced mode, chosen or not: the same rule as host/play/settings.cpp.
                if (key == "video" && game.Get("video_chosen", "") == "") return p.Edition.Video;
                return game.Get(key, key == "upscale" ? "fsr" : Default(key));
            }
            set
            {
                game = Open(p);  // the game may have written it meanwhile
                game.Set(key, value);
                if (key == "video") game.Set("video_chosen", "1");
                game.Save();
            }
        }

        public bool Changed(string key) { return this[key] != Default(key); }
        public bool On(string key) { return this[key] == "1"; }
        public void Turn(string key, bool on) { this[key] = on ? "1" : "0"; }

        public int Number(string key)
        {
            int n;
            return int.TryParse(this[key], NumberStyles.Integer, CultureInfo.InvariantCulture, out n) ? n : int.Parse(Defaults[key], CultureInfo.InvariantCulture);
        }

        // For another edition's file that is not there yet: everything but the disc and the video mode, which are the edition's.
        public void CopyTo(Paths to)
        {
            var g = GameSettings.Open(to);
            foreach (var k in game.Keys.Where(k => k != "iso" && k != "video" && k != "video_chosen")) g.Set(k, game.Get(k, ""));
            g.Set("upscale", this["upscale"]);
            g.Save();
        }

        public void Reset() { foreach (var d in Defaults) this[d.Key] = Default(d.Key); }

        // ---- IronCheats
        public bool CheatsOn { get { return cheats.Get("enabled", "0") == "1"; } }
        public string Cheat(string id) { return cheats.Get(id, id.EndsWith("damage") ? "1" : "0"); }

        public void SetCheat(string id, string value)
        {
            cheats = new Ini(CheatsFile);
            cheats.Set(id, value);
            cheats.Save();
        }

        public bool CheatsActive
        {
            get { return CheatsOn && (Toggles.Any(t => Cheat(t) == "1") || new[] { "p1.damage", "p2.damage" }.Any(d => Cheat(d) != "1" && Cheat(d) != "1.0")); }
        }
    }

    // The memory card's copies: the same folder, names and pending restore as the game's SaveGuard
    // (host/ironcheats/core/saveguard.cpp), which carries the restore out before it opens the card.
    sealed class CardCopies
    {
        const long CardBytes = 528L * 0x4000;
        readonly Paths p;

        public CardCopies(Paths p) { this.p = p; }

        public string Card { get { return Path.Combine(p.Game, "memcard1.ps2"); } }
        public string Folder { get { return Path.Combine(p.Game, "ironcheats"); } }
        string Pending { get { return Path.Combine(Folder, "restore.pending"); } }

        public static bool Whole(string file)
        {
            var fi = new FileInfo(file);
            return fi.Exists && fi.Length == CardBytes;
        }

        public List<FileInfo> All()
        {
            if (!Directory.Exists(Folder)) return new List<FileInfo>();
            return new DirectoryInfo(Folder).GetFiles("*.ps2").Where(f => f.Extension == ".ps2" && f.Length == CardBytes).OrderByDescending(f => f.LastWriteTimeUtc).ToList();
        }

        public string Make()
        {
            if (!Whole(Card)) return null;
            Directory.CreateDirectory(Folder);
            string name = "memcard1-copia-" + DateTime.Now.ToString("yyyyMMdd-HHmmss", CultureInfo.InvariantCulture) + ".ps2", to = Path.Combine(Folder, name);
            File.Copy(Card, to, false);
            if (Files.Sha256(to) != Files.Sha256(Card)) { File.Delete(to); throw new IOException(name); }
            return name;
        }

        public string PendingName { get { return File.Exists(Pending) ? File.ReadAllText(Pending).Trim() : ""; } }

        public void Restore(string name)
        {
            if (!Whole(Path.Combine(Folder, name))) throw new IOException(name);
            Files.WriteAtomic(Pending, System.Text.Encoding.UTF8.GetBytes(name + "\n"));
        }

        public void CancelRestore() { File.Delete(Pending); }
    }
}
