// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Tekken5Launcher.exe: the window, or with arguments the same work from a terminal (used by the certification).
//   --root <dir>        install folder (default: the launcher's own)
//   --status            version in use, previous, game generated or not
//   --check             look for an update (exit 0: none, 10: one, 2: offline)
//   --update            look for one and install it (exit 0: none or installed, 2: offline, 3: failed, nothing changed)
//   --generate          build tekken5.exe of the version in use from the disc of tekken5.ini
//   --rollback          back to the previous version
//   --language <code>   set the language (en es fr de it); --play starts the game and waits for it
//   --texts             every text in the five languages, tab separated (translation check)
using System;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

namespace T5Launcher
{
    static class Program
    {
        public static bool Console;

        [DllImport("kernel32.dll")]
        static extern bool AttachConsole(int pid);

        [STAThread]
        static int Main(string[] args)
        {
            string root = null;
            int r = Array.IndexOf(args, "--root");
            if (r >= 0 && r + 1 < args.Length) root = args[r + 1];
            var paths = root != null ? new Paths(root) : Paths.Locate(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'));
            var app = new App(paths);
            bool cli = args.Any(a => a.StartsWith("--", StringComparison.Ordinal) && a != "--root" && a != "--after-update" && a != "--shot");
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
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            if (!app.Open())
            {
                Lang.Set(Lang.FromWindows());
                MessageBox.Show(app.LastError, "Tekken 5 Native Recomp", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return 1;
            }
            Lang.Set(app.Language);
            var form = new MainForm(app, args.Contains("--after-update"));
            int shot = Array.IndexOf(args, "--shot");
            if (shot >= 0 && shot + 1 < args.Length)
            {
                // Documentation and certification: draws the window once it has settled, saves it as PNG and closes.
                string png = args[shot + 1];
                var t = new System.Windows.Forms.Timer { Interval = 3000 };
                t.Tick += (s, e) =>
                {
                    t.Stop();
                    using (var bmp = new System.Drawing.Bitmap(form.Width, form.Height))
                    {
                        form.DrawToBitmap(bmp, new System.Drawing.Rectangle(0, 0, bmp.Width, bmp.Height));
                        bmp.Save(png, System.Drawing.Imaging.ImageFormat.Png);
                    }
                    form.Close();
                };
                form.Shown += (s, e) => t.Start();
            }
            Application.Run(form);
            return 0;
        }

        static void Say(string s) { System.Console.WriteLine(s); }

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
            app.Progress = (text, f) => { if (f < 0 || f >= 1 || ((int)(f * 1000)) % 50 == 0) Log.Write(text); };
            int code = 0;
            if (args.Contains("--rollback"))
            {
                if (!app.Rollback()) { Say("no previous version"); return 1; }
                Say("rolled back to " + app.S.Current);
            }
            if (args.Contains("--check") || args.Contains("--update"))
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
            if (args.Contains("--generate"))
            {
                app.Generate(CancellationToken.None);
                Say("generated: " + app.GameExe);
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
                    + "; game " + (app.GameReady() ? "generated" : "not generated") + "; language " + Lang.Code + "; channel " + app.Channel + "; auto " + (app.AutoUpdate ? 1 : 0));
            }
            return code;
        }
    }
}
