// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
//
// IronAdvisor and IronBenchmark: which graphics API, internal resolution and filter this machine plays smoothly with.
// The port runs its own game: one process per test, a time limit on each, and a test that crashes or hangs counts
// against that API and never reaches the launcher. What is recommended follows from what was measured here; the card's
// maker is never a reason.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading;

namespace IronLauncher
{
    // One test the port is asked to run.
    public sealed class BenchJob
    {
        public string Api, Scale = "1", Filter = "bilinear", Folder;
        public bool Paced;          // at the game's own speed, to see whether it is kept
        public bool Prepare;        // from the start of the game to the scene, which is saved to StateFile
        public string StateFile;    // the scene every other test goes on from: the same pictures for all
        public int Frames;
    }

    public enum Outcome { Ok, Crashed, TimedOut, Failed }

    public sealed class BenchResult
    {
        public BenchJob Job;
        public Outcome Outcome = Outcome.Failed;
        public string Detail = "";
        // Milliseconds per VBlank. At full speed: the time the machine needs; paced: the time between two of them.
        public double Mean, P95, P99, Worst, Gpu, CompileMs, PresentP99, LateShare, Margin;
        public double Others;       // share of the processor that other programs used meanwhile
        public int Frames, Shaders;
        public long MemoryMiB;
        public double Watts = -1;   // -1: no sensor that can be trusted
        public double Seconds;
    }

    public sealed class Recommendation
    {
        public string Api = "auto", Scale = "1", Filter = "bilinear";
        public bool NativeOutput = true;
        public bool Measured;       // false: from capabilities alone
        public bool Smooth;         // the measures leave the margin asked for
        public bool Disturbed;      // other programs were busy: the margin measured is less than the machine's
        public BenchResult Basis;
    }

    // What a port brings: how its game is started for a test, and how its measures are read.
    public interface IBenchTarget
    {
        ProcessStartInfo Command(BenchJob job);
        void Read(BenchJob job, BenchResult result);  // after a run that ended well
        double Budget { get; }                        // milliseconds per VBlank
    }

    public sealed class Advisor
    {
        // Margin: how many times heavier the measured scene could be and still keep the game's clock (MarginOf).
        public const double Enough = 1.25;
        // FSR only with this much to spare: its cost is the screen's size, and the filter is a taste, not a need.
        public const double Plenty = 1.6;
        public static readonly string[] Order = { "vulkan", "d3d12", "d3d11" };  // the renderer's own automatic order: a tie, not a preference
        static readonly string[] Scales = { "2", "1.5", "1.25" };                // tried from the top; above x2 is the player's choice

        readonly IBenchTarget target;
        readonly Machine machine;
        readonly string folder;
        readonly Stopwatch clock = new Stopwatch();
        public readonly List<BenchResult> Results = new List<BenchResult>();
        public Action<string, double> Progress = delegate { };  // a key of the port's words ("bench_prepare|vulkan"), 0..1
        public TimeSpan Limit = TimeSpan.FromSeconds(90);

        public Advisor(IBenchTarget target, Machine machine, string folder)
        {
            this.target = target;
            this.machine = machine;
            this.folder = folder;
        }

        public static bool Fits(BenchResult r, double budget)
        {
            return r != null && r.Outcome == Outcome.Ok && r.Margin >= Enough;
        }

        // From the times of a run at full speed, VBlank by VBlank: the time a VBlank has, over the slowest stretches of
        // it (all but the worst 1 %). A stretch, because the pictures wait in a queue that takes a slow one while the
        // others are quick: `queue` is how many it holds at the game's own speed.
        public static double MarginOf(IList<double> times, double budget, double gpu, int queue)
        {
            if (times.Count < queue) return 0;
            var means = Enumerable.Range(0, times.Count - queue + 1).Select(i => times.Skip(i).Take(queue).Average()).OrderBy(x => x).ToList();
            double slow = Math.Max(means[(int)((means.Count - 1) * 0.99)], gpu);
            return slow > 0 ? budget / slow : 0;
        }

        // The one with more margin; a difference under a tenth is noise, and then the renderer's own order decides.
        public static BenchResult Best(IEnumerable<BenchResult> all)
        {
            var ok = all.Where(r => r.Outcome == Outcome.Ok).ToList();
            if (ok.Count == 0) return null;
            double most = ok.Max(r => r.Margin);
            return ok.Where(r => r.Margin >= most * 0.9).OrderBy(r => Array.IndexOf(Order, r.Job.Api)).First();
        }

        // Without tests: what the machine says of itself, and the most careful picture.
        public static Recommendation FromCapabilities(Machine m)
        {
            return new Recommendation { Api = "auto", Scale = m.Apis.Any(a => a.Usable && !a.Software && !a.Integrated) ? "2" : "1" };
        }

        BenchResult Run(string word, double at, BenchJob job, int seconds, CancellationToken cancel)
        {
            Progress(word + "|" + job.Api + "|" + job.Scale, at);
            job.Folder = Path.Combine(folder, job.Api);
            var r = new BenchResult { Job = job };
            var time = Stopwatch.StartNew();
            double busy = ProcessBox.BusySeconds();
            using (var box = new ProcessBox())
            using (var p = Process.Start(target.Command(job)))
            {
                box.Add(p);
                while (!p.WaitForExit(50))
                    if (cancel.IsCancellationRequested || time.Elapsed.TotalSeconds > seconds)
                    {
                        try { p.Kill(); } catch (InvalidOperationException) { }
                        p.WaitForExit(5000);
                        cancel.ThrowIfCancellationRequested();
                        r.Outcome = Outcome.TimedOut;
                        r.Detail = seconds + " s";
                        break;
                    }
                r.Seconds = time.Elapsed.TotalSeconds;
                r.Others = Math.Max(0, ProcessBox.BusySeconds() - busy - box.UsedSeconds()) / (r.Seconds * Environment.ProcessorCount);
                if (r.Outcome != Outcome.TimedOut)
                {
                    // An access violation and its like are large negative codes; the game's own refusals are small.
                    r.Outcome = p.ExitCode == 0 ? Outcome.Ok : p.ExitCode < 0 ? Outcome.Crashed : Outcome.Failed;
                    r.Detail = p.ExitCode == 0 ? "" : "0x" + p.ExitCode.ToString("X8", CultureInfo.InvariantCulture);
                }
            }
            if (r.Outcome == Outcome.Ok)
                try { target.Read(job, r); }
                catch (Exception e) when (e is IOException || e is FormatException || e is ArgumentException || e is InvalidOperationException || e is KeyNotFoundException)
                {
                    r.Outcome = Outcome.Failed;
                    r.Detail = e.Message;
                }
            Results.Add(r);
            return r;
        }

        int Left(int most) { return Math.Max(3, Math.Min(most, (int)(Limit - clock.Elapsed).TotalSeconds)); }
        bool Time(double seconds) { return clock.Elapsed.TotalSeconds + seconds < Limit.TotalSeconds; }

        public Recommendation Run(CancellationToken cancel)
        {
            clock.Restart();
            Results.Clear();
            if (Directory.Exists(folder)) Directory.Delete(folder, true);
            Directory.CreateDirectory(folder);
            string state = Path.Combine(folder, "scene.state");
            var apis = Order.Where(o => machine.Apis.Any(a => a.Api == o && a.Usable && !a.Software)).ToList();

            // The scene, once, with the first API that gets there. One that does not is out.
            string reached = null;
            double way = 0;
            foreach (var api in apis.ToList())
            {
                var r = Run("bench_prepare", 0.02, new BenchJob { Api = api, Prepare = true, StateFile = state }, Left(65), cancel);
                way = r.Seconds;
                if (r.Outcome == Outcome.Ok && File.Exists(state)) { reached = api; break; }
                apis.Remove(api);
                if (!Time(10)) break;
            }
            if (reached == null) return FromCapabilities(machine);

            // Each API twice: with nothing compiled yet, then as it plays from the second day on.
            var hot = new List<BenchResult>();
            // A slow machine took long to get here: shorter tests, and no more APIs than the time left allows.
            int frames = way > 30 ? 240 : 420;
            double each = 8;
            for (int i = 0; i < apis.Count && (i == 0 || Time(each)); ++i)
            {
                double before = clock.Elapsed.TotalSeconds;
                double at = 0.25 + 0.35 * i / apis.Count;
                var cold = Run("bench_cold", at, new BenchJob { Api = apis[i], StateFile = state, Frames = 180 }, Left(20), cancel);
                if (cold.Outcome != Outcome.Ok) continue;  // out: not even once more
                hot.Add(Run("bench_hot", at + 0.05, new BenchJob { Api = apis[i], StateFile = state, Frames = frames }, Left(20), cancel));
                each = clock.Elapsed.TotalSeconds - before;
            }
            var best = Best(hot);
            if (best == null) return FromCapabilities(machine);
            var pick = best;

            // More resolution while the margin stays; the first that keeps it, from the top.
            if (Fits(best, target.Budget))
                for (int i = 0; i < Scales.Length && Time(8); ++i)
                {
                    var r = Run("bench_scale", 0.65 + 0.05 * i, new BenchJob { Api = best.Job.Api, Scale = Scales[i], StateFile = state, Frames = 300 }, Left(15), cancel);
                    if (r.Outcome != Outcome.Ok || !Fits(r, target.Budget)) continue;
                    pick = r;
                    break;
                }
            if (Fits(pick, target.Budget) && pick.Margin >= Plenty && Time(8))
            {
                var r = Run("bench_filter", 0.82, new BenchJob { Api = pick.Job.Api, Scale = pick.Job.Scale, Filter = "fsr", StateFile = state, Frames = 300 }, Left(15), cancel);
                if (r.Outcome == Outcome.Ok && r.Margin >= Plenty) pick = r;
            }
            // The last word: the game at its own speed with that choice. Late: one step down.
            if (Time(6))
            {
                var r = Run("bench_paced", 0.9, new BenchJob { Api = pick.Job.Api, Scale = pick.Job.Scale, Filter = pick.Job.Filter, StateFile = state, Frames = 240, Paced = true }, Left(15), cancel);
                if ((r.Outcome != Outcome.Ok || r.LateShare > 0.02) && pick != best) pick = best;
            }
            Progress("bench_done", 1);
            bool automatic = pick.Job.Api == machine.Apis.Where(a => a.Usable && !a.Software).Select(a => a.Api).OrderBy(a => Array.IndexOf(Order, a)).First();
            return new Recommendation
            {
                Api = automatic ? "auto" : pick.Job.Api, Scale = pick.Job.Scale, Filter = pick.Job.Filter,
                NativeOutput = machine.Height <= 1080 || Fits(pick, target.Budget), Measured = true, Smooth = Fits(pick, target.Budget), Disturbed = pick.Others > 0.08, Basis = pick,
            };
        }
    }

    // The test and the helpers it starts end together, whatever happens to the launcher.
    sealed class ProcessBox : IDisposable
    {
        [StructLayout(LayoutKind.Sequential)]
        struct Limits
        {
            public long ProcessTime, JobTime;
            public uint Flags;
            public UIntPtr MinSet, MaxSet;
            public uint Active;
            public UIntPtr Affinity;
            public uint Priority, Scheduling;
            public ulong R0, R1, R2, R3, R4, R5;
            public UIntPtr ProcessMemory, JobMemory, PeakProcess, PeakJob;
        }

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObjectW(IntPtr security, string name);
        [DllImport("kernel32.dll")] static extern bool SetInformationJobObject(IntPtr job, int kind, ref Limits limits, int size);
        [DllImport("kernel32.dll")] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
        [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
        [DllImport("kernel32.dll")] static extern uint SetErrorMode(uint mode);

        readonly IntPtr job = CreateJobObjectW(IntPtr.Zero, null);
        readonly uint mode = SetErrorMode(0x8003);  // inherited by the test: a crash there is an answer, not a dialog

        public ProcessBox()
        {
            var l = new Limits { Flags = 0x2000 };  // kill on close
            SetInformationJobObject(job, 9, ref l, Marshal.SizeOf(typeof(Limits)));
        }

        [DllImport("kernel32.dll")] static extern bool GetSystemTimes(out long idle, out long kernel, out long user);
        [DllImport("kernel32.dll")] static extern bool QueryInformationJobObject(IntPtr job, int kind, [Out] long[] info, int size, IntPtr length);

        // Processor time the whole system has used, all its threads together.
        public static double BusySeconds()
        {
            long idle, kernel, user;
            return GetSystemTimes(out idle, out kernel, out user) ? (kernel + user - idle) / 1e7 : 0;  // the kernel's time includes the idle one
        }

        // The same, of the test and its helpers.
        public double UsedSeconds()
        {
            var a = new long[6];  // user, kernel, and four more
            return QueryInformationJobObject(job, 1, a, 48, IntPtr.Zero) ? (a[0] + a[1]) / 1e7 : 0;
        }

        public void Add(Process p) { try { AssignProcessToJobObject(job, p.Handle); } catch (InvalidOperationException) { } }

        public void Dispose()
        {
            CloseHandle(job);
            SetErrorMode(mode);
        }
    }
}
