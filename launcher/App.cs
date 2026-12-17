// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What the window and the command line both do: the installed versions, the player's settings, the game, updates.
using System;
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

        public bool AutoUpdate { get { return Setting("auto_update", "1") != "0"; } set { SetSetting("auto_update", value ? "1" : "0"); } }
        public string Channel { get { return Setting("channel", BuildInfo.Channel) == "preview" ? "preview" : "stable"; } set { SetSetting("channel", value); } }

        // First start: the language of Windows. Afterwards: the one chosen here, or in the game's own menu.
        public string Language
        {
            get
            {
                string l = Setting("language", "");
                if (Array.IndexOf(Lang.Codes, l) >= 0) return l;
                string game = new Ini(P.GameIni).Get("language", "");
                return File.Exists(P.LauncherIni) && Array.IndexOf(Lang.Codes, game) >= 0 ? game : Lang.FromWindows();
            }
            set
            {
                SetSetting("language", value);
                var g = new Ini(P.GameIni);
                g.Set("language", value);
                g.Save();
            }
        }

        public string Iso
        {
            get { return new Ini(P.GameIni).Get("iso", ""); }
            set
            {
                var g = new Ini(P.GameIni);
                g.Set("iso", value);
                g.Save();
            }
        }

        // Which version is in use; a version whose files.json is not signed is never used.
        public bool Open()
        {
            new Installer(P).CleanUp();
            S = new State(P);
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

        public SemVer Installed { get { return SemVer.Parse(S.Current); } }

        public string GameExe { get { return Path.Combine(P.Version(S.Current), "tekken5.exe"); } }

        // The game of this version was generated here and is still that file.
        public bool GameReady()
        {
            var rec = new Ini(Path.Combine(P.Version(S.Current), "generated.ini"));
            return File.Exists(GameExe) && rec.Get("version") == S.Current && rec.Get("sha256") == T5Launcher.Files.Sha256(GameExe);
        }

        public Process StartGame(bool setup)
        {
            if (!GameReady()) throw new InvalidOperationException(Lang.T("not_verified", "tekken5.exe"));
            var g = new Ini(P.GameIni);
            g.Set("language", Lang.Code);
            g.Save();
            var psi = new ProcessStartInfo(GameExe, "--user-dir \"" + P.User + "\"" + (setup ? " --setup" : ""))
            {
                UseShellExecute = false,
                WorkingDirectory = P.Version(S.Current),
            };
            Log.Write("start " + GameExe + (setup ? " --setup" : "") + ", language " + Lang.Code);
            return Process.Start(psi);
        }

        // After the game: a language chosen in its own menu becomes the launcher's too.
        public bool AdoptGameLanguage()
        {
            string game = new Ini(P.GameIni).Get("language", "");
            if (Array.IndexOf(Lang.Codes, game) < 0 || game == Lang.Code) return false;
            SetSetting("language", game);
            Lang.Set(game);
            return true;
        }

        public void Generate(CancellationToken cancel)
        {
            var gen = new Generator(P, S.Current, P.Version(S.Current), Files) { Progress = Progress };
            try
            {
                gen.Run(Iso, P.Version(S.Current), cancel);
            }
            catch (Exception e)
            {
                LastError = Lang.T("gen_failed", e.Message, gen.LogFile);
                Log.Write(LastError);
                throw;
            }
        }

        // automatic: a version the player went back from is not offered again by the automatic check.
        public UpdateOffer Check(bool automatic)
        {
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
                if (hadGame || !string.IsNullOrEmpty(Iso))
                {
                    if (string.IsNullOrEmpty(Iso) || !File.Exists(Iso))
                    {
                        LastError = Lang.T("no_disc_for_update", offer.Version);
                        Files_DeleteStaging(staging);
                        return UpdateResult.NeedDisc;
                    }
                    var gen = new Generator(P, offer.Manifest.Version, staging, list) { Progress = Progress };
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
