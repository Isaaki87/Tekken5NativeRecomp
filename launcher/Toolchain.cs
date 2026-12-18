// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
//
// The build tools of the local generation, without installing anything: LLVM, CMake, Ninja and Microsoft's C++
// libraries with the Windows SDK, exactly the versions kit/data/toolchain.json pins (URL, size and SHA-256 of every
// download). A copy already on this PC is used when its files are those exact ones; otherwise the launcher downloads
// them (resuming an interrupted download), checks them and unpacks them into its own folder:
//   toolchain/<id>/                  ready when .t5-ready names the pinned version; otherwise it is redone
//   downloads/toolchain/<id>/        what is being downloaded; removed once its component is unpacked
// Under RecompLauncher both live in its data folder's cache. Microsoft's files come from Microsoft's servers, and only
// after the player accepts Microsoft's licence. No administrator rights: MSI packages are unpacked with "msiexec /a".
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

namespace T5Launcher
{
    sealed class ToolchainException : Exception
    {
        public readonly string Code;  // consent, space, download, hash, unpack, msiexec, missing
        public ToolchainException(string code, string message) : base(message) { Code = code; }
    }

    sealed class ToolDownload
    {
        public string Name, Kind, Url, Sha256, Strip;
        public long Size;
        public List<string> Keep = new List<string>();
    }

    sealed class ToolComponent
    {
        public string Id, Name, Version, LicenseName, LicenseUrl, Vc, Sdk, Msc, Redist, System;
        public bool Consent;
        public long Disk;
        public List<ToolDownload> Downloads = new List<ToolDownload>();
        public Dictionary<string, string> Files = new Dictionary<string, string>();
        public List<string> Dlls = new List<string>(), Drop = new List<string>(), DropExt = new List<string>();
        public List<KeyValuePair<string, string>> Fingerprint = new List<KeyValuePair<string, string>>();
        public long DownloadSize { get { return Downloads.Sum(d => d.Size); } }
        public string Folder { get { return Id; } }  // short: Windows paths stop at 260 characters; the version is in the marker
    }

    sealed class ToolchainSpec
    {
        public readonly List<ToolComponent> Components = new List<ToolComponent>();
        public string Sha256;
        public ToolComponent this[string id] { get { return Components.First(c => c.Id == id); } }

        static string S(Dictionary<string, object> d, string k) { object v; return d.TryGetValue(k, out v) && v != null ? Convert.ToString(v, CultureInfo.InvariantCulture) : null; }
        static long L(Dictionary<string, object> d, string k) { object v; return d.TryGetValue(k, out v) && v != null ? Convert.ToInt64(v, CultureInfo.InvariantCulture) : 0; }
        static IEnumerable<object> A(Dictionary<string, object> d, string k) { object v; return d.TryGetValue(k, out v) && v is object[] ? (object[])v : Enumerable.Empty<object>(); }

        public static ToolchainSpec Load(string path)
        {
            byte[] bytes = File.ReadAllBytes(path);
            var root = (Dictionary<string, object>)new JavaScriptSerializer { MaxJsonLength = 1 << 24 }.DeserializeObject(Encoding.UTF8.GetString(bytes));
            if (L(root, "format") != 1) throw new ToolchainException("missing", "toolchain.json: format 1 expected");
            var spec = new ToolchainSpec { Sha256 = Files.Sha256(bytes) };
            foreach (Dictionary<string, object> c in A(root, "components"))
            {
                var t = new ToolComponent
                {
                    Id = S(c, "id"), Name = S(c, "name"), Version = S(c, "version"), Vc = S(c, "vc"), Sdk = S(c, "sdk"), Msc = S(c, "msc"),
                    Redist = S(c, "redist"), System = S(c, "system"), Disk = L(c, "disk"), Consent = S(c, "consent") == "True",
                };
                object lic;
                if (c.TryGetValue("license", out lic) && lic is Dictionary<string, object>)
                {
                    t.LicenseName = S((Dictionary<string, object>)lic, "name");
                    t.LicenseUrl = S((Dictionary<string, object>)lic, "url");
                }
                foreach (Dictionary<string, object> d in A(c, "downloads"))
                {
                    var x = new ToolDownload { Name = S(d, "name"), Kind = S(d, "kind"), Url = S(d, "url"), Sha256 = S(d, "sha256"), Size = L(d, "size"), Strip = S(d, "strip") ?? "" };
                    x.Keep.AddRange(A(d, "keep").Select(o => (string)o));
                    if (x.Name == null || x.Name.IndexOfAny(new[] { '/', '\\', ':' }) >= 0 || x.Url == null || !x.Url.StartsWith("https://", StringComparison.Ordinal))
                        throw new ToolchainException("missing", "toolchain.json: bad download " + x.Name);
                    t.Downloads.Add(x);
                }
                object files;
                if (c.TryGetValue("files", out files) && files is Dictionary<string, object>)
                    foreach (var kv in (Dictionary<string, object>)files) t.Files[kv.Key] = (string)kv.Value;
                t.Dlls.AddRange(A(c, "dlls").Select(o => (string)o));
                t.Drop.AddRange(A(c, "drop").Select(o => (string)o));
                t.DropExt.AddRange(A(c, "drop_ext").Select(o => (string)o));
                foreach (Dictionary<string, object> f in A(c, "fingerprint")) t.Fingerprint.Add(new KeyValuePair<string, string>(S(f, "path"), S(f, "sha256")));
                spec.Components.Add(t);
            }
            foreach (var id in new[] { "llvm", "cmake", "ninja", "msvc" })
                if (!spec.Components.Any(c => c.Id == id)) throw new ToolchainException("missing", "toolchain.json: no " + id);
            return spec;
        }
    }

    // The tools of one generation, ready to run.
    sealed class Toolchain
    {
        public string LlvmBin, CMake, Ninja, VcRoot, SdkRoot, SdkVersion, Msc, RedistDir, ClangVersion;
        public List<string> Dlls = new List<string>();
        public readonly Dictionary<string, string> Origin = new Dictionary<string, string>();  // component: "system <dir>" or "private"
        public string Clang { get { return Path.Combine(LlvmBin, "clang++.exe"); } }
        public string ClangC { get { return Path.Combine(LlvmBin, "clang.exe"); } }

        // The environment of every build step: these tools and Windows, nothing a Visual Studio prompt or another
        // toolchain may have set (INCLUDE, LIB, VCToolsInstallDir...).
        public Dictionary<string, string> Environment()
        {
            var keep = new[] { "SystemRoot", "windir", "TEMP", "TMP", "USERPROFILE", "LOCALAPPDATA", "APPDATA", "ProgramData", "SystemDrive", "ComSpec",
                               "PATHEXT", "NUMBER_OF_PROCESSORS", "PROCESSOR_ARCHITECTURE", "OS", "COMPUTERNAME", "USERNAME", "HOMEDRIVE", "HOMEPATH",
                               "ProgramFiles", "ProgramFiles(x86)", "ProgramW6432", "CommonProgramFiles", "CommonProgramFiles(x86)" };
            var env = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (var k in keep)
            {
                string v = System.Environment.GetEnvironmentVariable(k);
                if (v != null) env[k] = v;
            }
            string sys = System.Environment.GetFolderPath(System.Environment.SpecialFolder.System);
            string win = System.Environment.GetFolderPath(System.Environment.SpecialFolder.Windows);
            env["PATH"] = string.Join(";", new[] { LlvmBin, Path.GetDirectoryName(CMake), Path.GetDirectoryName(Ninja), sys, win, Path.Combine(sys, "Wbem") }.Distinct(StringComparer.OrdinalIgnoreCase));
            return env;
        }

        // A CMake toolchain file: the compilers, and where clang takes Microsoft's headers and libraries from. Bracket
        // arguments keep paths with spaces, brackets, accents and "&" whole.
        public string CMakeToolchain()
        {
            Func<string, string> f = p => p.Replace('\\', '/');
            string ms = "-Xmicrosoft-visualc-tools-root \"" + f(VcRoot) + "\" -Xmicrosoft-windows-sdk-root \"" + f(SdkRoot) + "\" -Xmicrosoft-windows-sdk-version "
                + SdkVersion + " -fms-compatibility-version=" + Msc;
            var sb = new StringBuilder();
            sb.Append("# Written by Tekken5Launcher: the build tools of the local generation.\n");
            sb.Append("set(CMAKE_C_COMPILER [[" + f(ClangC) + "]])\n");
            sb.Append("set(CMAKE_CXX_COMPILER [[" + f(Clang) + "]])\n");
            sb.Append("set(CMAKE_AR [[" + f(Path.Combine(LlvmBin, "llvm-ar.exe")) + "]])\n");
            sb.Append("set(CMAKE_RC_COMPILER [[" + f(Path.Combine(LlvmBin, "llvm-rc.exe")) + "]])\n");
            sb.Append("set(CMAKE_LINKER [[" + f(Path.Combine(LlvmBin, "lld-link.exe")) + "]])\n");
            sb.Append("set(CMAKE_MT [[" + f(Path.Combine(LlvmBin, "llvm-mt.exe")) + "]])\n");
            foreach (var v in new[] { "CMAKE_C_FLAGS_INIT", "CMAKE_CXX_FLAGS_INIT", "CMAKE_EXE_LINKER_FLAGS_INIT", "CMAKE_SHARED_LINKER_FLAGS_INIT", "CMAKE_MODULE_LINKER_FLAGS_INIT" })
                sb.Append("set(" + v + " [[" + ms + "]])\n");
            return sb.ToString();
        }
    }

    // What a component needs before the generation can start.
    sealed class ToolNeed
    {
        public ToolComponent Component;
        public long Remaining;  // bytes still to download (a partial download counts as started)
    }

    // For the window and the terminal: what a generation will download before it starts.
    sealed class ToolPlan
    {
        public List<ToolNeed> Need;
        public long Download, Space, Free;
        public string Folder;
        public ToolNeed Consent;  // a missing component whose licence the player must accept, or null
    }

    sealed class ToolchainSetup
    {
        readonly Paths paths;
        readonly ToolchainSpec spec;
        readonly bool reuse;
        readonly string baseOverride;
        public Action<string, double> Progress = delegate { };
        public Action<string> Log = delegate { };
        Process running;
        readonly object gate = new object();

        // reuse: false never takes a copy of the PC's own (launcher.ini toolchain_reuse = 0). baseOverride: a folder URL
        // every download is taken from instead (launcher.ini toolchain_base; tests). The SHA-256 values still apply.
        public ToolchainSetup(Paths p, ToolchainSpec spec, bool reuse, string baseOverride)
        {
            paths = p;
            this.spec = spec;
            this.reuse = reuse;
            this.baseOverride = string.IsNullOrEmpty(baseOverride) ? null : baseOverride.TrimEnd('/') + "/";
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12 | (SecurityProtocolType)12288;
        }

        public string Root { get { return paths.Data != null ? Path.Combine(paths.Data, "cache", "toolchain") : Path.Combine(paths.Root, "toolchain"); } }
        public string DownloadRoot { get { return paths.Data != null ? Path.Combine(paths.Data, "cache", "downloads") : Path.Combine(paths.Root, "downloads", "toolchain"); } }
        string Private(ToolComponent c) { return Path.Combine(Root, c.Folder); }
        string Marker(ToolComponent c) { return Path.Combine(Private(c), ".t5-ready"); }
        string MarkerText(ToolComponent c) { return c.Id + " " + c.Version + " " + spec.Sha256 + "\n"; }

        // Unpacked, of the pinned version, and its key files still the pinned ones: a damaged tool is fetched again.
        bool Ready(ToolComponent c)
        {
            try
            {
                if (!File.Exists(Marker(c)) || !File.ReadAllText(Marker(c)).StartsWith(c.Id + " " + c.Version + " ", StringComparison.Ordinal)) return false;
                string root = Private(c);
                var bad = c.Files.Concat(c.Fingerprint).FirstOrDefault(kv => !Same(Path.Combine(root, kv.Key.Replace('/', '\\')), kv.Value));
                if (bad.Key == null) return true;
                Log(c.Id + ": " + bad.Key + " no longer matches its SHA-256; the component is prepared again");
                return false;
            }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }

        // ---------------------------------------------------------------- what the PC already has

        static bool Same(string file, string sha) { return File.Exists(file) && Files.Sha256(file) == sha; }

        static IEnumerable<string> PathDirs()
        {
            foreach (var d in (System.Environment.GetEnvironmentVariable("PATH") ?? "").Split(';'))
            {
                string t = d.Trim().Trim('"');
                if (t.Length == 0) continue;
                string full = null;
                try { full = Path.GetFullPath(t); } catch (ArgumentException) { } catch (NotSupportedException) { } catch (PathTooLongException) { }
                if (full != null) yield return full;
            }
        }

        static string ResolveLink(string file)
        {
            // WinGet's Links folder holds symbolic links; the tool's own folder is where its data is.
            try
            {
                var fi = new FileInfo(file);
                if ((fi.Attributes & FileAttributes.ReparsePoint) == 0) return file;
                using (var h = CreateFileW(file, 0, 7, IntPtr.Zero, 3, 0x02000000, IntPtr.Zero))
                {
                    if (h.IsInvalid) return file;
                    var sb = new StringBuilder(1024);
                    uint n = GetFinalPathNameByHandleW(h, sb, (uint)sb.Capacity, 0);
                    if (n == 0 || n >= sb.Capacity) return file;
                    string s = sb.ToString();
                    if (s.StartsWith(@"\\?\UNC\", StringComparison.Ordinal)) return @"\\" + s.Substring(8);
                    return s.StartsWith(@"\\?\", StringComparison.Ordinal) ? s.Substring(4) : s;
                }
            }
            catch (IOException) { return file; }
            catch (UnauthorizedAccessException) { return file; }
        }

        string SystemLlvm(ToolComponent c)
        {
            string pf = System.Environment.GetFolderPath(System.Environment.SpecialFolder.ProgramFiles);
            foreach (var dir in PathDirs().Concat(new[] { Path.Combine(pf, "LLVM", "bin") }).Distinct(StringComparer.OrdinalIgnoreCase))
            {
                if (!File.Exists(Path.Combine(dir, "clang++.exe"))) continue;
                string root = Path.GetDirectoryName(dir);
                if (c.Files.All(kv => Same(Path.Combine(root, kv.Key.Replace('/', '\\')), kv.Value)) && Directory.Exists(Path.Combine(root, "lib", "clang"))) return dir;
            }
            return null;
        }

        string SystemExe(ToolComponent c, string exe, params string[] more)
        {
            string rel = c.Files.Keys.First();
            foreach (var dir in PathDirs().Concat(more.Where(m => m != null)).Distinct(StringComparer.OrdinalIgnoreCase))
            {
                string at = Path.Combine(dir, exe);
                if (!File.Exists(at)) continue;
                at = ResolveLink(at);
                // bin/cmake.exe is checked as the file the zip holds; the folder above it must have its share/ too.
                string root = rel.Contains("/") ? Path.GetDirectoryName(Path.GetDirectoryName(at)) : Path.GetDirectoryName(at);
                if (root != null && Same(Path.Combine(root, rel.Replace('/', '\\')), c.Files[rel]) && c.Downloads[0].Keep.All(k => !k.EndsWith("/") || Directory.Exists(Path.Combine(root, k.TrimEnd('/').Replace('/', '\\')))))
                    return at;
            }
            return null;
        }

        // A Visual Studio whose C++ libraries, and a Windows SDK whose headers and libraries, are the pinned ones.
        bool SystemMsvc(ToolComponent c, Toolchain t)
        {
            string pf86 = System.Environment.GetFolderPath(System.Environment.SpecialFolder.ProgramFilesX86);
            string kits = null;
            try
            {
                using (var k = Microsoft.Win32.RegistryKey.OpenBaseKey(Microsoft.Win32.RegistryHive.LocalMachine, Microsoft.Win32.RegistryView.Registry32).OpenSubKey(@"SOFTWARE\Microsoft\Windows Kits\Installed Roots"))
                    if (k != null) kits = k.GetValue("KitsRoot10") as string;
            }
            catch (System.Security.SecurityException) { }
            if (string.IsNullOrEmpty(kits)) kits = Path.Combine(pf86, "Windows Kits", "10");
            var vsRoots = new List<string>();
            string vswhere = Path.Combine(pf86, @"Microsoft Visual Studio\Installer\vswhere.exe");
            if (File.Exists(vswhere))
            {
                try
                {
                    var psi = new ProcessStartInfo(vswhere, "-all -products * -property installationPath") { UseShellExecute = false, RedirectStandardOutput = true, CreateNoWindow = true, StandardOutputEncoding = Encoding.UTF8 };
                    using (var p = Process.Start(psi))
                    {
                        vsRoots.AddRange(p.StandardOutput.ReadToEnd().Split('\n').Select(l => l.Trim()).Where(l => l.Length > 0));
                        p.WaitForExit(10000);
                    }
                }
                catch (System.ComponentModel.Win32Exception) { }
            }
            foreach (var vs in vsRoots)
            {
                Func<string, string> map = rel => rel.StartsWith("Windows Kits/10/", StringComparison.Ordinal)
                    ? Path.Combine(kits, rel.Substring("Windows Kits/10/".Length).Replace('/', '\\'))
                    : Path.Combine(vs, rel.Replace('/', '\\'));
                if (!c.Fingerprint.All(kv => Same(map(kv.Key), kv.Value))) continue;
                string redist = map(c.Redist);
                if (!c.Dlls.All(d => File.Exists(Path.Combine(redist, d)))) continue;
                t.VcRoot = Path.Combine(vs, "VC", "Tools", "MSVC", c.Vc);
                t.SdkRoot = kits.TrimEnd('\\');
                t.RedistDir = redist;
                t.Origin["msvc"] = "system " + vs + " + " + t.SdkRoot;
                return true;
            }
            return false;
        }

        void UsePrivateMsvc(ToolComponent c, Toolchain t)
        {
            string root = Private(c);
            t.VcRoot = Path.Combine(root, "VC", "Tools", "MSVC", c.Vc);
            t.SdkRoot = Path.Combine(root, "Windows Kits", "10");
            t.RedistDir = Path.Combine(root, c.Redist.Replace('/', '\\'));
            t.Origin["msvc"] = "private";
        }

        // What is missing, with what it costs. Fills t with what is there already.
        public List<ToolNeed> Plan(Toolchain t)
        {
            var need = new List<ToolNeed>();
            var llvm = spec["llvm"]; var cmake = spec["cmake"]; var ninja = spec["ninja"]; var msvc = spec["msvc"];
            string sys;
            if (Ready(llvm)) { t.LlvmBin = Path.Combine(Private(llvm), "bin"); t.Origin["llvm"] = "private"; }
            else if (reuse && (sys = SystemLlvm(llvm)) != null) { t.LlvmBin = sys; t.Origin["llvm"] = "system " + sys; }
            else need.Add(Need(llvm));
            string pf = System.Environment.GetFolderPath(System.Environment.SpecialFolder.ProgramFiles);
            string winget = Path.Combine(System.Environment.GetFolderPath(System.Environment.SpecialFolder.LocalApplicationData), @"Microsoft\WinGet\Links");
            if (Ready(cmake)) { t.CMake = Path.Combine(Private(cmake), "bin", "cmake.exe"); t.Origin["cmake"] = "private"; }
            else if (reuse && (sys = SystemExe(cmake, "cmake.exe", Path.Combine(pf, "CMake", "bin"), winget)) != null) { t.CMake = sys; t.Origin["cmake"] = "system " + sys; }
            else need.Add(Need(cmake));
            if (Ready(ninja)) { t.Ninja = Path.Combine(Private(ninja), "ninja.exe"); t.Origin["ninja"] = "private"; }
            else if (reuse && (sys = SystemExe(ninja, "ninja.exe", winget)) != null) { t.Ninja = sys; t.Origin["ninja"] = "system " + sys; }
            else need.Add(Need(ninja));
            if (Ready(msvc)) UsePrivateMsvc(msvc, t);
            else if (!(reuse && SystemMsvc(msvc, t))) need.Add(Need(msvc));
            t.SdkVersion = msvc.Sdk;
            t.Msc = msvc.Msc;
            t.Dlls = msvc.Dlls;
            return need;
        }

        ToolNeed Need(ToolComponent c)
        {
            long remaining = 0;
            foreach (var d in c.Downloads)
            {
                string done = Path.Combine(DownloadRoot, c.Id, d.Name);
                if (File.Exists(done) && new FileInfo(done).Length == d.Size) continue;
                long part = File.Exists(done + ".part") ? new FileInfo(done + ".part").Length : 0;
                remaining += d.Size - Math.Min(part, d.Size);
            }
            return new ToolNeed { Component = c, Remaining = remaining };
        }

        // Space the missing tools need on the drive of their folder: what is left to download, the unpacked tools,
        // and the unpacking itself (an MSI is unpacked next to its result before it is moved).
        public static long SpaceNeeded(IEnumerable<ToolNeed> need)
        {
            return need.Sum(n => n.Remaining + n.Component.Disk + (n.Component.Id == "msvc" ? n.Component.Disk / 2 : 0));
        }

        public long FreeSpace()
        {
            Directory.CreateDirectory(Root);
            string test = System.Environment.GetEnvironmentVariable("T5_TEST_FREE_BYTES");
            long forced;
            if (!string.IsNullOrEmpty(test) && long.TryParse(test, NumberStyles.Integer, CultureInfo.InvariantCulture, out forced)) return forced;
            ulong free, total, totalFree;
            return GetDiskFreeSpaceExW(Root, out free, out total, out totalFree) ? (long)Math.Min(free, (ulong)long.MaxValue) : long.MaxValue;
        }

        // ---------------------------------------------------------------- getting what is missing

        public Toolchain Prepare(Toolchain t, List<ToolNeed> need, bool consent, long buildSpace, CancellationToken cancel)
        {
            if (need.Count == 0) return Finish(t);
            var refuse = need.FirstOrDefault(n => n.Component.Consent && !consent);
            if (refuse != null) throw new ToolchainException("consent", Lang.T("tools_consent_needed", refuse.Component.LicenseName));
            long space = SpaceNeeded(need) + buildSpace, free = FreeSpace();
            if (free < space) throw new ToolchainException("space", Lang.T("tools_no_space", Size(space), Size(free), Root));
            // The Windows SDK's deepest file is 121 characters below the tools' folder, and Windows stops at 259.
            if (Root.Length + 1 + 12 + 1 + 121 > 259) throw new ToolchainException("path", Lang.T("tools_path_long", Root));
            long total = Math.Max(1, need.Sum(n => n.Component.DownloadSize)), got = 0;
            // Downloads take the first 80 % of this stage, unpacking the rest.
            foreach (var n in need)
                foreach (var d in n.Component.Downloads)
                {
                    long before = got;
                    Download(n.Component, d, cancel, (bytes) =>
                    {
                        got = before + bytes;
                        Progress(Lang.T("tools_downloading", n.Component.Name, Mb(Math.Min(got, total)), Mb(total)), 0.8 * Math.Min(got, total) / total);
                    });
                    got = before + d.Size;
                }
            int i = 0;
            foreach (var n in need)
            {
                Progress(Lang.T("tools_unpacking", n.Component.Name), 0.8 + 0.2 * i++ / need.Count);
                Unpack(n.Component, cancel);
                if (n.Component.Id == "llvm") { t.LlvmBin = Path.Combine(Private(n.Component), "bin"); t.Origin["llvm"] = "private"; }
                if (n.Component.Id == "cmake") { t.CMake = Path.Combine(Private(n.Component), "bin", "cmake.exe"); t.Origin["cmake"] = "private"; }
                if (n.Component.Id == "ninja") { t.Ninja = Path.Combine(Private(n.Component), "ninja.exe"); t.Origin["ninja"] = "private"; }
                if (n.Component.Id == "msvc") UsePrivateMsvc(n.Component, t);
                try { Files.DeleteTree(Path.Combine(DownloadRoot, n.Component.Id)); } catch (IOException) { } catch (UnauthorizedAccessException) { }
            }
            try { if (Directory.Exists(DownloadRoot) && !Directory.EnumerateFileSystemEntries(DownloadRoot).Any()) Directory.Delete(DownloadRoot); }
            catch (IOException) { } catch (UnauthorizedAccessException) { }
            Progress(Lang.T("tools_ready"), 1);
            return Finish(t);
        }

        Toolchain Finish(Toolchain t)
        {
            foreach (var exe in new[] { "clang.exe", "clang++.exe", "lld-link.exe", "llvm-ar.exe", "llvm-rc.exe", "llvm-mt.exe" })
                if (!File.Exists(Path.Combine(t.LlvmBin, exe))) throw new ToolchainException("missing", Lang.T("tools_broken", Path.Combine(t.LlvmBin, exe)));
            if (!File.Exists(t.CMake) || !File.Exists(t.Ninja)) throw new ToolchainException("missing", Lang.T("tools_broken", File.Exists(t.CMake) ? t.Ninja : t.CMake));
            if (!Directory.Exists(Path.Combine(t.VcRoot, "include")) || !Directory.Exists(Path.Combine(t.SdkRoot, "Include", t.SdkVersion)))
                throw new ToolchainException("missing", Lang.T("tools_broken", t.VcRoot));
            foreach (var dll in t.Dlls)
                if (!File.Exists(Path.Combine(t.RedistDir, dll))) throw new ToolchainException("missing", Lang.T("tools_broken", Path.Combine(t.RedistDir, dll)));
            t.ClangVersion = spec["llvm"].Version;
            return t;
        }

        static string Mb(long bytes)
        {
            double mb = bytes / (1024.0 * 1024.0);
            return mb.ToString(mb < 10 ? "0.0" : "0", CultureInfo.InvariantCulture) + " MB";
        }
        public static string Size(long bytes)
        {
            return bytes >= (1L << 30) ? (bytes / (double)(1L << 30)).ToString("0.0", CultureInfo.InvariantCulture) + " GB" : Mb(bytes);
        }

        string UrlOf(ToolDownload d) { return baseOverride != null ? baseOverride + Uri.EscapeDataString(d.Name) : d.Url; }

        // Resumes what an earlier attempt left in <name>.part; a file that does not match its SHA-256 is downloaded again once.
        void Download(ToolComponent c, ToolDownload d, CancellationToken cancel, Action<long> progress)
        {
            string dir = Path.Combine(DownloadRoot, c.Id), done = Path.Combine(dir, d.Name), part = done + ".part";
            Directory.CreateDirectory(dir);
            if (File.Exists(done))
            {
                if (new FileInfo(done).Length == d.Size && Files.Sha256(done) == d.Sha256) { progress(d.Size); return; }
                File.Delete(done);
            }
            int failures = 0, mismatches = 0;
            while (true)
            {
                cancel.ThrowIfCancellationRequested();
                long have = File.Exists(part) ? new FileInfo(part).Length : 0;
                if (have > d.Size) { File.Delete(part); have = 0; }
                try
                {
                    if (have < d.Size) Fetch(UrlOf(d), part, have, d.Size, cancel, progress);
                }
                catch (WebException e)
                {
                    if (cancel.IsCancellationRequested) throw new OperationCanceledException();
                    var resp = e.Response as HttpWebResponse;
                    if (resp != null && resp.StatusCode == (HttpStatusCode)416) { File.Delete(part); continue; }
                    Log("download of " + d.Name + " interrupted at " + (File.Exists(part) ? new FileInfo(part).Length : 0) + " bytes: " + e.Message);
                    if (++failures > 4) throw new ToolchainException("download", Lang.T("tools_download_failed", d.Name, e.Message));
                    Progress(Lang.T("resuming"), -1);
                    Thread.Sleep(1000 * failures);
                    continue;
                }
                catch (IOException e)
                {
                    if (cancel.IsCancellationRequested) throw new OperationCanceledException();
                    Log("download of " + d.Name + " interrupted: " + e.Message);
                    if (++failures > 4) throw new ToolchainException("download", Lang.T("tools_download_failed", d.Name, e.Message));
                    Progress(Lang.T("resuming"), -1);
                    Thread.Sleep(1000 * failures);
                    continue;
                }
                if (new FileInfo(part).Length == d.Size && Files.Sha256(part) == d.Sha256)
                {
                    File.Move(part, done);
                    progress(d.Size);
                    return;
                }
                Log(d.Name + ": SHA-256 differs from the pinned value; deleted");
                File.Delete(part);
                if (++mismatches > 1) throw new ToolchainException("hash", Lang.T("err_hash", d.Name));
            }
        }

        void Fetch(string url, string part, long have, long size, CancellationToken cancel, Action<long> progress)
        {
            var req = (HttpWebRequest)WebRequest.Create(url);
            req.UserAgent = "Tekken5NativeRecomp-Launcher/" + BuildInfo.Version;
            req.Timeout = 30000;
            req.ReadWriteTimeout = 30000;
            req.AllowAutoRedirect = true;
            if (have > 0) req.AddRange(have);
            using (var resp = (HttpWebResponse)req.GetResponse())
            {
                if (have > 0 && resp.StatusCode != HttpStatusCode.PartialContent) have = 0;  // the server sends everything again
                using (var s = resp.GetResponseStream())
                using (var f = new FileStream(part, have > 0 ? FileMode.Append : FileMode.Create, FileAccess.Write))
                {
                    var buf = new byte[1 << 16];
                    long got = have, shown = 0;
                    int n;
                    while ((n = s.Read(buf, 0, buf.Length)) > 0)
                    {
                        if (cancel.IsCancellationRequested) throw new OperationCanceledException();
                        if (got + n > size) throw new IOException("more data than expected");
                        f.Write(buf, 0, n);
                        got += n;
                        if (got - shown >= (1 << 20)) { shown = got; progress(got); }
                    }
                    // A connection closed early ends the stream without an error: it is an interruption, resumed.
                    if (got < size) throw new IOException("connection closed at " + got + " of " + size + " bytes");
                }
            }
        }

        // ---------------------------------------------------------------- unpacking

        void Unpack(ToolComponent c, CancellationToken cancel)
        {
            string final = Private(c), partial = final + ".partial";
            Files.DeleteTree(partial);
            if (Directory.Exists(final)) Files.DeleteTree(final);  // a folder without its marker is never trusted
            Directory.CreateDirectory(partial);
            string dl = Path.Combine(DownloadRoot, c.Id);
            try
            {
                foreach (var d in c.Downloads.Where(x => x.Kind == "zip" || x.Kind == "vsix"))
                {
                    cancel.ThrowIfCancellationRequested();
                    string prefix = d.Kind == "vsix" ? "Contents/" : d.Strip;
                    ExtractZip(Path.Combine(dl, d.Name), partial, prefix, d.Keep);
                }
                if (c.Downloads.Any(x => x.Kind == "msi"))
                {
                    string msiOut = final + ".msi";
                    Files.DeleteTree(msiOut);
                    foreach (var d in c.Downloads.Where(x => x.Kind == "msi"))
                    {
                        cancel.ThrowIfCancellationRequested();
                        Msiexec(Path.Combine(dl, d.Name), msiOut, cancel);
                    }
                    MoveTree(Path.Combine(msiOut, "Windows Kits"), Path.Combine(partial, "Windows Kits"));
                    Files.DeleteTree(msiOut);
                }
                foreach (var rel in c.Drop)
                    Files.DeleteTree(Path.Combine(partial, rel.Replace('/', '\\')));
                if (c.DropExt.Count > 0)
                    foreach (var f in Directory.GetFiles(partial, "*", SearchOption.AllDirectories))
                        if (c.DropExt.Contains(Path.GetExtension(f).ToLowerInvariant())) File.Delete(f);
                if (c.Id == "llvm") ClangPlusPlus(Path.Combine(partial, "bin"));
                // The result is checked against the pinned values before it is ever used.
                foreach (var kv in c.Files)
                    if (!Same(Path.Combine(partial, kv.Key.Replace('/', '\\')), kv.Value)) throw new ToolchainException("unpack", Lang.T("err_hash", kv.Key));
                foreach (var kv in c.Fingerprint)
                    if (!Same(Path.Combine(partial, kv.Key.Replace('/', '\\')), kv.Value)) throw new ToolchainException("unpack", Lang.T("err_hash", kv.Key));
                File.WriteAllText(Path.Combine(partial, ".t5-ready"), MarkerText(c));
                Directory.Move(partial, final);
            }
            catch
            {
                try { Files.DeleteTree(partial); } catch (IOException) { } catch (UnauthorizedAccessException) { }
                throw;
            }
        }

        static void ExtractZip(string zipPath, string to, string prefix, List<string> keep)
        {
            using (var zip = ZipFile.OpenRead(zipPath))
                foreach (var e in zip.Entries)
                {
                    if (e.FullName.EndsWith("/") || !e.FullName.StartsWith(prefix, StringComparison.Ordinal)) continue;
                    string rel = Files.SafeRelative(e.FullName.Substring(prefix.Length));
                    if (rel == null) throw new ToolchainException("unpack", Lang.T("err_package", e.FullName));
                    if (keep.Count > 0 && !keep.Any(k => k.EndsWith("/") ? rel.StartsWith(k, StringComparison.Ordinal) : rel == k)) continue;
                    string at = Path.Combine(to, rel.Replace('/', '\\'));
                    Directory.CreateDirectory(Path.GetDirectoryName(at));
                    e.ExtractToFile(at, true);
                }
        }

        // msiexec /a copies an installer's files into a folder: no administrator rights, nothing registered.
        void Msiexec(string msi, string target, CancellationToken cancel)
        {
            string args = "/a \"" + msi + "\" /qn TARGETDIR=\"" + target.TrimEnd('\\') + "\"";
            for (int attempt = 0; ; ++attempt)
            {
                var psi = new ProcessStartInfo(Path.Combine(System.Environment.GetFolderPath(System.Environment.SpecialFolder.System), "msiexec.exe"), args) { UseShellExecute = false, CreateNoWindow = true };
                int code;
                using (var p = Process.Start(psi))
                {
                    lock (gate) running = p;
                    while (!p.WaitForExit(250))
                        if (cancel.IsCancellationRequested)
                        {
                            try { p.Kill(); } catch (InvalidOperationException) { }
                            throw new OperationCanceledException();
                        }
                    lock (gate) running = null;
                    code = p.ExitCode;
                }
                Log("msiexec /a " + Path.GetFileName(msi) + ": " + code);
                if (code == 0) return;
                if (code == 1618 && attempt < 24)  // another installation is running: wait for it
                {
                    Progress(Lang.T("tools_msi_busy"), -1);
                    Thread.Sleep(5000);
                    continue;
                }
                throw new ToolchainException("msiexec", Lang.T("tools_msi_failed", Path.GetFileName(msi), code));
            }
        }

        static void MoveTree(string from, string to)
        {
            if (!Directory.Exists(from)) throw new ToolchainException("unpack", Lang.T("tools_broken", from));
            foreach (var f in Directory.GetFiles(from, "*", SearchOption.AllDirectories))
            {
                string at = Path.Combine(to, f.Substring(from.Length).TrimStart('\\'));
                Directory.CreateDirectory(Path.GetDirectoryName(at));
                if (File.Exists(at)) File.Delete(at);
                File.Move(f, at);
            }
        }

        // clang++.exe is clang.exe under another name: a hard link where the drive allows it, a copy otherwise.
        static void ClangPlusPlus(string bin)
        {
            string from = Path.Combine(bin, "clang.exe"), to = Path.Combine(bin, "clang++.exe");
            if (File.Exists(to)) File.Delete(to);
            if (!CreateHardLinkW(to, from, IntPtr.Zero)) File.Copy(from, to);
        }

        public void Cancel()
        {
            lock (gate)
                if (running != null) try { running.Kill(); } catch (InvalidOperationException) { }
        }

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern bool CreateHardLinkW(string newFile, string existingFile, IntPtr security);

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern bool GetDiskFreeSpaceExW(string dir, out ulong freeForCaller, out ulong total, out ulong totalFree);

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern Microsoft.Win32.SafeHandles.SafeFileHandle CreateFileW(string name, uint access, uint share, IntPtr security, uint disposition, uint flags, IntPtr template);

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern uint GetFinalPathNameByHandleW(Microsoft.Win32.SafeHandles.SafeFileHandle handle, StringBuilder path, uint size, uint flags);
    }
}
