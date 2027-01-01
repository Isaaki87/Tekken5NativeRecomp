// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Folders, settings files, versions, hashes and the signed manifests. Nothing here touches the network.
//
// Install folder (wherever the release zip was extracted):
//   Tekken5Launcher.exe        this program; replaced by an update only after the new version is complete
//   app/<version>/             one folder per installed version: tools, build kit, files.json(.sig), tekken5.exe once generated
//   user/                      tekken5.ini (disc path, graphics, language), memory card, captures, logs, launcher.ini
//   user/ntsc-u/               the same for the NTSC-U edition: its tekken5.ini, memory card, captures (Edition.cs)
//   work/                      cache of the local generation: protected content of the player's disc, never shared
//   downloads/                 partial and verified downloads
//   state.ini                  current and previous version
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

namespace T5Launcher
{
    sealed class Paths
    {
        public readonly string Root;
        // Started by RecompLauncher (RECOMPLAUNCHER=1): it installs and updates the game, so this launcher never does.
        public static readonly bool Managed = Environment.GetEnvironmentVariable("RECOMPLAUNCHER") == "1";
        // RecompLauncher's one data folder (RECOMPLAUNCHER_DATA): the player's things go there instead of user/, and the
        // generation cache in its cache/ folder. Without it nothing changes.
        public readonly string Data;

        public Paths(string root)
        {
            Root = Path.GetFullPath(root);
            string data = Environment.GetEnvironmentVariable("RECOMPLAUNCHER_DATA");
            if (!string.IsNullOrEmpty(data)) Data = Path.GetFullPath(data);
        }

        // The launcher normally runs from the install folder; a copy inside app/<version>/ points back to it.
        public static Paths Locate(string exeDir)
        {
            var dir = new DirectoryInfo(exeDir);
            if (dir.Parent != null && dir.Parent.Name.Equals("app", StringComparison.OrdinalIgnoreCase) && dir.Parent.Parent != null)
                return new Paths(dir.Parent.Parent.FullName);
            return new Paths(exeDir);
        }

        public string App { get { return Path.Combine(Root, "app"); } }
        public string Version(string v) { return Path.Combine(App, v); }
        public string User { get { return Data ?? Path.Combine(Root, "user"); } }
        public string Work { get { return Data != null ? Path.Combine(Data, "cache", "work") : Path.Combine(Root, "work"); } }
        // Under RecompLauncher: written when the game of the version in use is generated, removed when a generation starts.
        public string Ready { get { return Path.Combine(User, "generated.ini"); } }
        public string Downloads { get { return Path.Combine(Root, "downloads"); } }
        public string State { get { return Path.Combine(Root, "state.ini"); } }
        public string LauncherIni { get { return Path.Combine(User, "launcher.ini"); } }
        // The edition in use, and where the game of that edition keeps its settings and saves.
        public Edition Edition = Edition.Pal;
        public string Game { get { return Edition.Folder == "" ? User : Path.Combine(User, Edition.Folder); } }
        public string GameIni { get { return Path.Combine(Game, "tekken5.ini"); } }
        public string Logs { get { return Path.Combine(User, "registros"); } }
        public string RootLauncher { get { return Path.Combine(Root, "Tekken5Launcher.exe"); } }
    }

    // key = value lines, as tekken5.ini. Unknown lines and comments are kept as they are.
    sealed class Ini
    {
        readonly string path;
        readonly List<string> lines = new List<string>();

        public Ini(string path)
        {
            this.path = path;
            if (File.Exists(path)) lines.AddRange(File.ReadAllLines(path, Encoding.UTF8));
        }

        public string Get(string key, string fallback = "")
        {
            foreach (var l in lines)
            {
                int eq = l.IndexOf('=');
                if (eq > 0 && !l.TrimStart().StartsWith("#") && l.Substring(0, eq).Trim() == key) return l.Substring(eq + 1).Trim();
            }
            return fallback;
        }

        public IEnumerable<string> Keys { get { return lines.Where(l => l.IndexOf('=') > 0 && !l.TrimStart().StartsWith("#")).Select(l => l.Substring(0, l.IndexOf('=')).Trim()).Distinct().ToList(); } }

        public void Set(string key, string value)
        {
            for (int i = 0; i < lines.Count; ++i)
            {
                int eq = lines[i].IndexOf('=');
                if (eq > 0 && !lines[i].TrimStart().StartsWith("#") && lines[i].Substring(0, eq).Trim() == key)
                {
                    lines[i] = key + " = " + value;
                    return;
                }
            }
            lines.Add(key + " = " + value);
        }

        public void Save()
        {
            Directory.CreateDirectory(Path.GetDirectoryName(path));
            Files.WriteAtomic(path, Encoding.UTF8.GetBytes(string.Join("\n", lines) + "\n"));
        }
    }

    static class Files
    {
        public static string Sha256(string path)
        {
            using (var s = File.OpenRead(path))
            using (var h = SHA256.Create()) return Hex(h.ComputeHash(s));
        }

        public static string Sha256(byte[] data)
        {
            using (var h = SHA256.Create()) return Hex(h.ComputeHash(data));
        }

        public static string Hex(byte[] b)
        {
            var sb = new StringBuilder(b.Length * 2);
            foreach (var x in b) sb.Append(x.ToString("x2"));
            return sb.ToString();
        }

        // Write next to the target, flush, then replace: a crash leaves the old file or the new one, never half of one.
        public static void WriteAtomic(string path, byte[] data)
        {
            string tmp = path + ".tmp";
            using (var f = new FileStream(tmp, FileMode.Create, FileAccess.Write, FileShare.None, 4096, FileOptions.WriteThrough))
            {
                f.Write(data, 0, data.Length);
                f.Flush(true);
            }
            if (File.Exists(path)) File.Replace(tmp, path, null);
            else File.Move(tmp, path);
        }

        public static void DeleteTree(string dir)
        {
            if (!Directory.Exists(dir)) return;
            foreach (var f in Directory.GetFiles(dir, "*", SearchOption.AllDirectories)) File.SetAttributes(f, FileAttributes.Normal);
            Directory.Delete(dir, true);
        }

        // A relative path of a manifest or a zip entry, refused if it could leave the folder it belongs to.
        public static string SafeRelative(string rel)
        {
            if (string.IsNullOrEmpty(rel) || rel.Length > 240) return null;
            string r = rel.Replace('\\', '/');
            if (r.StartsWith("/") || r.Contains(":") || r.Contains("//")) return null;
            foreach (var part in r.Split('/'))
                if (part.Length == 0 || part == "." || part == ".." || part.EndsWith(".") || part.EndsWith(" ")) return null;
            return r;
        }
    }

    // Semantic Versioning 2.0.0 precedence. "v" in front is accepted, as in Git tags.
    sealed class SemVer : IComparable<SemVer>
    {
        public readonly int Major, Minor, Patch;
        public readonly string[] Pre;
        readonly string text;

        SemVer(int a, int b, int c, string[] pre, string text) { Major = a; Minor = b; Patch = c; Pre = pre; this.text = text; }

        public bool IsPrerelease { get { return Pre.Length > 0; } }
        public override string ToString() { return text; }

        public static SemVer Parse(string s)
        {
            SemVer v;
            if (!TryParse(s, out v)) throw new FormatException("not a version: " + s);
            return v;
        }

        public static bool TryParse(string s, out SemVer v)
        {
            v = null;
            if (string.IsNullOrEmpty(s)) return false;
            if (s[0] == 'v' || s[0] == 'V') s = s.Substring(1);
            int plus = s.IndexOf('+');
            string core = plus >= 0 ? s.Substring(0, plus) : s;
            int dash = core.IndexOf('-');
            string nums = dash >= 0 ? core.Substring(0, dash) : core;
            string[] pre = dash >= 0 ? core.Substring(dash + 1).Split('.') : new string[0];
            string[] p = nums.Split('.');
            if (p.Length != 3) return false;
            int[] n = new int[3];
            for (int i = 0; i < 3; ++i)
                if (p[i].Length == 0 || (p[i].Length > 1 && p[i][0] == '0') || !p[i].All(char.IsDigit) || !int.TryParse(p[i], out n[i])) return false;
            foreach (var id in pre)
                if (id.Length == 0 || !id.All(c => char.IsLetterOrDigit(c) && c < 128 || c == '-') || (id.All(char.IsDigit) && id.Length > 1 && id[0] == '0')) return false;
            v = new SemVer(n[0], n[1], n[2], pre, core);
            return true;
        }

        public int CompareTo(SemVer o)
        {
            int c = Major.CompareTo(o.Major);
            if (c == 0) c = Minor.CompareTo(o.Minor);
            if (c == 0) c = Patch.CompareTo(o.Patch);
            if (c != 0) return c;
            if (Pre.Length == 0 && o.Pre.Length == 0) return 0;
            if (Pre.Length == 0) return 1;  // a release is above its pre-releases
            if (o.Pre.Length == 0) return -1;
            for (int i = 0; i < Math.Min(Pre.Length, o.Pre.Length); ++i)
            {
                bool an = Pre[i].All(char.IsDigit), bn = o.Pre[i].All(char.IsDigit);
                if (an && bn) c = long.Parse(Pre[i], CultureInfo.InvariantCulture).CompareTo(long.Parse(o.Pre[i], CultureInfo.InvariantCulture));
                else if (an) c = -1;
                else if (bn) c = 1;
                else c = string.CompareOrdinal(Pre[i], o.Pre[i]);
                if (c != 0) return Math.Sign(c);
            }
            return Pre.Length.CompareTo(o.Pre.Length);
        }
    }

    // ECDSA P-256 with SHA-256; the signature is r||s (64 bytes), base64 in the .sig file. The public key is built in.
    static class Signature
    {
        public static bool Verify(byte[] data, string sigFileText, string publicKeyBase64)
        {
            try
            {
                byte[] sig = Convert.FromBase64String(sigFileText.Trim());
                byte[] blob = Convert.FromBase64String(publicKeyBase64);
                if (sig.Length != 64 || blob.Length != 72) return false;
                using (var key = CngKey.Import(blob, CngKeyBlobFormat.EccPublicBlob))
                using (var ecdsa = new ECDsaCng(key))
                    return ecdsa.VerifyData(data, sig, HashAlgorithmName.SHA256);
            }
            catch (Exception)
            {
                return false;
            }
        }
    }

    sealed class FileEntry
    {
        public string Path, Sha256;
        public long Size;
    }

    // app/<version>/files.json: every file of a release package, with its size and SHA-256. Signed.
    sealed class FileList
    {
        public string Product, Version, Channel;
        public List<FileEntry> Files = new List<FileEntry>();

        public static FileList Parse(byte[] json)
        {
            var d = (Dictionary<string, object>)new JavaScriptSerializer().DeserializeObject(Encoding.UTF8.GetString(json));
            var f = new FileList { Product = (string)d["product"], Version = (string)d["version"], Channel = (string)d["channel"] };
            foreach (Dictionary<string, object> e in (object[])d["files"])
                f.Files.Add(new FileEntry { Path = (string)e["path"], Sha256 = ((string)e["sha256"]).ToLowerInvariant(), Size = Convert.ToInt64(e["size"], CultureInfo.InvariantCulture) });
            return f;
        }

        // Reads and checks the signature first: nothing of an unsigned list is used.
        public static FileList LoadVerified(string versionDir, string publicKey)
        {
            string json = Path.Combine(versionDir, "files.json"), sig = json + ".sig";
            if (!File.Exists(json) || !File.Exists(sig)) return null;
            byte[] data = File.ReadAllBytes(json);
            if (!Signature.Verify(data, File.ReadAllText(sig), publicKey)) return null;
            var list = Parse(data);
            if (list.Product != BuildInfo.Product || list.Version != new DirectoryInfo(versionDir).Name) return null;
            return list;
        }

        public FileEntry Find(string rel)
        {
            return Files.FirstOrDefault(e => string.Equals(e.Path, rel, StringComparison.OrdinalIgnoreCase));
        }

        // The package carries the game already built (app/<version>/tekken5.exe, signed in this list): the player's PC
        // only checks the disc. Otherwise the game is built on the player's PC from the kit.
        public FileEntry PrebuiltGame { get { return Find("app/" + Version + "/tekken5.exe"); } }
    }

    // release.json, an asset of every GitHub release: what the package is and where it can be installed. Signed.
    sealed class ReleaseManifest
    {
        public string Product, Version, Channel, Published, MinFrom, PackageName, PackageSha256, FilesSha256;
        public bool Prebuilt;  // the package carries the game built: installing it needs no build tools
        public long PackageSize;
        public Dictionary<string, string> Notes = new Dictionary<string, string>();

        public static ReleaseManifest Parse(byte[] json)
        {
            var d = (Dictionary<string, object>)new JavaScriptSerializer().DeserializeObject(Encoding.UTF8.GetString(json));
            var p = (Dictionary<string, object>)d["package"];
            var m = new ReleaseManifest
            {
                Product = (string)d["product"], Version = (string)d["version"], Channel = (string)d["channel"],
                Published = d.ContainsKey("published") ? (string)d["published"] : "",
                MinFrom = d.ContainsKey("min_upgrade_from") ? (string)d["min_upgrade_from"] : "0.0.0",
                PackageName = (string)p["name"], PackageSha256 = ((string)p["sha256"]).ToLowerInvariant(),
                PackageSize = Convert.ToInt64(p["size"], CultureInfo.InvariantCulture),
                FilesSha256 = ((string)d["files_sha256"]).ToLowerInvariant(),
                Prebuilt = d.ContainsKey("prebuilt") && d["prebuilt"] is bool && (bool)d["prebuilt"],
            };
            if (d.ContainsKey("notes"))
                foreach (var kv in (Dictionary<string, object>)d["notes"]) m.Notes[kv.Key] = (string)kv.Value;
            return m;
        }

        public string NotesFor(string lang)
        {
            string s;
            if (Notes.TryGetValue(lang, out s) || Notes.TryGetValue("en", out s)) return s;
            return "";
        }
    }

    // state.ini: which version runs, and the one before it. Written atomically, last, by an install.
    sealed class State
    {
        public string Current = "", Previous = "";
        readonly Paths paths;

        public State(Paths p)
        {
            paths = p;
            var ini = new Ini(p.State);
            Current = ini.Get("current");
            Previous = ini.Get("previous");
        }

        public void Save()
        {
            var ini = new Ini(paths.State);
            ini.Set("current", Current);
            ini.Set("previous", Previous);
            ini.Save();
        }
    }

    static class Log
    {
        static readonly object gate = new object();
        public static string FilePath;

        public static void Write(string text)
        {
            string line = DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss", CultureInfo.InvariantCulture) + "  " + text;
            lock (gate)
            {
                try
                {
                    if (FilePath != null)
                    {
                        Directory.CreateDirectory(Path.GetDirectoryName(FilePath));
                        File.AppendAllText(FilePath, line + Environment.NewLine, Encoding.UTF8);
                    }
                }
                catch (IOException) { }
                if (Program.Console) System.Console.Error.WriteLine(line);
            }
        }
    }
}
