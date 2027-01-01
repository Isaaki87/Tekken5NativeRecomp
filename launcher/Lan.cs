// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Who is on the local network, as the game tells it (--lan, ironnet/directory/nearby.hpp): the launcher has no network code of its own. It looks only
// while the Online page is open. And the invitations: a link of its own (t5ironnet://join/CODE) that carries the same code as always.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Pipes;
using System.Linq;
using System.Security.AccessControl;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using Microsoft.Win32;

namespace T5Launcher
{
    sealed class Neighbour
    {
        public string Id, Place, Edition, Match, Where, Code = "", Version = "", Name = "", Mark = "";  // Place: open, closed, full, playing, player, seeking. Match: none, or why not. Where: here, near, far
        public double Ping = -1;
        public bool Room { get { return Place != "player" && Place != "seeking"; } }
        // 0 good, 1 normal, 2 weak; -1: not known
        public int Quality { get { return Meeting.Quality(Ping); } }
        public bool Fits { get { return Match == "none"; } }
        public bool CanEnter { get { return Place == "open" && Fits && Code != ""; } }
    }

    sealed class Neighbours
    {
        public List<Neighbour> All = new List<Neighbour>();
        public bool Looking { get { return game != null; } }
        public bool Failed;
        public string Server = "";  // the meeting server: "" none, calling, in, wait, full, version, down
        public int Players, Seeking;
        public event Action Changed;
        readonly List<Neighbour> next = new List<Neighbour>();
        Process game;

        public void Start(ProcessStartInfo psi, IDictionary<string, string> want)
        {
            Stop();
            psi.UseShellExecute = false;
            psi.CreateNoWindow = true;
            psi.RedirectStandardInput = psi.RedirectStandardOutput = true;
            psi.StandardOutputEncoding = Encoding.UTF8;
            var p = new Process { StartInfo = psi };
            p.OutputDataReceived += (s, e) =>
            {
                if (game != p) return;
                if (e.Data == null) { Failed = true; All = new List<Neighbour>(); if (Changed != null) Changed(); return; }  // it has ended by itself
                if (Hear(e.Data) && Changed != null) Changed();
            };
            p.Start();
            game = p;
            OnlineRoom.Write(p, "", want);
            p.BeginOutputReadLine();
        }

        // Closing its side is enough: it ends by itself, and also if the launcher disappears.
        public void Stop()
        {
            var p = game;
            game = null;
            Failed = false;
            Server = "";
            Players = Seeking = 0;
            All = new List<Neighbour>();
            next.Clear();
            if (p == null) return;
            try { p.StandardInput.BaseStream.Close(); } catch (IOException) { } catch (InvalidOperationException) { }
            Task.Run(() => { try { if (!p.WaitForExit(3000)) p.Kill(); } catch (InvalidOperationException) { } catch (System.ComponentModel.Win32Exception) { } finally { p.Dispose(); } });
        }

        // One line. true: there is a new list.
        public bool Hear(string line)
        {
            var w = line.Split(new[] { ' ' }, 11);
            if (w[0] == "@end") { Failed = true; return true; }
            if (w[0] == "@found" && w.Length == 11 && next.Count < 96)
            {
                double ping;
                if (!double.TryParse(w[5], NumberStyles.Float, CultureInfo.InvariantCulture, out ping)) ping = -1;
                next.Add(new Neighbour { Id = w[1], Place = w[2], Edition = w[3], Match = w[4], Ping = ping, Where = w[6], Code = w[7] == "-" ? "" : w[7], Version = w[8] == "-" ? "" : w[8], Mark = w[9] == "-" ? "" : w[9], Name = w[10] });
                return false;
            }
            if (w[0] == "@server") { Meeting.Hear(w, out Server, out Players, out Seeking); return false; }
            if (w[0] != "@list") return false;
            All = next.ToList();
            next.Clear();
            return true;
        }

        // What decides the lines of the page; the ping only changes their text.
        public string Shape { get { return Failed + "|" + Server + "|" + string.Join("|", All.Select(x => x.Id + x.Place + x.Match + x.Name)); } }
    }

    // IronNet Directory (server/): where this launcher meets players who are not on its network. One line says where it is and who it is.
    static class Meeting
    {
        public const string Default = "";  // the project's own, when there is one

        public static bool Valid(string line) { return line.Length < 300 && Regex.IsMatch(line, @"^[A-Za-z0-9.\-]{1,200}(:\d{1,5})?/[0-9A-Za-z\-]{55,70}$"); }
        public static string Host(string line) { return line.Split('/')[0].Split(':')[0]; }

        // Without numbers: what a fight is going to feel like.
        public static int Quality(double ping) { return ping < 0 ? -1 : ping < 70 ? 0 : ping < 130 ? 1 : 2; }

        public static void Hear(string[] w, out string state, out int players, out int seeking)
        {
            state = w.Length > 1 ? w[1] : "";
            players = seeking = 0;
            if (w.Length > 3) { int.TryParse(w[2], out players); int.TryParse(w[3], out seeking); }
        }

        // Who this player is for a meeting server: a number made here, closed by Windows for this user. It has nothing of the person nor of the PC.
        public static string Me(string file)
        {
            var extra = Encoding.ASCII.GetBytes("T5 IronNet player");
            byte[] me = null;
            try { if (File.Exists(file)) me = ProtectedData.Unprotect(File.ReadAllBytes(file), extra, DataProtectionScope.CurrentUser); }
            catch (CryptographicException) { }  // of another user or another PC
            if (me == null || me.Length != 32)
            {
                me = new byte[32];
                using (var r = RandomNumberGenerator.Create()) r.GetBytes(me);
                File.WriteAllBytes(file, ProtectedData.Protect(me, extra, DataProtectionScope.CurrentUser));
            }
            return string.Concat(me.Select(b => b.ToString("x2", CultureInfo.InvariantCulture)));
        }
    }

    static class Invitation
    {
        public const string Scheme = "t5ironnet";
        const string Classes = @"Software\Classes\" + Scheme;

        public static string Link(string code) { return Scheme + "://join/" + code; }

        // The code in what was pasted: the code alone, the link, or a message with the link in it. "" when there is none.
        public static string Code(string text)
        {
            text = (text ?? "").Trim();
            if (text.Length > 4000) return "";
            var m = Regex.Match(text, Scheme + @"://join/([0-9A-Za-z\-]{26,140})", RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
            if (m.Success) return m.Groups[1].Value.ToUpperInvariant().Trim('-');
            m = Regex.Match(text, @"(?<![0-9A-Za-z\-])[0-9A-Za-z]{5}(-[0-9A-Za-z]{5}){5,20}(-[0-9A-Za-z]{1,4})?(?![0-9A-Za-z\-])", RegexOptions.CultureInvariant);
            if (m.Success) return m.Value.ToUpperInvariant();
            return Regex.IsMatch(text, @"^[0-9A-Za-z\-\s]{26,160}$") ? Regex.Replace(text, @"\s", "").ToUpperInvariant() : "";
        }

        // The edition it was made with, written in its second byte. null: it cannot be read; the game says what is wrong with it.
        public static Edition EditionOf(string code)
        {
            const string letters = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
            var v = code.Replace("-", "").ToUpperInvariant().Replace('O', '0').Replace('I', '1').Replace('L', '1').Take(3).Select(c => letters.IndexOf(c)).ToArray();
            if (v.Length < 3 || v.Any(x => x < 0)) return null;
            int e = ((v[0] << 10 | v[1] << 5 | v[2]) >> 3) & 15;  // bits 8 to 11 of the 15 these letters have
            return e == 1 ? Edition.Pal : e == 2 ? Edition.Us : null;
        }

        static string Command(string exe) { return "\"" + exe + "\" --invite \"%1\""; }

        // For this user of Windows only. It is undone in the same place, and another copy's is left alone.
        public static bool Registered(string exe)
        {
            using (var k = Registry.CurrentUser.OpenSubKey(Classes + @"\shell\open\command")) return k != null && string.Equals(k.GetValue(null) as string, Command(exe), StringComparison.OrdinalIgnoreCase);
        }
        public static void Register(string exe)
        {
            using (var k = Registry.CurrentUser.CreateSubKey(Classes)) { k.SetValue(null, "URL:Tekken 5 Native Recomp"); k.SetValue("URL Protocol", ""); }
            using (var k = Registry.CurrentUser.CreateSubKey(Classes + @"\DefaultIcon")) k.SetValue(null, "\"" + exe + "\",0");
            using (var k = Registry.CurrentUser.CreateSubKey(Classes + @"\shell\open\command")) k.SetValue(null, Command(exe));
        }
        public static void Unregister(string exe) { if (Registered(exe)) Registry.CurrentUser.DeleteSubKeyTree(Classes, false); }

        // A link opened while there is already a launcher goes to that one. Only this user of Windows can write in it.
        static string Pipe() { return "T5NativeRecomp-invite-" + WindowsIdentity.GetCurrent().User.Value; }

        public static void Listen(Action<string> heard)
        {
            Task.Run(async () =>
            {
                var who = new PipeSecurity();
                who.AddAccessRule(new PipeAccessRule(WindowsIdentity.GetCurrent().User, PipeAccessRights.FullControl, AccessControlType.Allow));
                try
                {
                    for (;;)
                        using (var p = new NamedPipeServerStream(Pipe(), PipeDirection.In, 1, PipeTransmissionMode.Byte, PipeOptions.Asynchronous, 512, 0, who))
                        {
                            await p.WaitForConnectionAsync();
                            var b = new byte[512];
                            int n = 0;
                            try
                            {
                                for (int k; n < b.Length; n += k)
                                {
                                    var read = p.ReadAsync(b, n, b.Length - n);
                                    if (await Task.WhenAny(read, Task.Delay(2000)) != read || (k = read.Result) == 0) break;
                                }
                            }
                            catch (IOException) { }
                            catch (AggregateException) { }
                            heard(Code(Encoding.ASCII.GetString(b, 0, n)));
                        }
                }
                catch (IOException) { }  // another launcher already has it
                catch (UnauthorizedAccessException) { }
            });
        }

        public static bool Hand(string code)
        {
            try
            {
                using (var p = new NamedPipeClientStream(".", Pipe(), PipeDirection.Out))
                {
                    p.Connect(400);
                    var b = Encoding.ASCII.GetBytes(code == "" ? "-" : Link(code));
                    p.Write(b, 0, b.Length);
                    p.Flush();
                    return true;
                }
            }
            catch (TimeoutException) { return false; }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }
    }
}
