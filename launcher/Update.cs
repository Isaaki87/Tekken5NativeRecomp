// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Updates from GitHub Releases. Order of trust: the signature of release.json is checked before anything in it is
// used; the package must have the SHA-256 that release.json gives; files.json inside it must be signed and have the
// SHA-256 release.json gives; every file must have the SHA-256 files.json gives. Only then is anything installed, in a
// separate folder; the version in use changes last, in one atomic write, and only when the new version is complete.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

namespace T5Launcher
{
    sealed class UpdateOffer
    {
        public ReleaseManifest Manifest;
        public byte[] ManifestBytes;
        public string SigText, PackageUrl, Body, Page;
        public SemVer Version;
    }

    sealed class UpdateException : Exception
    {
        public UpdateException(string message) : base(message) { }
    }

    sealed class Updater
    {
        readonly Paths paths;
        readonly string apiBase;
        public Action<string, double> Progress = delegate { };  // text, 0..1 or -1

        public Updater(Paths p, string api)
        {
            paths = p;
            apiBase = string.IsNullOrEmpty(api) ? BuildInfo.ReleasesApi : api.TrimEnd('/');
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12 | (SecurityProtocolType)12288;  // TLS 1.2 and 1.3
        }

        HttpWebRequest Request(string url, int timeoutMs)
        {
            var r = (HttpWebRequest)WebRequest.Create(url);
            r.UserAgent = "Tekken5NativeRecomp-Launcher/" + BuildInfo.Version;
            r.Accept = url.StartsWith(apiBase, StringComparison.Ordinal) ? "application/vnd.github+json" : "application/octet-stream";
            r.Timeout = timeoutMs;
            r.ReadWriteTimeout = 30000;
            r.AllowAutoRedirect = true;
            r.AutomaticDecompression = DecompressionMethods.None;
            return r;
        }

        byte[] GetSmall(string url, int limit)
        {
            using (var resp = (HttpWebResponse)Request(url, 15000).GetResponse())
            using (var s = resp.GetResponseStream())
            using (var m = new MemoryStream())
            {
                var buf = new byte[16384];
                int n;
                while ((n = s.Read(buf, 0, buf.Length)) > 0)
                {
                    m.Write(buf, 0, n);
                    if (m.Length > limit) throw new UpdateException("response too large: " + url);
                }
                return m.ToArray();
            }
        }

        static bool ChannelAccepts(string setting, string channel)
        {
            return channel == "stable" || (setting == "preview" && channel == "preview");
        }

        // The newest release above `installed` that this channel accepts and whose signed manifest checks out.
        // Throws WebException when GitHub cannot be reached: the caller treats that as offline.
        public UpdateOffer Check(SemVer installed, string channel)
        {
            byte[] list = GetSmall(apiBase + "/releases?per_page=30", 4 << 20);
            var releases = (object[])new JavaScriptSerializer { MaxJsonLength = 8 << 20 }.DeserializeObject(Encoding.UTF8.GetString(list));
            var candidates = new List<KeyValuePair<SemVer, Dictionary<string, object>>>();
            foreach (Dictionary<string, object> r in releases)
            {
                SemVer v;
                if ((bool)r["draft"] || !SemVer.TryParse((string)r["tag_name"], out v)) continue;
                if (v.CompareTo(installed) <= 0) continue;
                if ((bool)r["prerelease"] && channel != "preview") continue;
                candidates.Add(new KeyValuePair<SemVer, Dictionary<string, object>>(v, r));
            }
            foreach (var c in candidates.OrderByDescending(c => c.Key))
            {
                var assets = ((object[])c.Value["assets"]).Cast<Dictionary<string, object>>().ToDictionary(a => (string)a["name"], a => (string)a["browser_download_url"]);
                string mUrl, sUrl;
                if (!assets.TryGetValue("release.json", out mUrl) || !assets.TryGetValue("release.json.sig", out sUrl)) continue;
                byte[] mBytes = GetSmall(mUrl, 1 << 20);
                string sig = Encoding.ASCII.GetString(GetSmall(sUrl, 4096));
                if (!Signature.Verify(mBytes, sig, BuildInfo.PublicKey))
                {
                    Log.Write("release " + c.Key + ": release.json signature not valid, ignored");
                    continue;
                }
                var m = ReleaseManifest.Parse(mBytes);
                SemVer minFrom;
                if (m.Product != BuildInfo.Product || m.Version != c.Key.ToString() || !ChannelAccepts(channel, m.Channel)) continue;
                if (!SemVer.TryParse(m.MinFrom, out minFrom) || installed.CompareTo(minFrom) < 0)
                {
                    Log.Write("release " + c.Key + ": " + Lang.T("err_incompatible", m.Version, installed));
                    continue;
                }
                string pUrl;
                if (!assets.TryGetValue(m.PackageName, out pUrl)) continue;
                return new UpdateOffer
                {
                    Manifest = m, ManifestBytes = mBytes, SigText = sig, PackageUrl = pUrl, Version = c.Key,
                    Body = c.Value.ContainsKey("body") ? c.Value["body"] as string ?? "" : "",
                    Page = c.Value.ContainsKey("html_url") ? (string)c.Value["html_url"] : "",
                };
            }
            return null;
        }

        // Downloads into downloads/<name>.part, resuming what an earlier attempt left. The finished file is kept only
        // when its size and SHA-256 are the ones of the signed manifest.
        public string Download(UpdateOffer offer, CancellationToken cancel)
        {
            Directory.CreateDirectory(paths.Downloads);
            string name = Files.SafeRelative(offer.Manifest.PackageName);
            if (name == null || name.Contains("/")) throw new UpdateException(Lang.T("err_package", offer.Manifest.PackageName));
            string done = Path.Combine(paths.Downloads, name), part = done + ".part";
            if (File.Exists(done) && new FileInfo(done).Length == offer.Manifest.PackageSize && Files.Sha256(done) == offer.Manifest.PackageSha256) return done;
            if (File.Exists(done)) File.Delete(done);
            for (int attempt = 0; ; ++attempt)
            {
                long have = File.Exists(part) ? new FileInfo(part).Length : 0;
                if (have > offer.Manifest.PackageSize) { File.Delete(part); have = 0; }
                try
                {
                    if (have < offer.Manifest.PackageSize) Fetch(offer, part, have, cancel);
                }
                catch (WebException e)
                {
                    if (cancel.IsCancellationRequested) throw new OperationCanceledException();
                    Log.Write("download interrupted at " + (File.Exists(part) ? new FileInfo(part).Length : 0) + " bytes: " + e.Message);
                    if (attempt >= 2) throw new UpdateException(Lang.T("err_download", e.Message));
                    Progress(Lang.T("resuming"), -1);
                    Thread.Sleep(1000);
                    continue;
                }
                catch (IOException e)
                {
                    Log.Write("download interrupted: " + e.Message);
                    if (attempt >= 2) throw new UpdateException(Lang.T("err_download", e.Message));
                    Progress(Lang.T("resuming"), -1);
                    continue;
                }
                Progress(Lang.T("verifying"), -1);
                if (new FileInfo(part).Length == offer.Manifest.PackageSize && Files.Sha256(part) == offer.Manifest.PackageSha256)
                {
                    File.Move(part, done);
                    return done;
                }
                Log.Write("downloaded package does not match its SHA-256; deleted");
                File.Delete(part);
                if (attempt >= 1) throw new UpdateException(Lang.T("err_hash", offer.Manifest.PackageName));
            }
        }

        void Fetch(UpdateOffer offer, string part, long have, CancellationToken cancel)
        {
            var req = Request(offer.PackageUrl, 30000);
            if (have > 0) req.AddRange(have);
            using (var resp = (HttpWebResponse)req.GetResponse())
            {
                bool partial = resp.StatusCode == HttpStatusCode.PartialContent;
                if (have > 0 && !partial) have = 0;  // the server sends everything again
                using (var s = resp.GetResponseStream())
                using (var f = new FileStream(part, have > 0 ? FileMode.Append : FileMode.Create, FileAccess.Write))
                {
                    var buf = new byte[1 << 16];
                    long got = have, last = 0;
                    int n;
                    while ((n = s.Read(buf, 0, buf.Length)) > 0)
                    {
                        if (cancel.IsCancellationRequested) throw new OperationCanceledException();
                        f.Write(buf, 0, n);
                        got += n;
                        if (got > offer.Manifest.PackageSize) throw new IOException("more bytes than announced");
                        if (got - last > (1 << 19) || got == offer.Manifest.PackageSize)
                        {
                            last = got;
                            Progress(Lang.T("downloading", offer.Version, got / 1048576.0, offer.Manifest.PackageSize / 1048576.0), (double)got / offer.Manifest.PackageSize);
                        }
                    }
                    if (got != offer.Manifest.PackageSize) throw new IOException("connection closed at " + got + " of " + offer.Manifest.PackageSize + " bytes");
                }
            }
        }
    }

    // Puts a verified package in place, or leaves everything as it was.
    sealed class Installer
    {
        readonly Paths paths;
        public Action<string, double> Progress = delegate { };

        public Installer(Paths p) { paths = p; }

        static void Fault(string point)
        {
            // Certification only: T5_TEST_FAIL=<point> makes the install fail there, to prove the way back.
            if (Environment.GetEnvironmentVariable("T5_TEST_FAIL") == point) throw new UpdateException("test failure at " + point);
        }

        // Unpacks app/<version>/ of the package into app/<version>.staging and checks every file. Returns the staging folder.
        public string Stage(string zipPath, ReleaseManifest m)
        {
            string v = m.Version, prefix = "app/" + v + "/";
            string staging = paths.Version(v) + ".staging";
            Files.DeleteTree(staging);
            Directory.CreateDirectory(staging);
            try
            {
                Unpack(zipPath, m, prefix, staging);
            }
            catch
            {
                // Nothing half-unpacked stays behind: the version in use is untouched and the next attempt starts clean.
                try { Files.DeleteTree(staging); } catch (IOException) { } catch (UnauthorizedAccessException) { }
                throw;
            }
            return staging;
        }

        void Unpack(string zipPath, ReleaseManifest m, string prefix, string staging)
        {
            string v = m.Version;
            using (var zip = ZipFile.OpenRead(zipPath))
            {
                var jsonEntry = zip.GetEntry(prefix + "files.json");
                var sigEntry = zip.GetEntry(prefix + "files.json.sig");
                if (jsonEntry == null || sigEntry == null) throw new UpdateException(Lang.T("err_package", prefix + "files.json"));
                byte[] json = ReadAll(jsonEntry, 4 << 20);
                string sig = Encoding.ASCII.GetString(ReadAll(sigEntry, 4096));
                if (Files.Sha256(json) != m.FilesSha256 || !Signature.Verify(json, sig, BuildInfo.PublicKey)) throw new UpdateException(Lang.T("err_signature"));
                var list = FileList.Parse(json);
                if (list.Product != BuildInfo.Product || list.Version != v) throw new UpdateException(Lang.T("err_signature"));
                var wanted = new HashSet<string>(list.Files.Select(e => e.Path), StringComparer.OrdinalIgnoreCase) { prefix + "files.json", prefix + "files.json.sig" };
                int count = 0;
                foreach (var e in zip.Entries)
                {
                    if (e.FullName.EndsWith("/")) continue;
                    string rel = Files.SafeRelative(e.FullName);
                    if (rel == null || !wanted.Contains(rel)) throw new UpdateException(Lang.T("err_package", e.FullName));
                    if (!rel.StartsWith(prefix, StringComparison.OrdinalIgnoreCase)) continue;  // the copy of the launcher for a first install
                    string to = Path.Combine(staging, rel.Substring(prefix.Length).Replace('/', Path.DirectorySeparatorChar));
                    Directory.CreateDirectory(Path.GetDirectoryName(to));
                    e.ExtractToFile(to, false);
                    if (++count % 200 == 0) Progress(Lang.T("installing", v), -1);
                }
                Fault("extract");
                foreach (var f in list.Files.Where(f => f.Path.StartsWith(prefix, StringComparison.OrdinalIgnoreCase)))
                {
                    string at = Path.Combine(staging, f.Path.Substring(prefix.Length).Replace('/', Path.DirectorySeparatorChar));
                    if (!File.Exists(at) || new FileInfo(at).Length != f.Size || Files.Sha256(at) != f.Sha256) throw new UpdateException(Lang.T("err_hash", f.Path));
                }
            }
        }

        static byte[] ReadAll(ZipArchiveEntry e, int limit)
        {
            if (e.Length > limit) throw new UpdateException(Lang.T("err_package", e.FullName));
            using (var s = e.Open())
            using (var m = new MemoryStream())
            {
                s.CopyTo(m);
                return m.ToArray();
            }
        }

        // The staged version, generated, becomes app/<version> and the version in use. Old versions beyond the one
        // before are removed. Returns true when the launcher in the install folder must be replaced (restart).
        public bool Commit(string staging, string version, State state)
        {
            Fault("commit");
            string final = paths.Version(version);
            string aside = final + ".old";
            Files.DeleteTree(aside);
            if (Directory.Exists(final)) Directory.Move(final, aside);
            try
            {
                Directory.Move(staging, final);
                Fault("switch");
                string before = state.Current;
                state.Previous = before == version ? state.Previous : before;
                state.Current = version;
                state.Save();
            }
            catch
            {
                if (Directory.Exists(final) && !Directory.Exists(staging)) Directory.Move(final, staging);
                if (Directory.Exists(aside)) Directory.Move(aside, final);
                throw;
            }
            Files.DeleteTree(aside);
            Prune(state);
            return NeedsLauncherSwap(version);
        }

        public void Prune(State state)
        {
            if (!Directory.Exists(paths.App)) return;
            foreach (var d in Directory.GetDirectories(paths.App))
            {
                string n = Path.GetFileName(d);
                if (n == state.Current || n == state.Previous) continue;
                SemVer ignored;
                if (SemVer.TryParse(n, out ignored) || n.EndsWith(".staging") || n.EndsWith(".old"))
                    try { Files.DeleteTree(d); } catch (IOException) { } catch (UnauthorizedAccessException) { }
            }
        }

        public bool NeedsLauncherSwap(string version)
        {
            string copy = Path.Combine(paths.Version(version), "Tekken5Launcher.exe");
            return File.Exists(copy) && (!File.Exists(paths.RootLauncher) || Files.Sha256(copy) != Files.Sha256(paths.RootLauncher));
        }

        // Windows lets a running program be renamed, not overwritten: rename it aside, copy the new one, and undo the
        // rename if the copy fails. The old file is deleted by the next start.
        public void SwapLauncher(string version)
        {
            string copy = Path.Combine(paths.Version(version), "Tekken5Launcher.exe");
            string root = paths.RootLauncher, old = root + ".old";
            if (File.Exists(old)) File.Delete(old);
            bool moved = false;
            try
            {
                if (File.Exists(root)) { File.Move(root, old); moved = true; }
                File.Copy(copy, root);
            }
            catch
            {
                if (moved && !File.Exists(root)) File.Move(old, root);
                throw;
            }
        }

        // Back to the version before. The current one stays installed as the new "previous".
        public bool Rollback(State state)
        {
            if (string.IsNullOrEmpty(state.Previous) || !Directory.Exists(paths.Version(state.Previous))) return false;
            string now = state.Current;
            state.Current = state.Previous;
            state.Previous = now;
            state.Save();
            return true;
        }

        // Leftovers of an install that stopped half-way: the version in use never depends on them.
        public void CleanUp()
        {
            try
            {
                if (File.Exists(paths.RootLauncher + ".old")) File.Delete(paths.RootLauncher + ".old");
                if (Directory.Exists(paths.App))
                    foreach (var d in Directory.GetDirectories(paths.App))
                        if (d.EndsWith(".staging") || d.EndsWith(".old")) Files.DeleteTree(d);
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }
    }
}
