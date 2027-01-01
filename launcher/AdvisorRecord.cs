// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What IronAdvisor measured on this PC and what it recommends, kept in user/ironadvisor.json. It says nothing of the
// player: processor, graphics card, driver and measures.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;
using IronLauncher;

namespace T5Launcher
{
    sealed class AdvisorRecord
    {
        public Recommendation Choice;
        public Machine Machine;
        public List<BenchResult> Results = new List<BenchResult>();
        public string When = "", Fingerprint = "";
        public bool Applied;
        public double Seconds;

        static string FileOf(Paths p) { return Path.Combine(p.Game, "ironadvisor.json"); }

        public static AdvisorRecord Measure(App app, CancellationToken cancel, Action<string, double> report)
        {
            var target = new T5Bench(app);
            var time = System.Diagnostics.Stopwatch.StartNew();
            var machine = Machine.Read(target.Caps());
            string folder = Path.Combine(app.P.Work, "advisor");
            var a = new Advisor(target, machine, folder);
            a.Progress = (word, f) =>
            {
                var w = word.Split('|');
                report(w.Length < 3 ? Lang.T(w[0]) : Lang.T(w[0], ApiName(w[1]), w[2]), f);
            };
            try
            {
                var r = new AdvisorRecord { Choice = a.Run(cancel), Machine = machine, Results = a.Results, Fingerprint = machine.Fingerprint, When = DateTime.Now.ToString("yyyy-MM-dd HH:mm", CultureInfo.InvariantCulture) };
                r.Seconds = time.Elapsed.TotalSeconds;
                foreach (var x in a.Results)
                    Log.Write("advisor: " + x.Job.Api + " x" + x.Job.Scale + " " + x.Job.Filter + (x.Job.Prepare ? " prepare" : x.Job.Paced ? " paced" : "") + ": " + x.Outcome + (x.Detail == "" ? "" : " " + x.Detail)
                        + string.Format(CultureInfo.InvariantCulture, ", {0:0.0} s, {1} VBlanks, mean {2:0.00} p95 {3:0.00} p99 {4:0.00} worst {5:0.00} gpu {6:0.00} ms, {7} shaders {8:0} ms, late {9:0.0} %, margin {12:0.00}, others {13:0} %, present p99 {10:0.00} ms, {11} MiB",
                        x.Seconds, x.Frames, x.Mean, x.P95, x.P99, x.Worst, x.Gpu, x.Shaders, x.CompileMs, x.LateShare * 100, x.PresentP99, x.MemoryMiB, x.Margin, x.Others * 100));
                Log.Write(string.Format(CultureInfo.InvariantCulture, "advisor: recommends {0} x{1} {2}, {3} output, measured {4}, smooth {5}, {6:0} s", r.Choice.Api, r.Choice.Scale, r.Choice.Filter, r.Choice.NativeOutput ? "native" : "1080", r.Choice.Measured, r.Choice.Smooth, r.Seconds));
                if (r.Choice.Basis != null) target.KeepShaders(folder, r.Choice.Basis.Job.Api);
                r.Save(app.P);
                return r;
            }
            finally
            {
                // The saved scene is the running game's memory: it does not stay on the disk.
                try { Files.DeleteTree(folder); } catch (IOException) { } catch (UnauthorizedAccessException) { }
            }
        }

        public static string ApiName(string api) { return api == "vulkan" ? "Vulkan" : api == "d3d12" ? "DirectX 12" : api == "d3d11" ? "DirectX 11" : Lang.M("Automática"); }
        static string N(double v, string format = "0.0") { return v.ToString(format, CultureInfo.GetCultureInfo(Lang.Code)); }

        public string Text()
        {
            var c = Choice;
            string s = Lang.M("Tecnología gráfica") + ": " + ApiName(c.Api) + (c.Api == "auto" && c.Basis != null ? " (" + ApiName(c.Basis.Job.Api) + ")" : "") + "\n" + Lang.M("Resolución interna") + ": x" + N(double.Parse(c.Scale, CultureInfo.InvariantCulture), "0.##")
                + "\n" + Lang.M("Resolución de salida") + ": " + (c.NativeOutput ? Lang.M("La de la pantalla") : "1920 x 1080") + "\n" + Lang.M("Escalado a la pantalla") + ": " + (c.Filter == "fsr" ? "FSR 1" : Lang.M("Bilineal")) + "\n\n";
            return s + (!c.Measured ? Lang.T("adv_unmeasured") : Lang.T("adv_measured", N(Math.Max(0, c.Basis.Margin * 100 - 100), "0")) + (c.Smooth ? "" : "\n" + Lang.T("adv_tight")) + (c.Disturbed ? "\n" + Lang.T("adv_disturbed") : ""));
        }

        public List<string> MachineLines
        {
            get
            {
                var l = new List<string> { Machine.Cpu + "  ·  " + Lang.T("adv_cores", Machine.Cores, Machine.Threads, Machine.Simd) + "  ·  " + N(Machine.Memory / 1073741824.0, "0") + " GB RAM  ·  " + Machine.Width + " x " + Machine.Height + ", " + Machine.Refresh + " Hz" };
                foreach (var a in Machine.Apis)
                    l.Add(ApiName(a.Api) + ": " + (!a.Usable ? Lang.T("adv_unusable", a.Problem) : a.Adapter + " (" + a.Driver + "), " + N(a.LocalMemory / 1073741824.0) + " GB, " + Lang.T(a.OrderedPixels ? "adv_ordered" : "adv_not_ordered")));
                return l;
            }
        }

        public List<string> ResultLines
        {
            get
            {
                return Results.Where(r => !r.Job.Prepare || r.Outcome != Outcome.Ok).Select(r =>
                {
                    string head = ApiName(r.Job.Api) + "  ·  x" + N(double.Parse(r.Job.Scale, CultureInfo.InvariantCulture), "0.##") + "  ·  " + (r.Job.Filter == "fsr" ? "FSR 1" : Lang.M("Bilineal")) + ":  ";
                    if (r.Outcome == Outcome.Crashed) return head + Lang.T("adv_crashed", r.Detail);
                    if (r.Outcome == Outcome.TimedOut) return head + Lang.T("adv_timeout");
                    if (r.Outcome == Outcome.Failed) return head + Lang.T("adv_failed", r.Detail);
                    if (r.Job.Paced) return head + Lang.T("adv_late", N(r.LateShare * 100));
                    return head + Lang.T("adv_line", N(r.P95), N(r.P99), N(r.Gpu), N(r.Margin, "0.00")) + (r.Shaders > 0 ? "  ·  " + Lang.T("adv_compiled", r.Shaders, N(r.CompileMs, "0")) : "") + (r.Watts > 0 ? "  ·  CPU " + N(r.Watts) + " W" : "");
                }).ToList();
            }
        }

        public void Apply(Paths p)
        {
            var set = new GameSettings(p);
            set["api"] = Choice.Api;
            set["scale"] = Choice.Scale;
            set["upscale"] = Choice.Filter;
            set["output"] = Choice.NativeOutput ? "native" : "1080";
            Applied = true;
            Save(p);
        }

        // The records are plain fields: the serializer writes and reads them as they are.
        public void Save(Paths p)
        {
            Directory.CreateDirectory(p.Game);
            foreach (var r in Results.Concat(Choice.Basis == null ? new BenchResult[0] : new[] { Choice.Basis })) r.Job.Folder = r.Job.StateFile = null;  // paths of this PC
            Files.WriteAtomic(FileOf(p), Encoding.UTF8.GetBytes(new JavaScriptSerializer().Serialize(this)));
        }

        public static AdvisorRecord Load(Paths p)
        {
            try
            {
                if (!File.Exists(FileOf(p))) return null;
                var r = new JavaScriptSerializer().Deserialize<AdvisorRecord>(File.ReadAllText(FileOf(p)));
                return r != null && r.Choice != null && r.Machine != null && (r.Choice.Basis != null || !r.Choice.Measured) ? r : null;
            }
            catch (Exception e) when (e is IOException || e is ArgumentException || e is InvalidOperationException || e is UnauthorizedAccessException)
            {
                Log.Write("ironadvisor.json: " + e.Message);
                return null;
            }
        }
    }
}
