// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronBenchmark's tests with Tekken 5 itself: a fight of the player's own disc, the same frames for every graphics API,
// in a folder of its own. The player's settings, memory card and shader cache are not touched.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;
using IronLauncher;

namespace T5Launcher
{
    sealed class T5Bench : IBenchTarget
    {
        const int Scene = 2200;  // Time Attack, some three seconds into the first fight
        const int Queue = 12;    // pictures that may wait (kBurst, host/play/backlog.hpp)
        // Buttons from the start of the game to the fight, and through it (tests/scenarios/time_attack.txt).
        const string Presses =
            "700:start 900:left 960:cross 1100:start 1160:cross 1220:down 1236:down 1262:cross 1362:down 1378:left 1394:left 1420:cross 1470:cross 1530:start 1590:cross 1650:start 1710:cross " +
            "1770:start 1830:cross 1890:start 1950:cross 2010:right:30 2036:square 2069:triangle 2109:right+triangle 2137:cross 2172:down+circle 2214:square+triangle 2244:right:40 2281:cross+circle " +
            "2325:up+right:10 2357:circle 2396:down+cross 2423:left:20 2457:right+square 2498:triangle 2527:right:30 2563:square 2606:triangle 2637:right+triangle 2675:cross 2701:down+circle";

        readonly App app;
        public T5Bench(App app) { this.app = app; }

        public double Budget { get { return 1000.0 / 60; } }  // the strictest of the game's modes

        static string Data(BenchJob j) { return Path.Combine(j.Folder, "user"); }
        static string Measures(BenchJob j) { return Path.Combine(j.Folder, "measures"); }
        static string Profile(BenchJob j) { return Path.Combine(Data(j), "logs", "irongs-profile.jsonl"); }

        public string Caps()
        {
            var psi = new ProcessStartInfo(app.GameExe, "--caps") { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, StandardOutputEncoding = Encoding.UTF8 };
            using (var p = Process.Start(psi))
            {
                var text = p.StandardOutput.ReadToEndAsync();
                if (!p.WaitForExit(15000)) { p.Kill(); return ""; }
                return text.Result;
            }
        }

        public ProcessStartInfo Command(BenchJob j)
        {
            Directory.CreateDirectory(Path.GetDirectoryName(Profile(j)));
            Files.DeleteTree(Measures(j));
            File.Delete(Profile(j));
            var ini = new Ini(Path.Combine(Data(j), "tekken5.ini"));
            foreach (var kv in new Dictionary<string, string>
            {
                { "iso", app.Iso }, { "window", "borderless" }, { "output", "native" }, { "scale", j.Scale }, { "api", j.Api }, { "video", "525p" }, { "upscale", j.Filter }, { "language", "es" },
                { "memory_card", "0" }, { "profile", "1" }, { "present", "mailbox" }, { "fast_boot", "0" },
            }) ini.Set(kv.Key, kv.Value);
            ini.Save();
            string presses = Path.Combine(j.Folder, "presses.txt");
            File.WriteAllText(presses, Presses.Replace(' ', '\n') + "\n");
            var a = new StringBuilder("--user-dir \"" + Data(j) + "\" --mute --rtc 1104537600 --press-file \"" + presses + "\"");
            if (!j.Paced) a.Append(" --no-pace");
            if (j.Prepare) a.Append(" --save-state " + Scene + ":\"" + j.StateFile + "\" --quit-at " + (Scene + 5));
            else a.Append(" --load-state \"" + j.StateFile + "\" --diag \"" + Measures(j) + "\" --mark " + (Scene + 20) + " --quit-at " + (Scene + 20 + j.Frames));
            var psi = new ProcessStartInfo(app.GameExe, a.ToString()) { UseShellExecute = false, WorkingDirectory = Path.GetDirectoryName(app.GameExe) };
            psi.EnvironmentVariables["T5_NO_DIALOGS"] = "1";
            return psi;
        }

        static double Get(Dictionary<string, object> d, string series, string value)
        {
            object s;
            return d.TryGetValue(series, out s) && s is Dictionary<string, object> ? Convert.ToDouble(((Dictionary<string, object>)s)[value], CultureInfo.InvariantCulture) : -1;
        }

        static double Num(Dictionary<string, object> d, string key) { object v; return d.TryGetValue(key, out v) && v != null ? Convert.ToDouble(v, CultureInfo.InvariantCulture) : 0; }

        public void Read(BenchJob j, BenchResult r)
        {
            if (j.Prepare) return;
            var json = new JavaScriptSerializer { MaxJsonLength = 1 << 24 };
            var d = (Dictionary<string, object>)json.DeserializeObject(File.ReadAllText(Path.Combine(Measures(j), "summary.json")));
            r.Frames = (int)Num(d, "vblanks");
            if (r.Frames < j.Frames / 2) throw new FormatException(r.Frames + " VBlanks");
            r.Mean = Get(d, "vblank_interval_ms", "mean");
            r.P95 = Get(d, "vblank_interval_ms", "p95");
            r.P99 = Get(d, "vblank_interval_ms", "p99");
            r.Worst = Get(d, "vblank_interval_ms", "max");
            r.PresentP99 = Get(d, "present_interval_ms", "p99");
            r.LateShare = Num(d, "late_vblanks") / r.Frames;
            object sensor;
            if (d.TryGetValue("sensor_package_power", out sensor) && sensor is bool && (bool)sensor) r.Watts = Get(d, "package_power_w", "mean");
            var times = File.ReadLines(Path.Combine(Measures(j), "frames.csv")).Skip(1).Select(l => double.Parse(l.Split(',')[1], CultureInfo.InvariantCulture)).ToList();
            r.Margin = Advisor.MarginOf(times, Budget, 0, Queue);
            // IronProfile: one line a second of play.
            var lines = File.Exists(Profile(j)) ? File.ReadAllLines(Profile(j)).Where(l => l.StartsWith("{\"vblank\"", StringComparison.Ordinal)).Select(l => (Dictionary<string, object>)json.DeserializeObject(l)).ToList() : new List<Dictionary<string, object>>();
            if (lines.Count == 0) return;
            r.Gpu = lines.Average(l => Num(l, "gpu_ms"));
            r.Margin = Advisor.MarginOf(times, Budget, r.Gpu, Queue);
            r.Shaders = (int)lines.Sum(l => Num(l, "shaders_compiled"));
            r.CompileMs = lines.Sum(l => Num(l, "compile_ms"));
            r.MemoryMiB = (long)lines.Max(l => Num(l, "gpu_local_mib"));
        }

        // The shaders the tests compiled for the chosen API serve the player's own game.
        public void KeepShaders(string folder, string api)
        {
            string from = Path.Combine(folder, api, "user", "shaders"), to = Path.Combine(app.P.User, "shaders");
            if (!Directory.Exists(from)) return;
            foreach (var f in Directory.GetFiles(from, "*", SearchOption.AllDirectories))
            {
                string at = Path.Combine(to, f.Substring(from.Length + 1));
                if (File.Exists(at)) continue;
                Directory.CreateDirectory(Path.GetDirectoryName(at));
                File.Copy(f, at);
            }
        }
    }
}
