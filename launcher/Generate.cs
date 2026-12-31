// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The game is never downloaded: tekken5.exe is built on the player's PC from the player's own disc, with the tools and
// sources of the installed version. Every step runs a verified program of app/<version>/ or the player's compiler.
// work/ keeps what does not change between versions (the disc's program, the translated code, the compiler's
// objects), so an update that changes only the launcher or the host recompiles little.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace T5Launcher
{
    class GenerationException : Exception
    {
        public GenerationException(string message) : base(message) { }
    }

    // The disc image itself is the problem (missing, unreadable, another game or another dump): the player picks again.
    sealed class WrongDiscException : GenerationException
    {
        public WrongDiscException(string message) : base(message) { }
    }

    sealed class Generator
    {
        readonly Paths paths;
        readonly string version, versionDir;
        readonly FileList files;
        public Action<string, double> Progress = delegate { };
        public string LogFile;
        public bool Consent, Reuse = true;  // Microsoft's licence accepted; tools already on this PC may be used
        public string ToolchainBase;        // tests: a folder URL the tools are downloaded from instead
        public Toolchain Tools;             // after Run: the tools it used
        public const long BuildSpace = 700L << 20;  // the generation cache and the program, beside the tools
        ToolchainSetup setup;
        Process running;
        readonly object gate = new object();

        public Generator(Paths p, string version, string versionDir, FileList files)
        {
            paths = p;
            this.version = version;
            this.versionDir = versionDir;
            this.files = files;
            LogFile = Path.Combine(p.Logs, "generacion-" + DateTime.Now.ToString("yyyyMMdd-HHmmss", CultureInfo.InvariantCulture) + ".log");
        }

        void Write(string text)
        {
            Directory.CreateDirectory(Path.GetDirectoryName(LogFile));
            File.AppendAllText(LogFile, text + Environment.NewLine, Encoding.UTF8);
        }

        // A program of this version, run only when it is the file files.json signed.
        string Tool(string name)
        {
            string rel = "app/" + version + "/tools/" + name;
            var e = files.Find(rel);
            string at = Path.Combine(versionDir, "tools", name);
            if (e == null || !File.Exists(at) || Files.Sha256(at) != e.Sha256) throw new GenerationException(Lang.T("not_verified", name));
            return at;
        }

        static string Quote(string a)
        {
            if (a.Length > 0 && a.IndexOfAny(new[] { ' ', '\t', '"' }) < 0) return a;
            return "\"" + a.Replace("\"", "\\\"") + "\"";
        }

        void Exec(string exe, IEnumerable<string> args, Dictionary<string, string> env, CancellationToken cancel, Action<string> line = null)
        {
            string a = string.Join(" ", args.Select(Quote));
            Write("> " + Quote(exe) + " " + a);
            var psi = new ProcessStartInfo(exe, a)
            {
                UseShellExecute = false, RedirectStandardOutput = true, RedirectStandardError = true, CreateNoWindow = true,
                StandardOutputEncoding = Encoding.UTF8, StandardErrorEncoding = Encoding.UTF8, WorkingDirectory = paths.Work,
            };
            if (env != null)
            {
                psi.EnvironmentVariables.Clear();
                foreach (var kv in env) psi.EnvironmentVariables[kv.Key] = kv.Value;
            }
            psi.EnvironmentVariables["T5_NO_DIALOGS"] = "1";
            using (var p = new Process { StartInfo = psi })
            {
                DataReceivedEventHandler h = (s, e) =>
                {
                    if (e.Data == null) return;
                    lock (gate) Write(e.Data);
                    if (line != null) line(e.Data);
                };
                p.OutputDataReceived += h;
                p.ErrorDataReceived += h;
                p.Start();
                lock (gate) running = p;
                p.BeginOutputReadLine();
                p.BeginErrorReadLine();
                while (!p.WaitForExit(250))
                    if (cancel.IsCancellationRequested)
                    {
                        try { p.Kill(); } catch (InvalidOperationException) { }
                        throw new OperationCanceledException();
                    }
                p.WaitForExit();
                lock (gate) running = null;
                if (p.ExitCode != 0) throw new GenerationException(Path.GetFileName(exe) + " exit code " + p.ExitCode);
            }
        }

        // Copies what differs and removes what is gone: unchanged files keep their time, so Ninja leaves their objects.
        static void Mirror(string from, string to, Func<string, bool> keep = null)
        {
            Directory.CreateDirectory(to);
            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (var f in Directory.GetFiles(from, "*", SearchOption.AllDirectories))
            {
                string rel = f.Substring(from.Length).TrimStart('\\', '/');
                seen.Add(rel);
                string dst = Path.Combine(to, rel);
                var fi = new FileInfo(f);
                var di = new FileInfo(dst);
                if (di.Exists && di.Length == fi.Length && Files.Sha256(f) == Files.Sha256(dst)) continue;
                Directory.CreateDirectory(Path.GetDirectoryName(dst));
                File.Copy(f, dst, true);
            }
            foreach (var f in Directory.GetFiles(to, "*", SearchOption.AllDirectories))
            {
                string rel = f.Substring(to.Length).TrimStart('\\', '/');
                if (!seen.Contains(rel) && (keep == null || !keep(rel))) File.Delete(f);
            }
        }

        // SHA-256 of every file of a folder, as lines "<sha256>  <path>", sorted: data/generated.sha256 of the kit.
        static string TreeList(string dir)
        {
            var lines = Directory.GetFiles(dir, "*", SearchOption.AllDirectories)
                .Select(f => Files.Sha256(f) + "  " + f.Substring(dir.Length).TrimStart('\\', '/').Replace('\\', '/'))
                .OrderBy(l => l.Substring(66), StringComparer.Ordinal);
            return string.Join("\n", lines) + "\n";
        }

        // The whole image, with the SHA-256 of Windows: the reference dump of its edition (Edition.cs).
        string DiscSha256(string iso, CancellationToken cancel)
        {
            using (var f = new FileStream(iso, FileMode.Open, FileAccess.Read, FileShare.Read, 1 << 20, FileOptions.SequentialScan))
            using (var h = System.Security.Cryptography.SHA256.Create())
            {
                var buf = new byte[4 << 20];
                long done = 0, total = f.Length;
                int n;
                while ((n = f.Read(buf, 0, buf.Length)) > 0)
                {
                    cancel.ThrowIfCancellationRequested();
                    h.TransformBlock(buf, 0, n, null, 0);
                    done += n;
                    if ((done & ((64L << 20) - 1)) < n) Progress(Lang.T("gen_disc") + " " + (done * 100 / total) + " %", 0.03 + 0.05 * done / total);
                }
                h.TransformFinalBlock(buf, 0, 0);
                return Files.Hex(h.Hash);
            }
        }

        public static bool DiscVerified(Paths p, string iso)
        {
            var fi = new FileInfo(iso);
            if (!fi.Exists) return false;
            var ini = new Ini(Path.Combine(p.Work, p.Edition.DiscRecord));
            return ini.Get("iso") == fi.FullName && ini.Get("size") == fi.Length.ToString(CultureInfo.InvariantCulture)
                && ini.Get("time") == fi.LastWriteTimeUtc.Ticks.ToString(CultureInfo.InvariantCulture) && ini.Get("verified") == "1";
        }

        // The player's image is the reference dump of the edition in use: t5disc reads its volume, then the SHA-256 of the
        // whole image. Remembered for that file (path, size, time) in work/, one record for each edition.
        public void VerifyDisc(string iso, Dictionary<string, string> env, CancellationToken cancel)
        {
            string t5disc = Tool("t5disc.exe");
            Directory.CreateDirectory(paths.Work);
            if (string.IsNullOrEmpty(iso)) throw new WrongDiscException(Lang.T("disc_none"));
            if (!File.Exists(iso)) throw new WrongDiscException(Lang.T("disc_missing", iso));
            var fi = new FileInfo(iso);
            if (!DiscVerified(paths, iso))
            {
                Progress(Lang.T("gen_disc"), 0.03);
                try
                {
                    Exec(t5disc, new[] { "verify", fi.FullName }, env, cancel);
                }
                catch (GenerationException)
                {
                    throw new WrongDiscException(Lang.T("disc_bad"));
                }
                string whole = DiscSha256(fi.FullName, cancel);
                Write("disc sha256 " + whole);
                if (whole != paths.Edition.Sha256) throw new WrongDiscException(Lang.T("disc_bad"));
                var ini = new Ini(Path.Combine(paths.Work, paths.Edition.DiscRecord));
                ini.Set("iso", fi.FullName);
                ini.Set("size", fi.Length.ToString(CultureInfo.InvariantCulture));
                ini.Set("time", fi.LastWriteTimeUtc.Ticks.ToString(CultureInfo.InvariantCulture));
                ini.Set("verified", "1");
                ini.Save();
            }
        }

        // Builds app/<version>/tekken5.exe (target: the version folder, or its staging folder during an update).
        public void Run(string iso, string target, CancellationToken cancel)
        {
            Write("Tekken 5 Native Recomp " + version + ": local generation into " + target);
            Progress(Lang.T("gen_tools"), 0.01);
            string t5disc = Tool("t5disc.exe"), eerecomp = Tool("eerecomp.exe"), vurecomp = Tool("vurecomp.exe");
            string kit = Path.Combine(versionDir, "kit");
            var tc = Tools = PrepareTools(cancel);
            foreach (var kv in tc.Origin) Write("tool " + kv.Key + ": " + kv.Value);
            Write("clang " + tc.ClangVersion + " (" + tc.LlvmBin + "), CMake " + tc.CMake + ", Ninja " + tc.Ninja + ", C++ libraries " + tc.VcRoot + ", Windows SDK " + tc.SdkRoot);
            var env = tc.Environment();
            Directory.CreateDirectory(paths.Work);

            VerifyDisc(iso, env, cancel);
            var fi = new FileInfo(iso);

            Progress(Lang.T("gen_extract"), 0.08);
            string fresh = Path.Combine(paths.Work, "fresh");
            Files.DeleteTree(fresh);
            Exec(t5disc, new[] { "extract", fi.FullName, Path.Combine(fresh, "image") }, env, cancel);
            Exec(t5disc, new[] { "vu", fi.FullName, Path.Combine(kit, "data", "vu1_recipe.txt"), Path.Combine(fresh, "vurec") }, env, cancel);

            Progress(Lang.T("gen_translate"), 0.12);
            Exec(eerecomp, new[] { Path.Combine(fresh, "image", "main_image.elf"), "--entries", Path.Combine(kit, "data", "mode_entries.txt") }
                .Concat(new[] { "TK5DATA4.BIN", "T1.BIN", "T2.BIN", "T3.BIN", "DW.BIN" }.SelectMany(p => new[] { "--program", Path.Combine(fresh, "image", "programs", p) }))
                .Concat(new[] { "--out", Path.Combine(fresh, "gen", "ee") }).ToArray(), env, cancel);
            Exec(vurecomp, new[] { Path.Combine(fresh, "vurec"), Path.Combine(fresh, "gen", "vu1") }, env, cancel);

            Progress(Lang.T("gen_check"), 0.15);
            string expected = File.ReadAllText(Path.Combine(kit, "data", "generated.sha256")).Replace("\r\n", "\n");
            string got = TreeList(Path.Combine(fresh, "gen"));
            if (got != expected)
            {
                Write("translated code differs from data/generated.sha256:\n" + got);
                throw new GenerationException(Lang.T("err_hash", "generated code"));
            }
            Mirror(Path.Combine(fresh, "gen"), Path.Combine(paths.Work, "gen"));
            Mirror(kit, Path.Combine(paths.Work, "src"));
            Files.DeleteTree(fresh);

            string build = Path.Combine(paths.Work, "build");
            string gen = Path.Combine(paths.Work, "gen"), src = Path.Combine(paths.Work, "src");
            string toolchainFile = Path.Combine(paths.Work, "toolchain.cmake"), toolchainText = tc.CMakeToolchain();
            if (!File.Exists(toolchainFile) || File.ReadAllText(toolchainFile) != toolchainText) File.WriteAllText(toolchainFile, toolchainText);
            var config = new[]
            {
                "-S", Path.Combine(src, "host"), "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                "-DCMAKE_TOOLCHAIN_FILE=" + toolchainFile.Replace('\\', '/'),
                "-DCMAKE_MAKE_PROGRAM=" + tc.Ninja.Replace('\\', '/'),
                "-DPS2_GENERATED=" + Path.Combine(gen, "ee").Replace('\\', '/'), "-DT5_VU1_GENERATED=" + Path.Combine(gen, "vu1").Replace('\\', '/'),
                "-DT5_IRONGS_PREBUILT=" + Path.Combine(src, "sdk", "irongs").Replace('\\', '/'),
                "-DT5_PATH_MAP=" + paths.Work.Replace('\\', '/'),
            };
            string stamp = Path.Combine(build, "t5-configure.txt"), wanted = string.Join("\n", config) + "\n" + toolchainText;
            if (!File.Exists(Path.Combine(build, "build.ninja")) || !File.Exists(stamp) || File.ReadAllText(stamp) != wanted)
            {
                Files.DeleteTree(build);
                Progress(Lang.T("gen_compile", "CMake"), 0.18);
                Exec(tc.CMake, config, env, cancel);
                File.WriteAllText(stamp, wanted);
            }
            Progress(Lang.T("gen_compile", "0 %"), 0.2);
            var step = new Regex(@"^\[(\d+)/(\d+)\]");
            Exec(tc.CMake, new[] { "--build", build, "--target", "tekken5" }, env, cancel, l =>
            {
                var m = step.Match(l);
                if (!m.Success) return;
                double f = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture) / Math.Max(1, double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture));
                Progress(Lang.T("gen_compile", ((int)(f * 100)).ToString(CultureInfo.InvariantCulture) + " %"), 0.2 + 0.78 * f);
            });

            string exe = Path.Combine(build, "tekken5.exe");
            string to = Path.Combine(target, "tekken5.exe");
            File.Copy(exe, to + ".tmp", true);
            if (File.Exists(to)) File.Delete(to);
            File.Move(to + ".tmp", to);
            // Microsoft's C++ runtime next to the game, the version it was built with: a new Windows may not have it.
            foreach (var dll in tc.Dlls) File.Copy(Path.Combine(tc.RedistDir, dll), Path.Combine(target, dll), true);
            var record = new Ini(Path.Combine(target, "generated.ini"));
            record.Set("version", version);
            record.Set("sha256", Files.Sha256(to));
            record.Set("clang", tc.ClangVersion);
            record.Set("runtime", string.Join(" ", tc.Dlls));
            record.Set("inputs", Inputs(files, version));
            record.Set("generated_code", Files.Sha256(Encoding.UTF8.GetBytes(expected)));
            record.Set("date", DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ssZ", CultureInfo.InvariantCulture));
            record.Save();
            Write("done: " + to + " sha256 " + record.Get("sha256"));
            Progress(Lang.T("gen_ready", version), 1);
        }

        public void Cancel()
        {
            lock (gate)
                if (running != null) try { running.Kill(); } catch (InvalidOperationException) { }
            var s = setup;
            if (s != null) s.Cancel();
        }

        // The pinned tools of this version's kit, signed with it like every other file.
        public static ToolchainSpec Spec(FileList files, string version, string versionDir)
        {
            string rel = "app/" + version + "/kit/data/toolchain.json", at = Path.Combine(versionDir, "kit", "data", "toolchain.json");
            var e = files.Find(rel);
            if (e == null || !File.Exists(at) || Files.Sha256(at) != e.Sha256) throw new GenerationException(Lang.T("not_verified", "toolchain.json"));
            return ToolchainSpec.Load(at);
        }

        public ToolchainSetup Setup()
        {
            return new ToolchainSetup(paths, Spec(files, version, versionDir), Reuse, ToolchainBase) { Log = l => { lock (gate) Write(l); } };
        }

        // Missing tools take the first 40 % of the bar; the rest of the generation the remaining 60 %.
        Toolchain PrepareTools(CancellationToken cancel)
        {
            setup = Setup();
            var t = new Toolchain();
            var need = setup.Plan(t);
            if (need.Count == 0) return setup.Prepare(t, need, Consent, BuildSpace, cancel);
            Write("missing tools: " + string.Join(", ", need.Select(n => n.Component.Id + " (" + n.Remaining + " bytes to download)")));
            var outer = Progress;
            setup.Progress = (text, f) => outer(text, f < 0 ? f : 0.01 + 0.39 * f);
            var ready = setup.Prepare(t, need, Consent, BuildSpace, cancel);
            Progress = (text, f) => outer(text, f < 0 ? f : 0.4 + 0.6 * f);
            return ready;
        }

        // What the game is made from: the signed kit and tools of a version. Two versions with the same inputs give
        // the same game, so an update that changes only the launcher needs no new generation.
        public static string Inputs(FileList files, string version)
        {
            string prefix = "app/" + version + "/";
            var lines = files.Files.Where(f => f.Path.StartsWith(prefix + "kit/", StringComparison.Ordinal) || f.Path.StartsWith(prefix + "tools/", StringComparison.Ordinal))
                .Select(f => f.Sha256 + "  " + f.Path.Substring(prefix.Length)).OrderBy(l => l.Substring(66), StringComparer.Ordinal);
            return Files.Sha256(Encoding.UTF8.GetBytes(string.Join("\n", lines) + "\n"));
        }
    }
}
