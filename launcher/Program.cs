// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Tekken5Launcher.exe: the window, or with arguments the same work from a terminal (used by the certification).
//   --root <dir>        install folder (default: the launcher's own)
//   --status            version in use, previous, game generated or not
//   --check             look for an update (exit 0: none, 10: one, 2: offline)
//   --update            look for one and install it (exit 0: none or installed, 2: offline, 3: failed, nothing changed)
//   --prepare           make the version in use ready to play: with a built package (model A) check the disc of
//                       tekken5.ini once; otherwise build tekken5.exe from it (--generate does the same)
//   --generate          build tekken5.exe of the version in use from the disc of tekken5.ini (built package: --prepare)
//   --rollback          back to the previous version
//   --language <code>   set the language (en es fr de it); --play starts the game and waits for it (exit 4: not generated)
//   --iso=<file>        the disc image to use from now on (also --iso <file>)
//   --progress          for RecompLauncher's setup step: "progress <0..1> <text>" lines in UTF-8; with --generate, a game
//                       already generated for this version is left as it is ("progress 1 Already built"), and a wrong
//                       disc image is reported as "wrong-input game <reason>" (exit 5)
//   --accept-microsoft-license   accept, once, the licence of Microsoft's C++ libraries and Windows SDK, which the
//                       generation downloads from Microsoft when this PC has no matching Visual Studio
//   --tools             what the generation still has to download, and the space it needs
//   --diagnostics <file>  write a diagnostic report without personal data
//   --advise [--apply]  IronAdvisor: measures this PC (exit 6: the tests could not be completed); --apply keeps its choice
//   --texts             every text in the five languages, tab separated (translation check)
using System;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows;
using System.Windows.Threading;

namespace T5Launcher
{
    static class Program
    {
        public static bool Console;

        [DllImport("user32.dll")]
        static extern bool AllowSetForegroundWindow(int process);

        [DllImport("kernel32.dll")]
        static extern bool AttachConsole(int pid);

        [STAThread]
        static int Main(string[] args)
        {
            // From a link of a web page or a message: what comes after --invite is the link and nothing else, whatever it says.
            string invite = null;
            int link = Array.IndexOf(args, "--invite");
            if (link >= 0)
            {
                invite = Invitation.Code(string.Join(" ", args, link + 1, args.Length - link - 1));
                args = args.Take(link).ToArray();
            }
            string root = null;
            int r = Array.IndexOf(args, "--root");
            if (r >= 0 && r + 1 < args.Length) root = args[r + 1];
            var paths = root != null ? new Paths(root) : Paths.Locate(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'));
            var app = new App(paths);
            bool cli = args.Any(a => a.StartsWith("--", StringComparison.Ordinal) && a != "--root" && a != "--after-update" && a != "--shot" && a != "--shot-page" && a != "--shot-language" && a != "--shot-size" && a != "--shot-all");
            if (cli)
            {
                Console = true;
                AttachConsole(-1);
                try
                {
                    return Cli(app, args);
                }
                catch (Exception e)
                {
                    System.Console.Error.WriteLine("error: " + e.Message);
                    return 1;
                }
            }
            if (invite != null)
            {
                AllowSetForegroundWindow(-1);  // the one that is open may come to the front
                if (Invitation.Hand(invite)) return 0;
            }
            if (!app.Open())
            {
                Lang.Set(Lang.FromWindows());
                MessageBox.Show(app.LastError, "Tekken 5 Native Recomp", MessageBoxButton.OK, MessageBoxImage.Error);
                return 1;
            }
            string words = Value(args, "--shot-language");
            Lang.Set(words ?? app.Language);
            var program = new Application();
            var window = new MainWindow(app, args.Contains("--after-update"), invite);
            string png = Value(args, "--shot");
            if (png != null)
            {
                // Documentation and certification: draws a page once the window has settled, saves it as PNG and closes.
                var t = new DispatcherTimer { Interval = TimeSpan.FromSeconds(2) };
                t.Tick += (s, e) =>
                {
                    t.Stop();
                    var size = (Value(args, "--shot-size") ?? "0x0").Split('x');
                    window.Shell.Save(png, int.Parse(size[0]), int.Parse(size[1]));
                    window.Shell.Window.Close();
                };
                window.Shell.Window.Loaded += (s, e) =>
                {
                    string page = Value(args, "--shot-page");
                    if (page != null) window.Shell.Open(page);
                    t.Start();
                };
            }
            string all = Value(args, "--shot-all");
            if (all != null) window.Shell.Window.Loaded += (s, e) => window.Shell.Window.Dispatcher.BeginInvoke(new Action(() => { window.Certify(all); window.Shell.Window.Close(); }), DispatcherPriority.ApplicationIdle);
            return program.Run(window.Shell.Window);
        }

        static void Say(string s) { System.Console.WriteLine(s); }

        // --name=value or --name value
        static string Value(string[] args, string name)
        {
            for (int i = 0; i < args.Length; i++)
            {
                if (args[i].StartsWith(name + "=", StringComparison.Ordinal)) return args[i].Substring(name.Length + 1);
                if (args[i] == name && i + 1 < args.Length) return args[i + 1];
            }
            return null;
        }

        // RecompLauncher reads what its setup step prints as UTF-8; the console's own code page would spoil accents.
        static void ProgressLines(App app)
        {
            var utf8 = new System.Text.UTF8Encoding(false);
            System.Console.SetOut(new StreamWriter(System.Console.OpenStandardOutput(), utf8) { AutoFlush = true });
            System.Console.SetError(new StreamWriter(System.Console.OpenStandardError(), utf8) { AutoFlush = true });
            string lastText = null;
            double lastF = 0;
            app.Progress = (text, f) =>
            {
                if (f < 0) f = lastF;
                if (text == lastText && f - lastF < 0.005) return;
                lastText = text;
                lastF = f;
                Say("progress " + Math.Min(1, Math.Max(0, f)).ToString("0.###", System.Globalization.CultureInfo.InvariantCulture) + " " + text);
            };
        }

        static int Cli(App app, string[] args)
        {
            if (args.Contains("--texts"))
            {
                Say("key\t" + string.Join("\t", Lang.Codes));
                foreach (var k in Lang.Keys) Say(k + "\t" + string.Join("\t", Lang.Row(k)));
                return 0;
            }
            if (!app.Open())
            {
                Say(app.LastError);
                return 1;
            }
            int li = Array.IndexOf(args, "--language");
            if (li >= 0 && li + 1 < args.Length)
            {
                if (!Lang.Set(args[li + 1])) { Say("unknown language " + args[li + 1]); return 1; }
                app.Language = args[li + 1];
            }
            else Lang.Set(app.Language);
            string iso = Value(args, "--iso");
            if (iso != null) app.Iso = Path.GetFullPath(iso);
            bool progress = args.Contains("--progress");
            if (progress) ProgressLines(app);
            else app.Progress = (text, f) => { if (f < 0 || f >= 1 || ((int)(f * 1000)) % 50 == 0) Log.Write(text); };
            int code = 0;
            if (args.Contains("--accept-microsoft-license") && !app.MicrosoftLicense)
            {
                app.MicrosoftLicense = true;
                Log.Write("Microsoft licence accepted from the command line");
            }
            string diag = Value(args, "--diagnostics");
            if (diag != null)
            {
                Diagnostics.Save(app, Path.GetFullPath(diag));
                Say("diagnostics: " + Path.GetFullPath(diag));
            }
            if (args.Contains("--tools") && app.Prebuilt) Say("built package: no build tools needed");
            else if (args.Contains("--tools"))
            {
                var plan = app.PlanTools();
                foreach (var n in plan.Need) Say("missing " + n.Component.Id + " " + n.Component.Version + ": " + n.Remaining + " bytes to download");
                Say("download " + plan.Download + " bytes; space " + plan.Space + " bytes; free " + plan.Free + " bytes; folder " + plan.Folder
                    + (plan.Consent != null && !app.MicrosoftLicense ? "; licence to accept: " + plan.Consent.Component.LicenseUrl : ""));
            }
            if (args.Contains("--rollback"))
            {
                if (!app.Rollback()) { Say("no previous version"); return 1; }
                Say("rolled back to " + app.S.Current);
            }
            if ((args.Contains("--check") || args.Contains("--update")) && Paths.Managed) Say(Lang.T("managed_updates"));
            else if (args.Contains("--check") || args.Contains("--update"))
            {
                UpdateOffer offer;
                try
                {
                    offer = app.Check(false);
                }
                catch (System.Net.WebException e)
                {
                    Say("offline: " + e.Message);
                    return 2;
                }
                if (offer == null) Say("up to date: " + app.S.Current);
                else
                {
                    Say("available: " + offer.Version + " (" + offer.Manifest.Channel + ")");
                    if (args.Contains("--check")) return 10;
                    var res = app.Install(offer, CancellationToken.None);
                    Say("install: " + res + (app.LastError != "" && res == UpdateResult.Failed ? " - " + app.LastError : ""));
                    if (res == UpdateResult.Failed || res == UpdateResult.NeedDisc) return 3;
                    if (res == UpdateResult.InstalledRestart) new Installer(app.P).SwapLauncher(app.S.Current);
                }
            }
            // Built package (model A): --prepare (and --generate, as RecompLauncher setups of 0.0.2 call it) checks the disc.
            if (app.Prebuilt && (args.Contains("--prepare") || args.Contains("--generate")))
            {
                try
                {
                    app.Prepare(CancellationToken.None);
                }
                catch (WrongDiscException e)
                {
                    Say((progress ? "wrong-input game " : "") + e.Message);
                    return 5;
                }
                catch (Exception)
                {
                    Say(app.LastError);
                    return 1;
                }
                if (progress) Say("progress 1 " + Lang.T("disc_ok", app.Edition.Label));
                Say("ready: " + app.GameExe);
            }
            bool generate = !app.Prebuilt && (args.Contains("--generate") || args.Contains("--prepare"));
            if (generate && progress && app.GameReady())
            {
                if (app.P.Data != null && !File.Exists(app.P.Ready)) File.Copy(Path.Combine(app.P.Version(app.S.Current), "generated.ini"), app.P.Ready, true);
                Say("progress 1 Already built");
                return 0;
            }
            if (generate)
            {
                try
                {
                    app.Generate(CancellationToken.None);
                }
                catch (WrongDiscException e) when (progress)
                {
                    Say("wrong-input game " + e.Message);
                    return 5;
                }
                catch (Exception) when (progress)
                {
                    Say(app.LastError);  // the reason, last, in the player's language
                    return 1;
                }
                if (progress) Say("progress 1 " + Lang.T("gen_ready", app.S.Current));
                Say("generated: " + app.GameExe);
            }
            // IronAdvisor without the window: measures, records, and with --apply also writes the settings.
            if (args.Contains("--advise"))
            {
                if (app.Prebuilt && !app.DiscReady) app.Prepare(CancellationToken.None);
                var advice = AdvisorRecord.Measure(app, CancellationToken.None, (text, f) => Say(text));
                foreach (var line in advice.MachineLines.Concat(advice.ResultLines)) Say(line);
                Say(advice.Text());
                Say(string.Format(System.Globalization.CultureInfo.InvariantCulture, "seconds: {0:0.0}", advice.Seconds));
                if (args.Contains("--apply")) advice.Apply(app.P);
                return advice.Choice.Measured ? 0 : 6;
            }
            if (args.Contains("--play") && !app.GameReady())
            {
                Say(Lang.T("gen_needed"));
                return 4;
            }
            if (args.Contains("--play") && app.Prebuilt && !app.DiscReady)
            {
                try { app.Prepare(CancellationToken.None); }
                catch (Exception) { Say(app.LastError); return 4; }
            }
            if (args.Contains("--play"))
            {
                using (var p = app.StartGame(false))
                {
                    p.WaitForExit();
                    code = p.ExitCode;
                }
            }
            if (args.Contains("--status") || code == 0)
            {
                Say("launcher " + BuildInfo.Version + "; current " + app.S.Current + "; previous " + (app.S.Previous == "" ? "-" : app.S.Previous)
                    + "; game " + (app.Prebuilt ? (app.GameReady() ? "prebuilt" : "prebuilt damaged") : app.GameReady() ? "generated" : "not generated")
                    + (app.Prebuilt ? "; disc " + (app.DiscReady ? "verified" : "not verified") : "") + "; edition " + app.Edition.Id + "; language " + Lang.Code + "; channel " + app.Channel + "; auto " + (app.AutoUpdate ? 1 : 0));
            }
            return code;
        }
    }
}
