// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
//
// A diagnostic report to attach to a bug report: versions, the PC (processor, memory, free space), the state of the
// install and of the build tools, and the end of the latest logs. Personal data stays out of it: the user name,
// the profile folder, the computer name and the disc image's name are replaced, and no save or setting value
// beyond the launcher's own choices is included.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

namespace T5Launcher
{
    static class Diagnostics
    {
        [StructLayout(LayoutKind.Sequential)]
        struct MemoryStatus
        {
            public uint Length, Load;
            public ulong TotalPhys, AvailPhys, TotalPageFile, AvailPageFile, TotalVirtual, AvailVirtual, AvailExtendedVirtual;
        }

        [DllImport("kernel32.dll")]
        static extern bool GlobalMemoryStatusEx(ref MemoryStatus m);

        [DllImport("kernel32.dll")]
        static extern bool IsProcessorFeaturePresent(int feature);

        // Every piece of text that could name the player or their PC, longest first.
        sealed class Scrubber
        {
            readonly List<KeyValuePair<string, string>> map = new List<KeyValuePair<string, string>>();

            public Scrubber(App app)
            {
                Add(app.Iso, "<disc image>");
                if (!string.IsNullOrEmpty(app.Iso)) Add(Path.GetFileName(app.Iso), "<disc image>");
                Add(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "%USERPROFILE%");
                Add(Environment.GetEnvironmentVariable("USERPROFILE"), "%USERPROFILE%");
                Add(Environment.UserName, "<user>");
                Add(Environment.MachineName, "<computer>");
                map.Sort((a, b) => b.Key.Length.CompareTo(a.Key.Length));
            }

            void Add(string from, string to)
            {
                if (string.IsNullOrEmpty(from) || from.Length < 2) return;
                map.Add(new KeyValuePair<string, string>(from, to));
                if (from.Contains("\\")) map.Add(new KeyValuePair<string, string>(from.Replace('\\', '/'), to));
            }

            public string Clean(string s)
            {
                if (s == null) return "";
                foreach (var kv in map)
                    s = Regex.Replace(s, Regex.Escape(kv.Key), kv.Value.Replace("$", "$$"), RegexOptions.IgnoreCase);
                // E-mail addresses that a path or a message may carry.
                return Regex.Replace(s, @"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}", "<e-mail>");
            }
        }

        static IEnumerable<string> Tail(string file, int lines)
        {
            try
            {
                using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                using (var r = new StreamReader(f, Encoding.UTF8))
                {
                    var q = new Queue<string>();
                    string l;
                    while ((l = r.ReadLine()) != null)
                    {
                        q.Enqueue(l);
                        if (q.Count > lines) q.Dequeue();
                    }
                    return q.ToList();
                }
            }
            catch (IOException e) { return new[] { "(" + e.Message + ")" }; }
            catch (UnauthorizedAccessException e) { return new[] { "(" + e.Message + ")" }; }
        }

        static string Latest(string dir, string pattern)
        {
            if (!Directory.Exists(dir)) return null;
            return Directory.GetFiles(dir, pattern).OrderByDescending(File.GetLastWriteTimeUtc).FirstOrDefault();
        }

        public static Func<string, string> Cleaner(App app) { var s = new Scrubber(app); return s.Clean; }

        public static string Report(App app)
        {
            var s = new Scrubber(app);
            var b = new StringBuilder();
            Action<string> L = line => b.Append(s.Clean(line)).Append("\r\n");
            L("Tekken 5 Native Recomp - diagnostic report");
            L("date (UTC): " + DateTime.UtcNow.ToString("yyyy-MM-dd HH:mm", CultureInfo.InvariantCulture));
            L("launcher: " + BuildInfo.Version + " (" + BuildInfo.Channel + "); version in use " + app.S.Current + "; previous " + (app.S.Previous == "" ? "-" : app.S.Previous));
            L("managed by RecompLauncher: " + (Paths.Managed ? "yes" : "no"));
            L("language: " + Lang.Code);
            L("");
            L("[pc]");
            L("windows: " + Environment.OSVersion.VersionString + (Environment.Is64BitOperatingSystem ? " 64-bit" : " 32-bit"));
            L(".net: " + Environment.Version);
            L("processors: " + Environment.ProcessorCount + "; SSE4.1 " + IsProcessorFeaturePresent(37) + "; AVX2 " + IsProcessorFeaturePresent(40));
            var m = new MemoryStatus { Length = (uint)Marshal.SizeOf(typeof(MemoryStatus)) };
            if (GlobalMemoryStatusEx(ref m)) L("memory: " + ToolchainSetup.Size((long)m.TotalPhys) + " (" + ToolchainSetup.Size((long)m.AvailPhys) + " free)");
            L("administrator: " + new System.Security.Principal.WindowsPrincipal(System.Security.Principal.WindowsIdentity.GetCurrent()).IsInRole(System.Security.Principal.WindowsBuiltInRole.Administrator));
            L("install folder: " + app.P.Root);
            L("");
            L("[game]");
            L("edition in use: " + app.Edition.Serial);
            L("disc image chosen: " + (string.IsNullOrEmpty(app.Iso) ? "no" : File.Exists(app.Iso) ? "yes, " + new FileInfo(app.Iso).Length + " bytes" : "yes, missing"));
            L("disc verified: " + (!string.IsNullOrEmpty(app.Iso) && Generator.DiscVerified(app.P, app.Iso)));
            L(app.Prebuilt ? "game: built in the package, file verified: " + app.GameReady() : "game generated: " + app.GameReady());
            string rec = Path.Combine(app.P.Version(app.S.Current), "generated.ini");
            if (File.Exists(rec)) foreach (var line in File.ReadAllLines(rec)) L("  " + line);
            L("");
            L("[build tools]");
            if (app.Prebuilt) L("not needed: the package carries the game built");
            else try
            {
                var plan = app.PlanTools();
                L("folder: " + plan.Folder);
                L("free space: " + ToolchainSetup.Size(plan.Free) + "; needed by what is missing: " + ToolchainSetup.Size(plan.Space));
                L("missing: " + (plan.Need.Count == 0 ? "nothing" : string.Join(", ", plan.Need.Select(n => n.Component.Id + " (" + ToolchainSetup.Size(n.Remaining) + " to download)"))));
                L("Microsoft licence accepted: " + app.MicrosoftLicense);
                L("reuse tools of this PC: " + (app.Setting("toolchain_reuse", "1") != "0"));
                if (app.Setting("toolchain_base", "") != "") L("download source overridden (tests)");
            }
            catch (Exception e) { L("unavailable: " + e.Message); }
            L("");
            string gen = Latest(app.P.Logs, "generacion-*.log");
            if (gen != null)
            {
                L("[latest generation log: " + Path.GetFileName(gen) + ", last 120 lines]");
                foreach (var line in Tail(gen, 120)) L(line);
                L("");
            }
            string net = Latest(app.OnlineLogs, "ironnet-*.txt");
            if (net != null)
            {
                L("[latest online session: " + Path.GetFileName(net) + ", last 120 lines]");
                foreach (var line in Tail(net, 120)) L(line);
                L("");
            }
            if (Log.FilePath != null && File.Exists(Log.FilePath))
            {
                L("[launcher log, last 80 lines]");
                foreach (var line in Tail(Log.FilePath, 80)) L(line);
            }
            return b.ToString();
        }

        public static void Save(App app, string file)
        {
            File.WriteAllText(file, Report(app), new UTF8Encoding(true));
        }
    }
}
