// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The launcher's parts without its window: IronAdvisor's decisions with a pretended game that is slow, hangs or dies;
// the settings file of old and new installs; the memory card's copies; the texts. Built and run by run_launcher_tests.py.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using IronLauncher;

namespace T5Launcher
{
    // A "game" whose tests take what the table says. ms(job): time of every VBlank; code: exit code; hang: never ends.
    sealed class Pretend : IBenchTarget
    {
        public Func<BenchJob, double> Ms = j => 5, Gpu = j => 1, Late = j => 0;
        public Func<BenchJob, int> Code = j => 0;
        public Func<BenchJob, bool> Hang = j => false;
        public double Budget { get { return 1000.0 / 60; } }

        public ProcessStartInfo Command(BenchJob j)
        {
            Directory.CreateDirectory(j.Folder);
            if (j.Prepare && Code(j) == 0 && !Hang(j)) File.WriteAllText(j.StateFile, "scene");
            string exe = System.Reflection.Assembly.GetExecutingAssembly().Location;
            return new ProcessStartInfo(exe, Hang(j) ? "--child hang" : "--child " + Code(j)) { UseShellExecute = false, CreateNoWindow = true };
        }

        public void Read(BenchJob j, BenchResult r)
        {
            if (j.Prepare) return;
            r.Frames = j.Frames;
            r.Mean = r.P95 = r.P99 = Ms(j);
            r.Gpu = Gpu(j);
            r.LateShare = Late(j);
            r.Margin = Advisor.MarginOf(Enumerable.Repeat(Ms(j), j.Frames).ToList(), Budget, r.Gpu, 12);
        }
    }

    static class LauncherTests
    {
        static int passed, failed;
        static string work;

        static void Check(bool ok, string what)
        {
            if (ok) ++passed; else { ++failed; Console.WriteLine("FAIL " + what); }
        }

        static Machine Pc(params string[] apis)
        {
            var m = new Machine { Height = 2160 };
            foreach (var a in apis) m.Apis.Add(new ApiInfo { Api = a, Usable = true, Adapter = "card" });
            return m;
        }

        static Recommendation Advise(Pretend p, Machine m, out List<BenchResult> results, double limit = 90)
        {
            var a = new Advisor(p, m, Path.Combine(work, "advisor")) { Limit = TimeSpan.FromSeconds(limit) };
            var r = a.Run(CancellationToken.None);
            results = a.Results;
            return r;
        }

        static void AdvisorCases()
        {
            List<BenchResult> all;
            var three = new[] { "vulkan", "d3d12", "d3d11" };
            var r = Advise(new Pretend(), Pc(three), out all);
            Check(r.Api == "auto" && r.Scale == "2" && r.Filter == "fsr" && r.Smooth && r.NativeOutput, "a fast PC: automatic, x2, FSR");
            r = Advise(new Pretend { Ms = j => j.Filter == "fsr" ? 11 : 9 }, Pc(three), out all);
            Check(r.Scale == "2" && r.Filter == "bilinear", "FSR without margin: bilinear");
            r = Advise(new Pretend { Ms = j => j.Api == "d3d11" ? 9 : 13 }, Pc(three), out all);
            Check(r.Api == "d3d11", "DirectX 11 clearly better: DirectX 11");
            r = Advise(new Pretend { Ms = j => j.Api == "d3d11" ? 9 : 9.5 }, Pc(three), out all);
            Check(r.Api == "auto", "a tie: the renderer's own order");
            r = Advise(new Pretend { Ms = j => j.Scale == "2" ? 16 : j.Scale == "1.5" ? 12 : 8 }, Pc(three), out all);
            Check(r.Scale == "1.5" && r.Filter == "bilinear", "x2 does not fit: x1.5");
            r = Advise(new Pretend { Ms = j => 21 }, Pc(three), out all);
            Check(r.Scale == "1" && r.Filter == "bilinear" && !r.Smooth && !r.NativeOutput && r.Measured, "a slow PC: x1, bilinear, 1080, and says so");
            r = Advise(new Pretend { Ms = j => 6, Gpu = j => j.Scale == "2" ? 15 : j.Scale == "1.5" ? 12 : 6 }, Pc(three), out all);
            Check(r.Scale == "1.5", "the graphics card's own time counts");
            r = Advise(new Pretend { Ms = j => 6, Late = j => j.Scale == "2" ? 0.2 : 0 }, Pc(three), out all);
            Check(r.Scale == "1", "late at the game's own speed: back to x1");
            r = Advise(new Pretend { Code = j => j.Api == "vulkan" ? unchecked((int)0xC0000005) : 0 }, Pc(three), out all);
            Check(r.Api == "d3d12" && all[0].Outcome == Outcome.Crashed && all[0].Detail == "0xC0000005", "Vulkan dies on the way: DirectX 12");
            r = Advise(new Pretend { Code = j => j.Api == "vulkan" && !j.Prepare ? unchecked((int)0xC0000005) : 0 }, Pc(three), out all);
            Check(r.Api == "d3d12", "Vulkan dies in its test: DirectX 12");
            r = Advise(new Pretend { Hang = j => j.Api == "vulkan" }, Pc(three), out all, 14);
            Check(all[0].Outcome == Outcome.TimedOut, "a hang ends with its time");
            r = Advise(new Pretend { Code = j => 3 }, Pc(three), out all);
            Check(!r.Measured && r.Api == "auto" && r.Scale == "2", "nothing works: from capabilities");
            r = Advise(new Pretend(), Pc("d3d11"), out all);
            Check(r.Api == "auto", "only DirectX 11: automatic is DirectX 11");
            r = Advise(new Pretend(), Pc(), out all);
            Check(!r.Measured && r.Scale == "1", "no usable card: x1");
            var cancel = new CancellationTokenSource();
            cancel.CancelAfter(300);
            try { new Advisor(new Pretend { Hang = j => true }, Pc(three), Path.Combine(work, "advisor")).Run(cancel.Token); Check(false, "cancel"); }
            catch (OperationCanceledException) { Check(true, "cancel"); }
            Thread.Sleep(200);
            Check(Process.GetProcessesByName(Process.GetCurrentProcess().ProcessName).Length == 1, "no test is left running");
            // Slow VBlanks between quick ones wait in the queue; a slow stretch does not.
            var saw = Enumerable.Range(0, 400).Select(i => i % 2 == 0 ? 20.0 : 4.0).ToList();
            Check(Math.Abs(Advisor.MarginOf(saw, 16.667, 1, 12) - 16.667 / 12) < 0.01, "margin of a saw");
            for (int i = 200; i < 230; ++i) saw[i] = 20;
            Check(Advisor.MarginOf(saw, 16.667, 1, 12) < 0.9, "margin of a slow stretch");
        }

        static Paths Install(string name, string ini)
        {
            var p = new Paths(Path.Combine(work, name));
            Directory.CreateDirectory(p.User);
            if (ini != null) File.WriteAllText(p.GameIni, ini);
            return p;
        }

        static void SettingsCases()
        {
            var p = Install("new", null);
            var g = new GameSettings(p);
            Check(g["upscale"] == "bilinear" && g["scale"] == "2" && g["api"] == "auto", "a new install: bilinear");
            GameSettings.Open(p).Save();
            Check(File.ReadAllText(p.GameIni).Contains("upscale = bilinear"), "a new file says bilinear");
            // v0.1.0: written by its launcher alone, or by the game with all its settings.
            p = Install("old1", "iso = C:\\x.iso\nlanguage = es\n");
            Check(new GameSettings(p)["upscale"] == "fsr", "v0.1.0 without the line keeps FSR");
            var o = GameSettings.Open(p);
            o.Set("iso", "D:\\y.iso");
            o.Save();
            Check(new GameSettings(p)["upscale"] == "fsr", "and still after the disc changes");
            p = Install("old2", "iso = C:\\x.iso\nupscale = lanczos\nscale = 1.5\nkey.p1.cross = 27\n");
            g = new GameSettings(p);
            Check(g["upscale"] == "lanczos" && g["scale"] == "1.5", "v0.1.0 keeps its own");
            g["api"] = "d3d12";
            string text = File.ReadAllText(p.GameIni);
            Check(text.Contains("key.p1.cross = 27") && text.Contains("api = d3d12") && text.Contains("upscale = lanczos"), "a change touches only its line");
        }

        static void CardCases()
        {
            var p = Install("card", null);
            var c = new CardCopies(p);
            Check(!CardCopies.Whole(c.Card) && c.All().Count == 0, "no card, no copies");
            var card = new byte[8650752];
            Encoding.ASCII.GetBytes("Sony PS2 Memory Card Format ").CopyTo(card, 0);
            File.WriteAllBytes(c.Card, card);
            if (!CardCopies.Whole(c.Card)) { Check(false, "a whole card"); return; }
            c.Make();
            Check(c.All().Count == 1, "a copy");
            string n = c.All()[0].Name;
            c.Restore(n);
            Check(c.PendingName == n && File.ReadAllBytes(c.Card).Length == card.Length, "the restore waits for the game");
            c.CancelRestore();
            Check(string.IsNullOrEmpty(c.PendingName), "and can be cancelled");
        }

        static void TextCases()
        {
            foreach (var k in Lang.Keys)
            {
                var row = Lang.Row(k);
                Check(row.Length == 5 && row.All(x => !string.IsNullOrWhiteSpace(x)), "text " + k);
                for (int i = 0; i < 4; ++i)
                    Check(row.All(x => x.Contains("{" + i + "}") == row[0].Contains("{" + i + "}")), "places of " + k);
            }
            // Every text the pages take from the game's menu is there.
            var source = File.ReadAllText(Environment.GetEnvironmentVariable("T5_UI"));
            Lang.Set("en");
            var same = new[] { "Vulkan", "DirectX 12", "DirectX 11", "FSR 1", "Lanczos", "PAL 50 Hz (original)", "PAL 60 Hz", "4:3 (original)", "16:9", "1280 x 720", "1600 x 900", "1920 x 1080", "SSE2", "SSE4.1", "AVX2", "preview" };  // in any language
            foreach (System.Text.RegularExpressions.Match m in System.Text.RegularExpressions.Regex.Matches(source, "Lang\\.M\\(\"([^\"]+)\"\\)|\\{ \"[^\"]+\", \"([^\"]+)\" \\}|(?:Choice|Flag|Cheat)\\(p, \"[^\"]+\", \"([^\"]+)\"(?:, [A-Z][a-z]+)?, \"([^\"]+)\""))
                for (int i = 1; i <= 4; ++i)
                    if (m.Groups[i].Success) Check(same.Contains(m.Groups[i].Value) || Lang.HasMenu(m.Groups[i].Value), "menu text: " + m.Groups[i].Value);
        }

        [STAThread]
        static int Main(string[] args)
        {
            if (args.Length > 1 && args[0] == "--child")
            {
                if (args[1] == "hang") Thread.Sleep(60000);
                return args[1] == "hang" ? 0 : int.Parse(args[1]);
            }
            work = Path.GetFullPath(args[0]);
            if (Directory.Exists(work)) Directory.Delete(work, true);
            Directory.CreateDirectory(work);
            AdvisorCases();
            SettingsCases();
            CardCases();
            TextCases();
            Console.WriteLine(passed + " passed, " + failed + " failed");
            return failed == 0 ? 0 : 1;
        }
    }
}
