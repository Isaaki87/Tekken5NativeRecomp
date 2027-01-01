// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// A file for each online session, written by itself on both computers: which versions, which PC, which network, and everything the game says
// with its time. The two of a session have the same number in their name (tools/ironnet_compare.py puts them side by side). It has no code,
// no address, no player's name and no folder of this PC.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net.NetworkInformation;
using System.Text;
using System.Windows.Forms;
using IronLauncher;

namespace T5Launcher
{
    sealed class OnlineLog : IDisposable
    {
        const int Keep = 40;
        public string File { get; private set; }
        readonly string folder, role;
        readonly object gate = new object();
        readonly Stopwatch clock = Stopwatch.StartNew();
        readonly Func<string, string> clean;
        StreamWriter to;

        public OnlineLog(string folder, string role, Func<string, string> clean)
        {
            this.folder = folder;
            this.role = role;
            this.clean = clean;
            Directory.CreateDirectory(folder);
            foreach (var old in new DirectoryInfo(folder).GetFiles("ironnet-*.txt").OrderByDescending(f => f.LastWriteTimeUtc).Skip(Keep - 1)) try { old.Delete(); } catch (IOException) { } catch (UnauthorizedAccessException) { }
            var when = DateTime.Now;
            do  // a quick match with two discs opens two in the same second
            {
                File = Path.Combine(folder, "ironnet-" + when.ToString("yyyyMMdd-HHmmss", CultureInfo.InvariantCulture) + "-" + role + ".txt");
                when = when.AddSeconds(1);
            } while (System.IO.File.Exists(File));
            to = new StreamWriter(new FileStream(File, FileMode.CreateNew, FileAccess.Write, FileShare.Read | FileShare.Delete), new UTF8Encoding(true)) { AutoFlush = true };
        }

        public void Line(string text)
        {
            lock (gate)
                if (to != null)
                    try { to.WriteLine((clock.Elapsed.TotalSeconds.ToString("0.000", CultureInfo.InvariantCulture)).PadLeft(9) + "  " + clean(text)); }
                    catch (IOException) { to = null; }  // the disk is full or gone: the match goes on
        }

        // What the game says, without what identifies anybody.
        public void Said(string line)
        {
            if (line.StartsWith("@code", StringComparison.Ordinal) || line.StartsWith("@name", StringComparison.Ordinal) || line.StartsWith("[net] name", StringComparison.Ordinal)) return;
            Line(line);
        }

        public void Dispose()
        {
            lock (gate) { if (to != null) try { to.Dispose(); } catch (IOException) { } to = null; }
        }

        // Nobody was met: there is nothing to tell.
        public void Discard()
        {
            Dispose();
            try { System.IO.File.Delete(File); } catch (IOException) { } catch (UnauthorizedAccessException) { }
        }

        // The number of the session is known after the file is open.
        public void Name(string session)
        {
            if (session.Length != 8 || !session.All(Uri.IsHexDigit)) return;
            string with = Path.Combine(folder, Path.GetFileName(File).Replace("-" + role + ".txt", "-" + session + "-" + role + ".txt"));
            try { System.IO.File.Move(File, with); File = with; }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }

        public static IEnumerable<string> About(App app, Edition e, IDictionary<string, string> settings)
        {
            yield return "launcher " + BuildInfo.Version + " (" + BuildInfo.Channel + "); game version " + app.S.Current + "; " + e.Serial;
            yield return "windows " + Environment.OSVersion.Version;
            Machine m = null;
            try { m = Machine.Read("{}"); } catch (Exception x) { Log.Write("online log: " + x.Message); }
            if (m != null)
            {
                yield return "processor " + m.Cpu + "; " + m.Cores + " cores, " + m.Threads + " threads; " + m.Simd;
                yield return "memory " + (m.Memory >> 20) + " MB; screen " + m.Width + "x" + m.Height + " at " + m.Refresh + " Hz";
            }
            var power = SystemInformation.PowerStatus;
            yield return "power " + (power.PowerLineStatus == PowerLineStatus.Online ? "plugged in" : power.PowerLineStatus == PowerLineStatus.Offline ? "battery, " + (int)(power.BatteryLifePercent * 100) + " %" : "unknown");
            foreach (var n in Networks()) yield return n;
            foreach (var s in settings) yield return "setting " + s.Key + " = " + s.Value;
        }

        // Cable or wireless, and its speed; not its name nor its address.
        static IEnumerable<string> Networks()
        {
            NetworkInterface[] all;
            try { all = NetworkInterface.GetAllNetworkInterfaces(); }
            catch (NetworkInformationException) { return new string[0]; }
            return all.Where(n => n.OperationalStatus == OperationalStatus.Up && n.NetworkInterfaceType != NetworkInterfaceType.Loopback && n.NetworkInterfaceType != NetworkInterfaceType.Tunnel && n.GetIPProperties().UnicastAddresses.Any(u => u.Address.AddressFamily == System.Net.Sockets.AddressFamily.InterNetwork))
                .Select(n => "network " + (n.NetworkInterfaceType == NetworkInterfaceType.Wireless80211 ? "wireless" : n.NetworkInterfaceType == NetworkInterfaceType.Ethernet ? "cable or virtual" : n.NetworkInterfaceType.ToString()) + ", " + (n.Speed / 1000000) + " Mbit/s" + (n.GetIPProperties().GatewayAddresses.Count > 0 ? ", with a way out" : "")).ToArray();
        }
    }
}
