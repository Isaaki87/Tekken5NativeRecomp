// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// An IronNet room as the launcher sees it: the game started with --online, orders written to its standard input and news read from its
// standard output (host/play/online.hpp). The launcher has no network code, and the invitation is never on a command line nor in the log.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Text;

namespace T5Launcher
{
    sealed class OnlineRoom
    {
        public readonly bool Host;
        public bool Quick, Auto;  // Quick: looks for anybody. Auto: a room that begins by itself when somebody enters
        public Edition Of;
        public string Server = "";  // as in Neighbours
        public int Players, Seeking;
        public bool Seen, Open_, Listed;  // on the local network; whoever sees it may enter; and it is in the list of the meeting server
        public string Code = "", State = "opening", End = "";  // State: opening, router, waiting, calling, seeking, found, joined, begin, loading, ready
        public string Rival = "", Session = "";  // what the other is called; the number both records have
        public OnlineLog Record;
        public string Where = "";  // here (the same PC), near (a local or virtual network), far
        public double Ping = -1, Jitter, Loss;
        public int Answers, Delay, Late;  // Delay: as it would be played now, or is being played
        public bool Rollback;  // it would be played, or is being played, with corrections and not only waiting
        public static readonly string[] Methods = { "delay", "adaptive", "rollback" };
        public int Exit;
        public event Action Changed, Ended;
        Process game;

        public OnlineRoom(bool host) { Host = host; }

        public bool Known { get { return Ping >= 0; } }
        public bool Joined { get { return State == "joined"; } }
        public bool Playing { get { return State == "begin" || State == "loading" || State == "ready"; } }
        // 0 good, 1 irregular, 2 bad
        public int Quality { get { return Loss > 5 || Jitter > 25 || Late >= 10 ? 2 : Loss > 1 || Jitter > 10 || Late >= 2 ? 1 : 0; } }

        public static string Orders(string first, IDictionary<string, string> want)
        {
            var b = new StringBuilder(first);
            foreach (var x in want) b.Append(x.Key).Append('=').Append(x.Value.Replace("\r", " ").Replace("\n", " ")).Append('\n');
            return b.Append("go\n").ToString();
        }

        public void Open(ProcessStartInfo psi, IDictionary<string, string> want)
        {
            psi.UseShellExecute = false;
            psi.RedirectStandardInput = psi.RedirectStandardOutput = psi.RedirectStandardError = true;
            psi.StandardOutputEncoding = psi.StandardErrorEncoding = Encoding.UTF8;
            game = new Process { StartInfo = psi, EnableRaisingEvents = true };
            game.ErrorDataReceived += (s, e) => { if (e.Data != null && Record != null) Record.Said(e.Data); };
            game.OutputDataReceived += (s, e) =>
            {
                if (e.Data != null && Record != null) Record.Said(e.Data);
                if (e.Data == null)  // nothing more will come
                {
                    Exit = game.WaitForExit(20000) ? game.ExitCode : -1;  // with a limit: without one it would wait for this very call
                    if (Record != null) { Record.Line("the game ended with " + Exit); if (Session == "" && (End == "cancelled" || End == "left")) Record.Discard(); else Record.Dispose(); }
                    if (Ended != null) Ended();
                }
                else if (Hear(e.Data) && Changed != null) Changed();
            };
            game.Start();
            Write(game, "role=" + (Quick ? "quick" : Host ? "host" : "guest") + "\n", want);
            game.BeginOutputReadLine();
            game.BeginErrorReadLine();
        }

        public static void Write(Process game, string first, IDictionary<string, string> want) { Say(game, Orders(first, want)); }
        void Say(string text) { Say(game, text); }
        static void Say(Process game, string text)
        {
            try { var b = Encoding.UTF8.GetBytes(text); game.StandardInput.BaseStream.Write(b, 0, b.Length); game.StandardInput.BaseStream.Flush(); }
            catch (IOException) { }  // it has just ended: Ended comes next
            catch (InvalidOperationException) { }
        }

        public void Start() { Say("start\n"); }
        public void SetDelay(int frames) { Say("delay=" + frames + "\n"); }
        public void Cancel() { Say("cancel\n"); }
        // For the one of two that is not going to be played, also if its game had just begun.
        public void Drop()
        {
            if (!Playing) { Cancel(); return; }
            try { game.Kill(); } catch (InvalidOperationException) { } catch (System.ComponentModel.Win32Exception) { }
        }

        static double Number(string s) { double v; return double.TryParse(s, NumberStyles.Float, CultureInfo.InvariantCulture, out v) ? v : 0; }

        // One line of news. false: nothing the window shows.
        public bool Hear(string line)
        {
            if (!line.StartsWith("@", StringComparison.Ordinal)) return false;
            var w = line.Substring(1).Split(' ');
            switch (w[0])
            {
                case "code": Code = w.Length > 1 ? w[1] : ""; return true;
                case "session": Session = w.Length > 1 ? w[1] : ""; if (Record != null) Record.Name(Session); return false;
                case "name": Rival = string.Join(" ", w, 1, w.Length - 1); return true;
                case "joined": State = "joined"; Where = w.Length > 1 ? w[1] : "far"; return true;
                case "begin": State = "begin"; if (w.Length > 1) Delay = (int)Number(w[1]); return true;
                case "router": case "router_ok": case "router_no": case "waiting": case "calling": case "seeking": case "found": case "loading": case "ready": State = w[0]; if (w[0] == "seeking" || w[0] == "waiting") { Rival = ""; Ping = -1; Delay = Answers = 0; } return true;
                case "server": Meeting.Hear(w, out Server, out Players, out Seeking); return true;
                case "end": End = string.Join("_", w, 1, w.Length - 1); return true;
                case "method": Rollback = w.Length > 1 && w[1] == "rollback"; if (w.Length > 2) Delay = (int)Number(w[2]); return true;
                case "line": case "play":
                    if (w.Length < 6) return false;
                    Ping = Number(w[1]); Jitter = Number(w[2]); Loss = Number(w[3]); Answers = (int)Number(w[4]); Delay = (int)Number(w[5]);
                    Late = w.Length > 6 ? (int)Number(w[6]) : 0;
                    return true;
                default: return false;
            }
        }
    }
}
