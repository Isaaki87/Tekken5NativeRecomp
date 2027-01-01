// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What the window and the command line both do: the installed versions, the player's settings, the game, updates.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Threading;

namespace T5Launcher
{
    enum UpdateResult { None, Installed, InstalledRestart, Offline, Failed, NeedDisc }

    sealed class App
    {
        public readonly Paths P;
        public State S;
        public FileList Files;  // of the version in use, signature checked
        public string LastError = "";
        public UpdateOffer Offer;
        public Action<string, double> Progress = delegate { };

        public App(Paths p)
        {
            P = p;
            Log.FilePath = Path.Combine(p.Logs, "launcher.log");
        }

        Ini LauncherIni { get { return new Ini(P.LauncherIni); } }

        public string Setting(string key, string fallback) { return LauncherIni.Get(key, fallback); }

        public void SetSetting(string key, string value)
        {
            var ini = LauncherIni;
            ini.Set(key, value);
            ini.Save();
        }

        // The player accepted Microsoft's licence for its C++ libraries and Windows SDK (downloaded from Microsoft).
        public bool MicrosoftLicense
        {
            get { return Setting("microsoft_license", "").StartsWith("accepted", StringComparison.Ordinal); }
            set { SetSetting("microsoft_license", value ? "accepted " + DateTime.UtcNow.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture) : ""); }
        }

        Generator NewGenerator(string version, string dir, FileList list)
        {
            return new Generator(P, version, dir, list)
            {
                Progress = Progress, Consent = MicrosoftLicense, Reuse = Setting("toolchain_reuse", "1") != "0", ToolchainBase = Setting("toolchain_base", ""),
            };
        }

        // What the generation of the version in use still has to download, and the space it needs.
        public ToolPlan PlanTools()
        {
            var gen = NewGenerator(S.Current, P.Version(S.Current), Files);
            var setup = gen.Setup();
            var need = setup.Plan(new Toolchain());
            return new ToolPlan
            {
                Need = need, Download = need.Sum(n => n.Remaining), Space = ToolchainSetup.SpaceNeeded(need) + Generator.BuildSpace,
                Free = setup.FreeSpace(), Folder = setup.Root, Consent = need.FirstOrDefault(n => n.Component.Consent),
            };
        }

        public bool AutoUpdate { get { return Setting("auto_update", "1") != "0"; } set { SetSetting("auto_update", value ? "1" : "0"); } }
        public string Channel { get { return Setting("channel", BuildInfo.Channel) == "preview" ? "preview" : "stable"; } set { SetSetting("channel", value); } }

        // First start: the language of Windows. Afterwards: the one chosen here, or in the game's own menu.
        // "auto" (RecompLauncher's choice "Same as Windows") is the language of Windows every time.
        public string Language
        {
            get
            {
                string l = Setting("language", "");
                if (Array.IndexOf(Lang.Codes, l) >= 0) return l;
                if (l == "auto") return Lang.FromWindows();
                string game = new Ini(P.GameIni).Get("language", "");
                return File.Exists(P.LauncherIni) && Array.IndexOf(Lang.Codes, game) >= 0 ? game : Lang.FromWindows();
            }
            set
            {
                SetSetting("language", value);
                var g = GameSettings.Open(P);
                g.Set("language", value);
                g.Save();
            }
        }

        public Edition Edition { get { return P.Edition; } }

        public string Iso
        {
            get { return new Ini(P.GameIni).Get("iso", ""); }
            set
            {
                // The image says which edition it is. One that is not of either stays with the edition in use, whose check refuses it.
                var e = Edition.Of(value);
                if (e != null) Use(e);
                var g = GameSettings.Open(P);
                if (g.Get("iso", null) == value) return;  // the player's file is rewritten only for a change
                g.Set("iso", value);
                g.Save();
            }
        }

        // From now on the program, settings and saves of that edition.
        public void Use(Edition e)
        {
            if (P.Edition == e) return;
            var from = new GameSettings(P);
            bool had = File.Exists(P.GameIni);
            P.Edition = e;
            SetSetting("edition", e.Id);
            if (had && !File.Exists(P.GameIni)) from.CopyTo(P);  // an edition used for the first time starts with the player's own picture, sound and buttons
            Log.Write("edition in use: " + e.Serial);
        }

        // The disc chosen before for an edition, "" when none or it is not there any more.
        public string IsoOf(Edition e)
        {
            string iso = new Ini(Path.Combine(P.User, e.Folder, "tekken5.ini")).Get("iso", "");
            return iso != "" && File.Exists(iso) ? iso : "";
        }

        // Which version is in use; a version whose files.json is not signed is never used.
        public bool Open()
        {
            new Installer(P).CleanUp();
            P.Edition = Edition.ById(Setting("edition", "pal"));
            S = new State(P);
            if (Paths.Managed) OpenManaged();
            else AdoptExtracted();
            if (!string.IsNullOrEmpty(S.Current)) Files = FileList.LoadVerified(P.Version(S.Current), BuildInfo.PublicKey);
            if (Files == null && !string.IsNullOrEmpty(S.Previous))
            {
                Files = FileList.LoadVerified(P.Version(S.Previous), BuildInfo.PublicKey);
                if (Files != null)
                {
                    Log.Write("version " + S.Current + " is not usable; back to " + S.Previous);
                    S.Current = S.Previous;
                    S.Previous = "";
                    S.Save();
                }
            }
            if (Files == null && Directory.Exists(P.App))
            {
                foreach (var d in Directory.GetDirectories(P.App).Select(Path.GetFileName)
                    .Select(n => { SemVer v; return SemVer.TryParse(n, out v) ? v : null; }).Where(v => v != null).OrderByDescending(v => v))
                {
                    Files = FileList.LoadVerified(P.Version(d.ToString()), BuildInfo.PublicKey);
                    if (Files == null) continue;
                    S.Current = d.ToString();
                    S.Save();
                    break;
                }
            }
            if (Files == null)
            {
                LastError = "no signed version in " + P.App;
                return false;
            }
            Log.Write("launcher " + BuildInfo.Version + ", version in use " + S.Current + (S.Previous != "" ? ", previous " + S.Previous : ""));
            return true;
        }

        // A newer package extracted by hand over an install (the way from 0.0.1 for a PC without its build tools): this
        // launcher's own signed version becomes the one in use, and the old one the previous. Not after the player went
        // back from this version (Restore keeps the newer launcher in place when run from the command line).
        void AdoptExtracted()
        {
            string mine = BuildInfo.Version;
            SemVer m, c;
            if (string.IsNullOrEmpty(S.Current) || S.Current == mine || !SemVer.TryParse(mine, out m) || !SemVer.TryParse(S.Current, out c)) return;
            if (m.CompareTo(c) <= 0 || Setting("skip_version", "") == mine) return;
            if (FileList.LoadVerified(P.Version(mine), BuildInfo.PublicKey) == null) return;
            Log.Write("version " + mine + " found extracted over " + S.Current + ": now in use, " + S.Current + " kept as previous");
            S.Previous = S.Current;
            S.Current = mine;
            S.Save();
        }

        // Under RecompLauncher the version in use is the release it installed, this launcher's own. The other versions'
        // folders hold only what was generated for them (RecompLauncher took their release files away): they go.
        void OpenManaged()
        {
            string mine = BuildInfo.Version;
            if (FileList.LoadVerified(P.Version(mine), BuildInfo.PublicKey) == null) return;
            if (S.Current != mine || S.Previous != "")
            {
                Log.Write("RecompLauncher: version in use " + mine + " (was " + (S.Current == "" ? "-" : S.Current) + ")");
                S.Current = mine;
                S.Previous = "";
                S.Save();
            }
            foreach (var d in Directory.GetDirectories(P.App))
            {
                SemVer v;
                string n = Path.GetFileName(d);
                if (n == mine || !SemVer.TryParse(n, out v)) continue;
                try { T5Launcher.Files.DeleteTree(d); Log.Write("RecompLauncher: removed " + d); }
                catch (IOException) { } catch (UnauthorizedAccessException) { }
            }
        }

        public SemVer Installed { get { return SemVer.Parse(S.Current); } }

        public string GameExe { get { return Path.Combine(P.Version(S.Current), Edition.Exe); } }

        // The version in use carries the game built (model A): no build tools, only the player's disc is checked.
        public bool Prebuilt { get { return Files != null && Files.PrebuiltGame != null; } }

        readonly Dictionary<string, string> hashed = new Dictionary<string, string>();  // path, size and time; of each edition's program

        // SHA-256 of the game, computed again only when the file changed (the window asks often).
        string GameSha256()
        {
            var fi = new FileInfo(GameExe);
            if (!fi.Exists) return null;
            string key = fi.FullName + "|" + fi.Length + "|" + fi.LastWriteTimeUtc.Ticks, sha;
            if (!hashed.TryGetValue(key, out sha)) hashed[key] = sha = T5Launcher.Files.Sha256(fi.FullName);
            return sha;
        }

        // The game of this version is the file its signed list names (built package), or the one generated here.
        public bool GameReady()
        {
            if (Prebuilt)
            {
                var game = Files.Find("app/" + S.Current + "/" + Edition.Exe);
                return game != null && GameSha256() == game.Sha256;
            }
            if (Edition != Edition.Pal) return false;  // the kit of the versions built on the player's PC knows one edition
            var rec = new Ini(Path.Combine(P.Version(S.Current), "generated.ini"));
            return File.Exists(GameExe) && rec.Get("version") == S.Current && rec.Get("sha256") == GameSha256();
        }

        // The disc chosen is the one checked before (path, size and time unchanged).
        public bool DiscReady { get { return !string.IsNullOrEmpty(Iso) && Generator.DiscVerified(P, Iso); } }

        // Built package: checks the player's disc once (the whole image) and records it. Otherwise: the generation.
        public void Prepare(CancellationToken cancel)
        {
            if (!Prebuilt) { Generate(cancel); return; }
            var gen = NewGenerator(S.Current, P.Version(S.Current), Files);
            var outer = Progress;
            gen.Progress = (text, f) => outer(text, f < 0 ? f : Math.Max(0, Math.Min(1, (f - 0.03) / 0.05)));
            try
            {
                if (P.Data != null) File.Delete(P.Ready);
                if (!GameReady()) throw new GenerationException(Lang.T("not_verified", Edition.Exe));
                gen.VerifyDisc(Iso, null, cancel);
                if (P.Data != null)
                {
                    var r = new Ini(P.Ready);
                    r.Set("version", S.Current);
                    r.Set("sha256", GameSha256());
                    r.Set("prebuilt", "1");
                    r.Set("disc", "verified");
                    r.Save();
                }
                Log.Write("disc verified: " + Iso);
            }
            catch (Exception e) when (!(e is OperationCanceledException) && !(e is WrongDiscException))
            {
                LastError = Lang.T("gen_failed", e.Message.TrimEnd('.', ' '), gen.LogFile);
                Log.Write(LastError);
                throw;
            }
            catch (WrongDiscException e)
            {
                LastError = e.Message;
                Log.Write("disc refused: " + e.Message);
                throw;
            }
        }

        // setup: the game's own menu first, at one of its pages (host/play/menu.cpp; 0: the first one).
        public Process StartGame(bool setup, int page = 0)
        {
            if (!GameReady()) throw new InvalidOperationException(Lang.T("not_verified", Edition.Exe));
            if (Prebuilt && !setup && !DiscReady) throw new InvalidOperationException(Lang.T(string.IsNullOrEmpty(Iso) ? "disc_none" : "disc_bad"));
            var g = GameSettings.Open(P);
            g.Set("language", Lang.Code);
            g.Save();
            var psi = new ProcessStartInfo(GameExe, "--user-dir \"" + P.Game + "\"" + (setup ? " --setup" + (page > 0 ? " --menu-page " + page : "") : ""))
            {
                UseShellExecute = false,
                WorkingDirectory = P.Version(S.Current),
            };
            Log.Write("start " + GameExe + (setup ? " --setup" : "") + ", language " + Lang.Code);
            psi.EnvironmentVariables["T5_LAUNCHER"] = "1";  // the window says what the game would
            return Process.Start(psi);
        }

        // The same game, for an online room: it answers by its standard output. Its settings are only read.
        public ProcessStartInfo OnlineGame()
        {
            if (!GameReady()) throw new InvalidOperationException(Lang.T("not_verified", Edition.Exe));
            if (Prebuilt && !DiscReady) throw new InvalidOperationException(Lang.T(string.IsNullOrEmpty(Iso) ? "disc_none" : "disc_bad"));
            GameSettings.Open(P);  // the disc chosen here, in the game's settings
            Log.Write("start " + GameExe + " --online");
            var psi = new ProcessStartInfo(GameExe, "--online --user-dir \"" + P.Game + "\"") { WorkingDirectory = P.Version(S.Current) };
            psi.EnvironmentVariables["T5_LAUNCHER"] = "1";
            return psi;
        }

        // The same with the other edition, for a quick match that looks with both. null: its disc has not been chosen, or not been checked yet.
        public ProcessStartInfo OnlineGame(Edition e)
        {
            var was = P.Edition;
            try { P.Edition = e; return Prebuilt && GameReady() && DiscReady ? OnlineGame() : null; }
            finally { P.Edition = was; }
        }

        // Only looks at who is on the local network: no disc is needed for that.
        public ProcessStartInfo LookAround() { return new ProcessStartInfo(GameExe, "--lan") { WorkingDirectory = P.Version(S.Current) }; }
        public static string Self { get { return System.Reflection.Assembly.GetExecutingAssembly().Location; } }
        public string OnlineLogs { get { return Path.Combine(P.Logs, "online"); } }

        // After the game: a language chosen in its own menu becomes the launcher's too.
        public bool AdoptGameLanguage()
        {
            string game = new Ini(P.GameIni).Get("language", "");  // of the edition that was played
            if (Array.IndexOf(Lang.Codes, game) < 0 || game == Lang.Code) return false;
            SetSetting("language", game);
            Lang.Set(game);
            return true;
        }

        public void Generate(CancellationToken cancel)
        {
            var gen = NewGenerator(S.Current, P.Version(S.Current), Files);
            try
            {
                if (P.Data != null) File.Delete(P.Ready);  // a generation cut short never looks finished
                gen.Run(Iso, P.Version(S.Current), cancel);
                if (P.Data != null) File.Copy(Path.Combine(P.Version(S.Current), "generated.ini"), P.Ready, true);
            }
            catch (Exception e)
            {
                LastError = Lang.T("gen_failed", e.Message.TrimEnd('.', ' '), gen.LogFile);
                Log.Write(LastError);
                throw;
            }
        }

        // automatic: a version the player went back from is not offered again by the automatic check.
        public UpdateOffer Check(bool automatic)
        {
            if (Paths.Managed) throw new InvalidOperationException(Lang.T("managed_updates"));
            var u = new Updater(P, Setting("update_api", "")) { Progress = Progress };
            Offer = u.Check(Installed, Channel);
            if (Offer != null && automatic && Offer.Version.ToString() == Setting("skip_version", ""))
            {
                Log.Write("update " + Offer.Version + " skipped: the player went back from it");
                Offer = null;
            }
            SetSetting("last_check", DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ssZ", CultureInfo.InvariantCulture));
            Log.Write(Offer == null ? "no update for " + S.Current + " on channel " + Channel : "update available: " + Offer.Version);
            return Offer;
        }

        // Download, verify, stage, generate, switch. Whatever fails, the version in use stays as it was.
        public UpdateResult Install(UpdateOffer offer, CancellationToken cancel)
        {
            string staging = null;
            var inst = new Installer(P) { Progress = Progress };
            try
            {
                var u = new Updater(P, Setting("update_api", "")) { Progress = Progress };
                string zip = u.Download(offer, cancel);
                Progress(Lang.T("installing", offer.Version), -1);
                staging = inst.Stage(zip, offer.Manifest);
                var list = FileList.Parse(File.ReadAllBytes(Path.Combine(staging, "files.json")));
                bool hadGame = GameReady();
                if (list.PrebuiltGame != null)
                {
                    // Already checked against the signed list by Stage; the test hook stands where a generation would be.
                    if (Environment.GetEnvironmentVariable("T5_TEST_FAIL") == "generation") throw new UpdateException("test failure at generation");
                    Log.Write("update " + offer.Manifest.Version + ": the game comes built in the package, nothing to generate");
                }
                else if (hadGame && Generator.Inputs(Files, S.Current) == Generator.Inputs(list, offer.Manifest.Version))
                    ReuseGame(staging, offer.Manifest.Version);  // only the launcher changed: the game is the same
                else if (hadGame || !string.IsNullOrEmpty(Iso))
                {
                    if (string.IsNullOrEmpty(Iso) || !File.Exists(Iso))
                    {
                        LastError = Lang.T("no_disc_for_update", offer.Version);
                        Files_DeleteStaging(staging);
                        return UpdateResult.NeedDisc;
                    }
                    var gen = NewGenerator(offer.Manifest.Version, staging, list);
                    try
                    {
                        if (Environment.GetEnvironmentVariable("T5_TEST_FAIL") == "generation") throw new GenerationException("test failure at generation");
                        gen.Run(Iso, staging, cancel);
                    }
                    catch (Exception e)
                    {
                        throw new UpdateException(Lang.T("gen_failed", e.Message, gen.LogFile));
                    }
                }
                bool swap = inst.Commit(staging, offer.Manifest.Version, S);
                staging = null;
                Files = FileList.LoadVerified(P.Version(S.Current), BuildInfo.PublicKey);
                Log.Write("installed " + S.Current + " (previous " + S.Previous + ")");
                File.Delete(Path.Combine(P.Downloads, offer.Manifest.PackageName));
                return swap ? UpdateResult.InstalledRestart : UpdateResult.Installed;
            }
            catch (Exception e) when (!(e is OperationCanceledException))
            {
                LastError = Lang.T("install_failed", e.Message, S.Current);
                Log.Write(LastError);
                if (staging != null) Files_DeleteStaging(staging);
                return UpdateResult.Failed;
            }
            catch (OperationCanceledException)
            {
                if (staging != null) Files_DeleteStaging(staging);
                throw;
            }
        }

        // The same kit and tools give the same program: the one in use, and the runtime beside it, go to the new version.
        void ReuseGame(string staging, string version)
        {
            if (Environment.GetEnvironmentVariable("T5_TEST_FAIL") == "generation") throw new UpdateException("test failure at generation");
            string from = P.Version(S.Current);
            var rec = new Ini(Path.Combine(from, "generated.ini"));
            File.Copy(Path.Combine(from, "tekken5.exe"), Path.Combine(staging, "tekken5.exe"), true);
            foreach (var dll in rec.Get("runtime").Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries))
                if (File.Exists(Path.Combine(from, dll))) File.Copy(Path.Combine(from, dll), Path.Combine(staging, dll), true);
            if (T5Launcher.Files.Sha256(Path.Combine(staging, "tekken5.exe")) != rec.Get("sha256")) throw new UpdateException(Lang.T("err_hash", "tekken5.exe"));
            var to = new Ini(Path.Combine(staging, "generated.ini"));
            foreach (var key in new[] { "sha256", "clang", "runtime", "generated_code", "date" }) to.Set(key, rec.Get(key));
            to.Set("version", version);
            to.Set("inputs", Generator.Inputs(FileList.Parse(File.ReadAllBytes(Path.Combine(staging, "files.json"))), version));
            to.Set("reused_from", S.Current);
            to.Save();
            Log.Write("update " + version + ": same kit and tools as " + S.Current + ", game reused without a new generation");
        }

        static void Files_DeleteStaging(string staging)
        {
            try { T5Launcher.Files.DeleteTree(staging); } catch (IOException) { } catch (UnauthorizedAccessException) { }
        }

        public bool Rollback()
        {
            var inst = new Installer(P);
            string from = S.Current;
            if (!inst.Rollback(S)) return false;
            SetSetting("skip_version", from);
            Files = FileList.LoadVerified(P.Version(S.Current), BuildInfo.PublicKey);
            Log.Write("rolled back to " + S.Current);
            return true;
        }

        public bool PreviousUsable
        {
            get { return !string.IsNullOrEmpty(S.Previous) && FileList.LoadVerified(P.Version(S.Previous), BuildInfo.PublicKey) != null; }
        }

        // Replace the launcher in the install folder and start it again.
        public void SwapAndRestart()
        {
            new Installer(P).SwapLauncher(S.Current);
            Process.Start(new ProcessStartInfo(P.RootLauncher) { UseShellExecute = false, WorkingDirectory = P.Root });
        }
    }
}
