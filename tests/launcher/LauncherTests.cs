// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The launcher's parts without its window: IronAdvisor's decisions with a pretended game that is slow, hangs or dies;
// the settings file of old and new installs; the memory card's copies; the texts. Built and run by run_launcher_tests.py.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using IronLauncher;

namespace T5Launcher
{
    // A "game" whose tests take what the table says. ms(job): time of every VBlank; code: exit code; hang: never ends.
    sealed class Pretend : IBenchTarget
    {
        public Func<BenchJob, double> Ms = j => 5, Gpu = j => 1, Late = j => 0;
        public Func<BenchJob, int> Code = j => 0;
        public Func<BenchJob, bool> Hang = j => false;
        public double Budget { get { return 1000.0 / 60; } }

        public ProcessStartInfo Command(BenchJob j)
        {
            Directory.CreateDirectory(j.Folder);
            if (j.Prepare && Code(j) == 0 && !Hang(j)) File.WriteAllText(j.StateFile, "scene");
            string exe = System.Reflection.Assembly.GetExecutingAssembly().Location;
            return new ProcessStartInfo(exe, Hang(j) ? "--child hang" : "--child " + Code(j)) { UseShellExecute = false, CreateNoWindow = true };
        }

        public void Read(BenchJob j, BenchResult r)
        {
            if (j.Prepare) return;
            r.Frames = j.Frames;
            r.Mean = r.P95 = r.P99 = Ms(j);
            r.Gpu = Gpu(j);
            r.LateShare = Late(j);
            r.Margin = Advisor.MarginOf(Enumerable.Repeat(Ms(j), j.Frames).ToList(), Budget, r.Gpu, 12);
        }
    }

    static class LauncherTests
    {
        static int passed, failed;
        static string work;

        static void Check(bool ok, string what)
        {
            if (ok) ++passed; else { ++failed; Console.WriteLine("FAIL " + what); }
        }

        static Machine Pc(params string[] apis)
        {
            var m = new Machine { Height = 2160 };
            foreach (var a in apis) m.Apis.Add(new ApiInfo { Api = a, Usable = true, Adapter = "card" });
            return m;
        }

        static Recommendation Advise(Pretend p, Machine m, out List<BenchResult> results, double limit = 90)
        {
            var a = new Advisor(p, m, Path.Combine(work, "advisor")) { Limit = TimeSpan.FromSeconds(limit) };
            var r = a.Run(CancellationToken.None);
            results = a.Results;
            return r;
        }

        static void AdvisorCases()
        {
            List<BenchResult> all;
            var three = new[] { "vulkan", "d3d12", "d3d11" };
            var r = Advise(new Pretend(), Pc(three), out all);
            Check(r.Api == "auto" && r.Scale == "2" && r.Filter == "fsr" && r.Smooth && r.NativeOutput, "a fast PC: automatic, x2, FSR");
            r = Advise(new Pretend { Ms = j => j.Filter == "fsr" ? 11 : 9 }, Pc(three), out all);
            Check(r.Scale == "2" && r.Filter == "bilinear", "FSR without margin: bilinear");
            r = Advise(new Pretend { Ms = j => j.Api == "d3d11" ? 9 : 13 }, Pc(three), out all);
            Check(r.Api == "d3d11", "DirectX 11 clearly better: DirectX 11");
            r = Advise(new Pretend { Ms = j => j.Api == "d3d11" ? 9 : 9.5 }, Pc(three), out all);
            Check(r.Api == "auto", "a tie: the renderer's own order");
            r = Advise(new Pretend { Ms = j => j.Scale == "2" ? 16 : j.Scale == "1.5" ? 12 : 8 }, Pc(three), out all);
            Check(r.Scale == "1.5" && r.Filter == "bilinear", "x2 does not fit: x1.5");
            r = Advise(new Pretend { Ms = j => 21 }, Pc(three), out all);
            Check(r.Scale == "1" && r.Filter == "bilinear" && !r.Smooth && !r.NativeOutput && r.Measured, "a slow PC: x1, bilinear, 1080, and says so");
            r = Advise(new Pretend { Ms = j => 6, Gpu = j => j.Scale == "2" ? 15 : j.Scale == "1.5" ? 12 : 6 }, Pc(three), out all);
            Check(r.Scale == "1.5", "the graphics card's own time counts");
            r = Advise(new Pretend { Ms = j => 6, Late = j => j.Scale == "2" ? 0.2 : 0 }, Pc(three), out all);
            Check(r.Scale == "1", "late at the game's own speed: back to x1");
            r = Advise(new Pretend { Code = j => j.Api == "vulkan" ? unchecked((int)0xC0000005) : 0 }, Pc(three), out all);
            Check(r.Api == "d3d12" && all[0].Outcome == Outcome.Crashed && all[0].Detail == "0xC0000005", "Vulkan dies on the way: DirectX 12");
            r = Advise(new Pretend { Code = j => j.Api == "vulkan" && !j.Prepare ? unchecked((int)0xC0000005) : 0 }, Pc(three), out all);
            Check(r.Api == "d3d12", "Vulkan dies in its test: DirectX 12");
            r = Advise(new Pretend { Hang = j => j.Api == "vulkan" }, Pc(three), out all, 14);
            Check(all[0].Outcome == Outcome.TimedOut, "a hang ends with its time");
            r = Advise(new Pretend { Code = j => 3 }, Pc(three), out all);
            Check(!r.Measured && r.Api == "auto" && r.Scale == "2", "nothing works: from capabilities");
            r = Advise(new Pretend(), Pc("d3d11"), out all);
            Check(r.Api == "auto", "only DirectX 11: automatic is DirectX 11");
            r = Advise(new Pretend(), Pc(), out all);
            Check(!r.Measured && r.Scale == "1", "no usable card: x1");
            var cancel = new CancellationTokenSource();
            cancel.CancelAfter(300);
            try { new Advisor(new Pretend { Hang = j => true }, Pc(three), Path.Combine(work, "advisor")).Run(cancel.Token); Check(false, "cancel"); }
            catch (OperationCanceledException) { Check(true, "cancel"); }
            Thread.Sleep(200);
            Check(Process.GetProcessesByName(Process.GetCurrentProcess().ProcessName).Length == 1, "no test is left running");
            // Slow VBlanks between quick ones wait in the queue; a slow stretch does not.
            var saw = Enumerable.Range(0, 400).Select(i => i % 2 == 0 ? 20.0 : 4.0).ToList();
            Check(Math.Abs(Advisor.MarginOf(saw, 16.667, 1, 12) - 16.667 / 12) < 0.01, "margin of a saw");
            for (int i = 200; i < 230; ++i) saw[i] = 20;
            Check(Advisor.MarginOf(saw, 16.667, 1, 12) < 0.9, "margin of a slow stretch");
        }

        static Paths Install(string name, string ini)
        {
            var p = new Paths(Path.Combine(work, name));
            Directory.CreateDirectory(p.User);
            if (ini != null) File.WriteAllText(p.GameIni, ini);
            return p;
        }

        static void SettingsCases()
        {
            var p = Install("new", null);
            var g = new GameSettings(p);
            Check(g["upscale"] == "bilinear" && g["scale"] == "2" && g["api"] == "auto", "a new install: bilinear");
            GameSettings.Open(p).Save();
            Check(File.ReadAllText(p.GameIni).Contains("upscale = bilinear"), "a new file says bilinear");
            // v0.1.0: written by its launcher alone, or by the game with all its settings.
            p = Install("old1", "iso = C:\\x.iso\nlanguage = es\n");
            Check(new GameSettings(p)["upscale"] == "fsr", "v0.1.0 without the line keeps FSR");
            var o = GameSettings.Open(p);
            o.Set("iso", "D:\\y.iso");
            o.Save();
            Check(new GameSettings(p)["upscale"] == "fsr", "and still after the disc changes");
            p = Install("old2", "iso = C:\\x.iso\nupscale = lanczos\nscale = 1.5\nkey.p1.cross = 27\n");
            g = new GameSettings(p);
            Check(g["upscale"] == "lanczos" && g["scale"] == "1.5", "v0.1.0 keeps its own");
            g["api"] = "d3d12";
            string text = File.ReadAllText(p.GameIni);
            Check(text.Contains("key.p1.cross = 27") && text.Contains("api = d3d12") && text.Contains("upscale = lanczos"), "a change touches only its line");
        }

        static void CardCases()
        {
            var p = Install("card", null);
            var c = new CardCopies(p);
            Check(!CardCopies.Whole(c.Card) && c.All().Count == 0, "no card, no copies");
            var card = new byte[8650752];
            Encoding.ASCII.GetBytes("Sony PS2 Memory Card Format ").CopyTo(card, 0);
            File.WriteAllBytes(c.Card, card);
            if (!CardCopies.Whole(c.Card)) { Check(false, "a whole card"); return; }
            c.Make();
            Check(c.All().Count == 1, "a copy");
            string n = c.All()[0].Name;
            c.Restore(n);
            Check(c.PendingName == n && File.ReadAllBytes(c.Card).Length == card.Length, "the restore waits for the game");
            c.CancelRestore();
            Check(string.IsNullOrEmpty(c.PendingName), "and can be cancelled");
        }

        // The first sectors of a disc image whose root directory has that program.
        static string Image(string name, string boot, long size)
        {
            string file = Path.Combine(work, name);
            using (var f = File.Create(file))
            {
                var s = new byte[2048];
                s[0] = 1;
                Encoding.ASCII.GetBytes("CD001").CopyTo(s, 1);
                BitConverter.GetBytes(20u).CopyTo(s, 158);
                BitConverter.GetBytes(2048u).CopyTo(s, 166);
                f.Position = 16 * 2048;
                f.Write(s, 0, 2048);
                f.Position = 20 * 2048;
                var d = Encoding.ASCII.GetBytes("....SYSTEM.CNF;1...." + boot + ";1..");
                f.Write(d, 0, d.Length);
                f.SetLength(size);
            }
            return file;
        }

        static void OnlineCases()
        {
            var r = new OnlineRoom(true);
            Check(!r.Hear("[net] something") && !r.Hear("@unknown 1") && !r.Hear("@line 1 2") && r.State == "opening", "what it does not know is not shown");
            Check(r.Hear("@code ABCDE-12345") && r.Code == "ABCDE-12345", "the code");
            Check(r.Hear("@waiting") && r.State == "waiting" && !r.Joined && !r.Known, "waiting");
            Check(r.Hear("@joined far") && r.Joined && r.Where == "far" && Lang.Has("on_here") && Lang.Has("on_near") && Lang.Has("on_far"), "joined");
            Check(r.Hear("@method rollback 2 1") && r.Rollback && r.Delay == 2 && r.Hear("@method delay 3 0") && !r.Rollback && r.Delay == 3, "the method being played");
            Check(OnlineRoom.Methods[0] == "delay" && OnlineRoom.Methods.All(m => Lang.Has("on_method_" + m) && Lang.Has("on_method_" + m + "_help")), "delay is the first and each method is explained");
            Check(r.Hear("@line 48.5 3.2 0.0 30 4") && r.Ping == 48.5 && r.Jitter == 3.2 && r.Answers == 30 && r.Delay == 4 && r.Quality == 0, "the line, with a dot in any language");
            Check(r.Hear("@line 48.5 12 0.0 30 4") && r.Quality == 1 && r.Hear("@line 48.5 12 9 30 4") && r.Quality == 2, "its quality");
            Check(r.Hear("@begin 4") && r.Playing && r.Hear("@loading") && r.Playing && r.Hear("@ready") && r.Playing, "playing");
            Check(r.Hear("@play 48.5 1 0 30 4 12") && r.Late == 12 && r.Quality == 2, "late frames count");
            Check(r.Hear("@end refused edition") && r.End == "refused_edition" && Lang.Has("on_e_" + r.End), "the end");
            foreach (var x in "other_left no_answer lost desync mode code version port address disc script network server server_down refused_protocol refused_engine refused_game refused_edition refused_cheats refused_connection".Split(' ')) Check(Lang.Has("on_e_" + x), "a text for " + x);
            foreach (var x in "opening router router_ok router_no waiting calling seeking found joined begin loading ready".Split(' ')) Check(Lang.Has("on_s_" + x), "a text for the state " + x);
            var real = new OnlineRoom(false);
            var over = new ManualResetEvent(false);
            real.Ended += () => over.Set();
            real.Open(new ProcessStartInfo(System.Reflection.Assembly.GetExecutingAssembly().Location, "--child 7") { CreateNoWindow = true }, new Dictionary<string, string>());
            Check(over.WaitOne(15000) && real.Exit == 7, "the end of the game is noticed");
            var want = new Dictionary<string, string> { { "code", "A\nrole=host\rx" } };
            Check(OnlineRoom.Orders("role=guest\n", want) == "role=guest\ncode=A role=host x\ngo\n", "a pasted code cannot add orders");
        }

        static string CopyOf(string file)  // it is still open to be written
        {
            string to = file + ".copy";
            using (var a = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) using (var b = File.Create(to)) a.CopyTo(b);
            return to;
        }

        static void NearCases()
        {
            const string code = "4804G-R0052-9A500-AAAAA-BBBBB-CCCCC-DDDDD-E";
            var n = new Neighbours();
            Check(!n.Hear("@looking 2") && !n.Hear("@found 00a1 open pal none 3.4 near " + code + " 1.0.0-dev.5 - Ana de Río") && !n.Hear("@found 00a2 player us edition -1.0 here - - - ") && n.All.Count == 0, "the list is not there until it is whole");
            Check(n.Hear("@list 2") && n.All.Count == 2, "the list");
            var a = n.All[0];
            Check(a.Room && a.Fits && a.CanEnter && a.Name == "Ana de Río" && a.Ping == 3.4 && a.Version == "1.0.0-dev.5" && a.Code == code && a.Edition == "pal", "a room");
            Check(!n.All[1].Room && !n.All[1].Fits && !n.All[1].CanEnter && n.All[1].Ping < 0 && n.All[1].Name == "" && n.All[1].Version == "" && n.All[1].Where == "here", "a player");
            string shape = n.Shape;
            n.Hear("@found 00a1 open pal none 9.9 near " + code + " 1.0.0-dev.5 - Ana de Río"); n.Hear("@found 00a2 player us edition 1.0 here - - - "); n.Hear("@list 2");
            Check(n.Shape == shape && n.All[0].Ping == 9.9, "another ping does not draw the page again");
            n.Hear("@found 00a1 full pal none 9.9 near - 1 - Ana"); n.Hear("@list 1");
            Check(n.Shape != shape && !n.All[0].CanEnter, "a full room cannot be entered");
            for (int i = 0; i < 500; ++i) n.Hear("@found " + i + " open pal none 1 near - 1 - x");
            n.Hear("@list 500");
            Check(n.All.Count == 96, "a long list has an end");
            Check(!n.Hear("@found 1 2") && n.Hear("@end network") && n.Failed, "what it does not understand, and a failure");
            n.Hear("@found 9 open us none 84.0 far " + code + " 1.0.0-dev.5 4KQ-2MF Río Bravo"); n.Hear("@found 8 seeking us none 3.0 near - 1 - Ana"); n.Hear("@server in 12 3"); n.Hear("@list 2");
            Check(n.All[0].Mark == "4KQ-2MF" && n.All[0].Name == "Río Bravo" && n.All[0].Quality == 1 && n.All[0].CanEnter && !n.All[1].Room && n.All[1].Mark == "", "a public room, and somebody who looks for a match");
            Check(n.Server == "in" && n.Players == 12 && n.Seeking == 3 && !n.Hear("@server") && n.Server == "" && !n.Hear("@server in x") && n.Players == 0, "the meeting server");
            n.Hear("@server in 12 3");
            var carried = new OnlineRoom(false);
            Check(carried.Hear("@joined relay") && carried.Where == "relay" && Lang.Has("on_" + carried.Where) && carried.Hear("@server norelay 3 1") && carried.Server == "norelay" && Lang.Has("on_srv_norelay") && carried.Hear("@end norelay") && Lang.Has("on_e_" + carried.End), "a match through the meeting service, and when it cannot carry");
            Check(carried.Hear("@server other 0 0") && carried.Server == "other" && Lang.Has("on_srv_other") && carried.Hear("@end refused title") && Lang.Has("on_e_refused_title"), "an invitation and a meeting service of another game");
            n.Stop();
            Check(n.Server == "" && n.Players == 0 && n.All.Count == 0 && !n.Failed && !n.Looking, "stopped");

            var q = new OnlineRoom(false) { Quick = true };
            Check(q.Hear("@seeking") && q.State == "seeking" && q.Hear("@server in 7 2") && q.Players == 7 && q.Hear("@found") && q.Hear("@name Eva") && q.Hear("@line 20 1 0 30 3") && q.Known && q.Rival == "Eva", "a quick match finds somebody");
            Check(q.Hear("@seeking") && q.Rival == "" && !q.Known && !q.Playing, "and goes on looking when it is not good");
            Check(Meeting.Quality(-1) == -1 && Meeting.Quality(10) == 0 && Meeting.Quality(100) == 1 && Meeting.Quality(200) == 2, "in words");
            string key = new string('A', 11) + string.Concat(Enumerable.Repeat("-BBBBBBBBB", 5));
            foreach (var x in new[] { "meet.example.org/" + key, "1.2.3.4:5310/" + key }) Check(Meeting.Valid(x), "a server's line: " + x);
            Check(Meeting.Host("meet.example.org:99/" + key) == "meet.example.org", "its name");
            foreach (var x in new[] { "", "meet.example.org", "meet.example.org:5310", "a b/" + key, "http://x/" + key, "x/" + key + "\nrole=host", "x/" + new string('A', 300), "x:123456/" + key }) Check(!Meeting.Valid(x), "not a server's line: " + x);
            string id = Path.Combine(work, "online.id"), me = Meeting.Me(id);
            Check(me.Length == 64 && me.All(Uri.IsHexDigit) && Meeting.Me(id) == me, "the same player the next time");
            Check(!Encoding.ASCII.GetString(File.ReadAllBytes(id)).Contains(me.Substring(0, 8)) && File.ReadAllBytes(id).Length > 64, "and closed on the disk");
            File.WriteAllBytes(id, new byte[50]);
            Check(Meeting.Me(id).Length == 64 && Meeting.Me(id) != me, "a broken one is made again");
            string logs = Path.Combine(work, "online-logs");
            var rec = new OnlineLog(logs, "quick", s => s);
            using (var twin = new OnlineLog(logs, "quick", s => s)) { twin.Line("x"); Check(twin.File != rec.File && File.Exists(twin.File) && File.Exists(rec.File), "two searches at once, each with its record"); twin.Discard(); }
            rec.Said("@name Eva"); rec.Said("@code AAAAA"); rec.Said("@seeking");
            string said = File.ReadAllText(CopyOf(rec.File));
            Check(said.Contains("@seeking") && !said.Contains("Eva") && !said.Contains("AAAAA"), "the record has nobody's name");
            rec.Discard();
            Check(!File.Exists(rec.File), "nobody met, nothing kept");

            string link = Invitation.Link(code);
            Check(link == "t5ironnet://join/" + code && Invitation.Code(link) == code && Invitation.Code(link.ToUpperInvariant() + "/") == code, "the link");
            Check(Invitation.Code("  ¡Hola! Entra aquí: " + link + " , te espero") == code && Invitation.Code("código " + code + ".") == code && Invitation.Code(code.ToLowerInvariant()) == code, "in a message, alone and in small letters");
            Check(Invitation.Code(code.Replace("-", " ")).Replace("-", "") == code.Replace("-", ""), "with spaces");
            foreach (var x in new[] { "", null, "hola", "https://example.com/", "t5ironnet://join/", "t5ironnet://join/../../x", "t5ironnet://run/" + "calc", new string('A', 5000) }) Check(Invitation.Code(x) == "", "not an invitation: " + x);
            Check(Invitation.Code(link + "\" --root \"C:\\x") == code, "nothing comes in behind the code");
            Check(Invitation.EditionOf("448GA") == Edition.Pal && Invitation.EditionOf("44GGA") == Edition.Us && Invitation.EditionOf("440GA") == null && Invitation.EditionOf("") == null && Invitation.EditionOf("UU") == null, "the edition in a code");
            foreach (var x in "open closed full playing player seeking other".Split(' ')) Check(Lang.Has("on_p_" + x) && Lang.Has("on_near_" + x), "a text for a room that is " + x);

            string exe = Path.Combine(work, "a launcher.exe");
            bool before;
            using (var k = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(@"Software\Classes\" + Invitation.Scheme)) before = k != null;
            if (!before)  // only when this PC's own is not there
            {
                Invitation.Register(exe);
                Check(Invitation.Registered(exe) && !Invitation.Registered(exe + "x"), "the links are of this copy");
                Invitation.Unregister(exe + "x");
                Check(Invitation.Registered(exe), "another copy does not undo it");
                Invitation.Unregister(exe);
                using (var k = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(@"Software\Classes\" + Invitation.Scheme)) Check(k == null, "nothing is left behind");
            }

            string folder = Path.Combine(work, "records");
            for (int i = 0; i < 45; ++i) { Directory.CreateDirectory(folder); string old = Path.Combine(folder, "ironnet-old" + i + ".txt"); File.WriteAllText(old, ""); File.SetLastWriteTimeUtc(old, new DateTime(2026, 1, 1).AddHours(i)); }
            var log = new OnlineLog(folder, "host", s => s.Replace("isaac", "<user>"));
            log.Line("launcher x");
            foreach (var l in new[] { "@code " + code, "[net] code (not written here)", "@name Ana", "[net] name Ana", "@session 1a2b3c4d", "[net] mark 300 00ff", "C:\\Users\\isaac\\x" }) log.Said(l);
            log.Name("1a2b3c4d");
            log.Name("../../../x");
            log.Line("after");
            log.Dispose();
            log.Line("nothing, it is closed");
            string text = File.ReadAllText(log.File);
            Check(log.File.EndsWith("-1a2b3c4d-host.txt") && Directory.GetFiles(folder).Length == 40, "the record has the number of the session, and only the last ones are kept");
            Check(text.Contains("mark 300 00ff") && text.Contains("after") && !text.Contains("Ana") && !text.Contains(code) && !text.Contains("isaac") && !text.Contains("closed"), "without code, name or folder");
        }

        static void EditionCases()
        {
            string pal = Image("pal.iso", "SCES_532.02", 100000), us = Image("us.iso", "SLUS_210.59", 100000), jp = Image("jp.iso", "SLPS_255.10", 100000), none = Path.Combine(work, "text.iso");
            File.WriteAllText(none, "not a disc");
            Check(Edition.Of(pal) == Edition.Pal && Edition.Of(us) == Edition.Us, "the edition of an image");
            Check(Edition.Of(jp) == null && Edition.SerialOf(jp) == "SLPS-25510", "another edition is named and refused");
            Check(Edition.Of(none) == null && Edition.SerialOf(none) == null && Edition.Of(Path.Combine(work, "missing.iso")) == null, "not a disc");
            Check(!Edition.Candidate(pal), "the search looks at the size too");

            // A player of PAL with settings, a card, cheats; then the American disc; then back.
            var p = Install("editions", "iso = " + pal + "\nscale = 1.5\nvideo = pal60\nkey.p1.cross = 27\nlanguage = es\n");
            string card = Path.Combine(p.User, "memcard1.ps2"), cheats = Path.Combine(p.User, "ironcheats.ini");
            File.WriteAllText(card, "pal card");
            File.WriteAllText(cheats, "enabled = 1\n");
            var app = new App(p);
            string before = File.ReadAllText(p.GameIni);
            app.Iso = pal;
            Check(app.Edition == Edition.Pal && File.ReadAllText(p.GameIni) == before, "PAL stays as it was");
            app.Iso = us;
            var g = new GameSettings(p);
            Check(app.Edition == Edition.Us && p.GameIni == Path.Combine(p.User, "ntsc-u", "tekken5.ini") && app.Iso == us, "the American disc brings its edition");
            Check(g["scale"] == "1.5" && g["upscale"] == "fsr" && File.ReadAllText(p.GameIni).Contains("key.p1.cross = 27") && g["video"] == "525p", "first use: the player's own settings, the edition's video mode");
            Check(!g.CheatsOn && new CardCopies(p).Card == Path.Combine(p.User, "ntsc-u", "memcard1.ps2"), "its own card and cheats");
            g["scale"] = "2";
            g.Reset();
            Check(new GameSettings(p)["video"] == "525p", "factory settings: progressive");
            string kept = File.ReadAllText(p.GameIni);
            File.WriteAllText(p.GameIni, "video = ntsc\nupscale = fsr\n");
            Check(new GameSettings(p)["video"] == "525p", "a file of before, interlaced without having been asked, becomes progressive");
            new GameSettings(p)["video"] = "ntsc";
            Check(new GameSettings(p)["video"] == "ntsc", "interlaced, asked for, stays");
            File.WriteAllText(p.GameIni, kept);
            app.Iso = none;
            Check(app.Edition == Edition.Us, "a file that is no disc does not change the edition");
            Check(app.IsoOf(Edition.Pal) == pal, "the other disc is remembered");
            app.Iso = pal;
            Check(app.Edition == Edition.Pal && File.ReadAllText(p.GameIni) == before && File.ReadAllText(card) == "pal card" && File.ReadAllText(cheats) == "enabled = 1\n", "back to PAL: nothing of it was touched");
            app.Iso = us;
            Check(new GameSettings(p)["scale"] == "2", "and the American settings are still there");
        }

        static void ThemeCases()
        {
            string a = Path.Combine(work, "mine"), b = Path.Combine(work, "theirs");
            foreach (var x in new[] { a, b }) Directory.CreateDirectory(Path.Combine(x, "characters"));
            File.WriteAllText(Path.Combine(b, "theme.ini"), "# a theme\naccent = #102030\nlogo_x = 12.5\nlogo = ..\\secret.png\ngold = nonsense\n");
            foreach (var x in new[] { a + "\\characters\\lee.png", b + "\\characters\\lee.png", b + "\\characters\\nina.png", b + "\\characters\\jin.png" }) File.WriteAllText(x, "no picture");
            var t = new Theme();
            t.Load(new[] { a, b, Path.Combine(work, "nowhere") });
            Check(t.Folder == b && t.Accent == "#FF102030" && t.Number("logo_x", 0) == 12.5 && t.Gold == "#FFFFD27A", "a theme's values, and the launcher's own for a bad one");
            Check(t.Picture("logo", "logo.png", 100) == null && Theme.Read(a + "\\characters\\lee.png", 100) == null, "no picture from outside the folder, nor a broken one");
            var all = t.Characters();
            Check(all.Count == 3 && all.Any(x => x.StartsWith(a, StringComparison.OrdinalIgnoreCase)), "each character once, the player's own first");
            var chance = new Random(3);
            string last = "jin|lee";
            bool good = true;
            for (int i = 0; i < 200; ++i)
            {
                var two = Theme.Pair(all, last, chance).Select(Path.GetFileNameWithoutExtension).ToArray();
                good &= two.Length == 2 && two[0] != two[1] && !(last.Split('|').Contains(two[0]) && last.Split('|').Contains(two[1]));
                last = string.Join("|", two);
            }
            Check(good, "two different characters, never the two of the last time");
            Check(Theme.Pair(new string[0], "", chance).Length == 0 && Theme.Pair(new[] { "a" }, "", chance).Length == 1 && Theme.Pair(new[] { "a", "b" }, "a|b", chance).Length == 2, "few characters");
            var none = new Theme();
            none.Load(new string[0]);
            Check(none.Characters().Count == 0 && none.Picture("logo", "logo.png", 100) == null, "no theme");
        }

        static void TextCases()
        {
            foreach (var k in Lang.Keys)
            {
                var row = Lang.Row(k);
                Check(row.Length == 5 && row.All(x => !string.IsNullOrWhiteSpace(x)), "text " + k);
                for (int i = 0; i < 4; ++i)
                    Check(row.All(x => x.Contains("{" + i + "}") == row[0].Contains("{" + i + "}")), "places of " + k);
            }
            // Every text the pages take from the game's menu is there.
            var source = File.ReadAllText(Environment.GetEnvironmentVariable("T5_UI"));
            Lang.Set("en");
            var same = new[] { "Vulkan", "DirectX 12", "DirectX 11", "FSR 1", "Lanczos", "PAL 50 Hz (original)", "PAL 60 Hz", "NTSC 60 Hz (original)", "4:3 (original)", "16:9", "1280 x 720", "1600 x 900", "1920 x 1080", "SSE2", "SSE4.1", "AVX2", "preview" };  // in any language
            foreach (System.Text.RegularExpressions.Match m in System.Text.RegularExpressions.Regex.Matches(source, "Lang\\.M\\(\"([^\"]+)\"\\)|\\{ \"[^\"]+\", \"([^\"]+)\" \\}|(?:Choice|Flag|Cheat)\\(p, \"[^\"]+\", \"([^\"]+)\"(?:, [A-Z][a-z]+)?, \"([^\"]+)\""))
                for (int i = 1; i <= 4; ++i)
                    if (m.Groups[i].Success) Check(same.Contains(m.Groups[i].Value) || Lang.HasMenu(m.Groups[i].Value), "menu text: " + m.Groups[i].Value);
        }

        [STAThread]
        static int Main(string[] args)
        {
            if (args.Length > 1 && args[0] == "--child")
            {
                if (args[1] == "hang") Thread.Sleep(60000);
                return args[1] == "hang" ? 0 : int.Parse(args[1]);
            }
            work = Path.GetFullPath(args[0]);
            if (Directory.Exists(work)) Directory.Delete(work, true);
            Directory.CreateDirectory(work);
            AdvisorCases();
            SettingsCases();
            CardCases();
            OnlineCases();
            NearCases();
            EditionCases();
            ThemeCases();
            TextCases();
            Console.WriteLine(passed + " passed, " + failed + " failed");
            return failed == 0 ? 0 : 1;
        }
    }
}
