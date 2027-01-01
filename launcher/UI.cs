// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Tekken 5's main menu and pages on the shared window (iron/Shell.cs): the game, its settings, the benchmark (IronAdvisor),
// the cheats (IronCheats), the memory card's copies and the updates. The player's disc says which edition all of it is of
// (Edition.cs). What they do is App's; nothing here touches a version's files.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media.Imaging;
using IronLauncher;

namespace T5Launcher
{
    sealed class MainWindow
    {
        public readonly Shell Shell;
        readonly App app;
        readonly GameSettings set;
        readonly CardCopies card;
        CancellationTokenSource work;  // not null: something is being done, and can be cancelled
        bool gameRunning, looking;
        readonly Neighbours near = new Neighbours();
        string invited;  // not null: the code of a link that has been opened and is still to be asked about
        OnlineRoom room;  // not null: the game is in a room, or playing in it
        OnlineRoom second;  // a quick match that looks with the other edition's disc at the same time
        string updates = "";
        AdvisorRecord advice;
        Edition adviceOf;

        bool Busy { get { return work != null; } }

        public MainWindow(App app, bool afterUpdate, string invite = null)
        {
            this.app = app;
            invited = invite;
            set = new GameSettings(app.P);
            card = new CardCopies(app.P);
            var theme = new Theme { Title = "Tekken 5 Native Recomp", Brand = "TEKKEN 5" };
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("native_recomp.png")) if (s != null) { theme.SecondLogo = BitmapFrame.Create(s, BitmapCreateOptions.PreservePixelFormat, BitmapCacheOption.OnLoad); theme.SecondLogo.Freeze(); }
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("t5.ico")) theme.Icon = BitmapFrame.Create(s, BitmapCreateOptions.PreservePixelFormat, BitmapCacheOption.OnLoad);
            theme.Load(new[] { Path.Combine(app.P.User, "theme"), Path.Combine(app.P.Version(app.S.Current), "theme") });  // the player's own first
            Shell = new Shell(theme, k => Lang.T(k));
            Shell.Failed = e => { Log.Write("window: " + e); Problem(e.Message); };
            Shell.MayClose = () => { if (work != null) work.Cancel(); if (second != null) second.Drop(); if (room != null && !room.Playing) room.Cancel(); near.Stop(); return true; };
            Shell.Opened += Look;
            Shell.Animated = app.Setting("animation", "1") != "0";
            Shell.Characters = Cast;
            Shell.Status = Status;
            Shell.Extra = ChangeDisc;
            Entry("play", StartGame);
            Entry("online", () => { Go("online"); if (room == null) Welcome(null); }, () => room == null ? "" : Lang.T(room.Quick ? "on_s_seeking" : "on_open"));
            Entry("config", () => Go("config"));
            Entry("advisor", () => Go("advisor"));
            Entry("cheats", () => Go("cheats"));
            Entry("updates", () => Go("updates"), () => app.Offer == null ? "" : "v" + app.Offer.Version);
            Entry("about", () => Go("about"));
            Entry("exit", () => Shell.Window.Close());
            foreach (var x in new[] { "online", "online_more|online", "config", "video|config", "controls|config", "system|config", "saves|config", "advisor", "cheats", "updates", "about" })
            {
                string id = x.Split('|')[0];
                Shell.Pages.Add(new IronLauncher.Page { Id = id, Title = () => Lang.T("page_" + id), Build = p => BuildPage(id, p), Parent = x.Contains("|") ? x.Split('|')[1] : "" });
            }
            updates = afterUpdate ? Lang.T("installed_ok", app.S.Current) : Paths.Managed ? Lang.T("managed_updates") : app.AutoUpdate ? "" : Lang.T("updates_off");
            Rebuild(Shell.Home);
            Shell.Window.Activated += (s, e) => { if (!Busy && !Shell.Asleep && !Shell.DialogOpen) { set.Reload(); Shell.Update(); } };  // the game's own menu may have changed them
            Shell.Window.Loaded += (s, e) => Startup(afterUpdate);
            near.Changed += () => Ui(NearChanged);
            Invitation.Listen(code => Ui(() => { invited = code; if (!Shell.Asleep) { if (Shell.Window.WindowState == WindowState.Minimized) Shell.Window.WindowState = WindowState.Normal; Shell.Window.Activate(); } Offer(); }));
        }

        void Entry(string id, Action run, Func<string> note = null, Func<bool> active = null)
        {
            Shell.Menu.Add(new Entry { Id = id, Title = () => Lang.T("menu_" + id), Run = run, Note = note, Active = active });
        }

        void Go(string page) { Shell.Open(page); Shell.FocusFirst(); }

        void Rebuild(string page)
        {
            Shell.Theme.Footer = Lang.T("unofficial");
            Shell.Build(page);
        }

        // Two fighters by chance each time the launcher opens, not the two of the last time.
        string[] Cast()
        {
            var two = Theme.Pair(Shell.Theme.Characters(), app.Setting("characters", ""), new Random());
            if (two.Length > 1) app.SetSetting("characters", string.Join("|", two.Select(Path.GetFileNameWithoutExtension)));
            return two;
        }

        void Startup(bool afterUpdate)
        {
            Shell.FocusFirst();
            if (app.Setting("legal", "") != "1") Legal(null);
            else if (afterUpdate) Shell.Message(Lang.T("page_updates"), updates);
            if (!Paths.Managed && app.AutoUpdate) CheckQuietly();
            if (app.Setting("online_links", "0") == "1" && !Invitation.Registered(App.Self)) Links(true);  // the folder has been moved
            Offer();
        }

        // Whose project this is and what the player needs: accepted once.
        void Legal(Action then)
        {
            Shell.Choose(Lang.T("legal_title"), Lang.T("legal_text"), new Pick(Lang.T("legal_accept"), () => { app.SetSetting("legal", "1"); if (then != null) then(); else Offer(); }), new Pick(Lang.T("menu_exit"), () => Shell.Window.Close()));
        }

        // Every page in every language at the four sizes: a picture of each, and in tight.txt the texts that do not fit.
        bool certifying;
        public void Certify(string folder)
        {
            certifying = true;
            near.Stop();
            Directory.CreateDirectory(folder);
            var tight = new List<string>();
            Shell.CloseDialog();
            foreach (var code in Lang.Codes)
            {
                Lang.Set(code);
                Shell.Theme.Footer = Lang.T("unofficial");
                foreach (var name in new[] { Shell.Home }.Concat(Shell.Pages.Select(x => x.Id)).Concat(new[] { "online_more+net", "online+near", "online+host", "online+guest", "online+quick", "online_more+adv", "video+adv", "controls+adv", "system+adv", "advisor+adv" }))
                {
                    string page = name, kind = name.Contains("+") ? name.Split('+')[1] : "", way = Net("way", "lan");
                    advancedShot = kind == "adv" || kind == "net";
                    if (kind == "net") app.SetSetting("online_way", "internet");
                    else if (kind == "adv") { }
                    else if (kind == "near")
                        foreach (var l in new[] { "@found 1 open us none 4.0 near A-B 1.0.0-dev.5 - Alejandra", "@found 2 full pal edition 12.0 near - 1.0.0-dev.5 - WWWWWWWWWWWWWWWWWWWW", "@found 3 open us none 104.0 far A-B 1.0.0-dev.5 4KQ-2MF Río", "@found 4 playing us engine 4.0 near - 1.0.0-dev.4 - Müller", "@found 5 player us none 0.4 here - 1.0.0-dev.5 - Ana", "@server in 1234 56", "@list 5" }) near.Hear(l);
                    else if (kind != "")
                    {
                        room = new OnlineRoom(kind == "host") { Quick = kind == "quick", Auto = kind == "host", Listed = kind == "host" };
                        foreach (var l in new[] { "@code 41083-8R00R-A4R1P-5X3KT-9V2MQ-7WJ6D-HN0CF-GZ4YE", "@line 34.0 5.0 0.4 64 3", kind == "host" ? "@server down" : "@server in 1234 56", kind == "quick" ? "@found" : "@joined near" }) room.Hear(l);
                        room.Hear("@name Alejandra");
                        room.Seen = room.Open_ = true;
                    }
                    Shell.Open(page.Split('+')[0]);
                    foreach (var size in new[] { new[] { 1280, 720 }, new[] { 1600, 900 }, new[] { 1920, 1080 }, new[] { 3840, 2160 } })
                    {
                        if (size[0] != 1280 && code != "es") continue;
                        foreach (var t in Shell.Save(Path.Combine(folder, page + "-" + code + "-" + size[1] + ".png"), size[0], size[1])) tight.Add(code + "\t" + page + "\t" + size[1] + "\t" + t);
                    }
                    room = null;
                    advancedShot = false;
                    near.Stop();
                    if (kind == "net") app.SetSetting("online_way", way);
                }
            }
            File.WriteAllLines(Path.Combine(folder, "tight.txt"), tight);
        }

        void Ui(Action a) { Shell.Window.Dispatcher.BeginInvoke(a); }
        void Problem(string text) { Shell.Message(Lang.T("problem"), text); }
        void Report(string text, double f) { Ui(() => { if (Busy) Shell.BusyWith(text, f); }); }

        // Work away from the window, which shows how far it is and a button to stop it.
        async void Do(string title, Action<CancellationToken> action, Action<Exception> then)
        {
            if (Busy) return;
            work = new CancellationTokenSource();
            app.Progress = Report;
            Shell.Busy(title, () => work.Cancel());
            Exception failure = null;
            var token = work.Token;
            try { await Task.Run(() => action(token)); }
            catch (Exception e) { failure = e; }
            work.Dispose();
            work = null;
            Shell.Done();
            if (failure != null && !(failure is OperationCanceledException)) Log.Write("window: " + failure.Message);
            Shell.Reopen();
            Shell.Guard(() => then(failure));
        }

        void BuildPage(string id, StackPanel p)
        {
            set.Reload();
            switch (id)
            {
                case "online": Online(p); break;
                case "online_more": OnlineMore(p); break;
                case "config": Config(p); break;
                case "video": Video(p); break;
                case "controls": Controls(p); break;
                case "system": SystemPage(p); break;
                case "saves": Saves(p); break;
                case "advisor": Advice(p); break;
                case "cheats": Cheats(p); break;
                case "updates": Updates(p); break;
                default: About(p); break;
            }
        }

        // ---- Play ----------------------------------------------------------------------------------------------------

        bool HasDisc { get { return !string.IsNullOrEmpty(app.Iso) && File.Exists(app.Iso); } }

        // What is in use, beside the main menu.
        IEnumerable<KeyValuePair<string, string>> Status()
        {
            set.Reload();
            Func<string, string, KeyValuePair<string, string>> x = (k, v) => new KeyValuePair<string, string>(Lang.T(k), v);
            return new[]
            {
                x("card_edition", HasDisc ? app.Edition.Name : "—"),
                x("card_disc", !HasDisc ? Lang.T("disc_missing_short") : app.DiscReady ? "+" + Lang.T("disc_verified") : Lang.T("disc_unchecked")),
                x("card_graphics", Name(Apis, set["api"]) + " · x" + Num(set["scale"])),
                x("card_rate", set["video"] == "pal50" ? "50 Hz" : "60 Hz"),
                x("card_version", "v" + app.S.Current),
            };
        }

        // The technical settings: shown when the player asks for them, or when one is not as it comes, so that nothing is at work out of sight.
        bool Advanced { get { return advancedShot || app.Setting("advanced", "0") == "1"; } }
        bool Shown(string key) { return Advanced || set.Changed(key); }
        bool advancedShot;

        static string Num(string scale) { return Lang.Code == "en" ? scale : scale.Replace('.', ','); }

        // Another disc: the other edition's, if it was used before, is one step away.
        void ChangeDisc()
        {
            var picks = new List<Pick>();
            foreach (var x in Edition.All.Where(e => e != app.Edition || !HasDisc))
            {
                string iso = app.IsoOf(x);
                if (iso != "") picks.Add(new Pick(Lang.T("use_edition", x.Name), () => UseDisc(iso)));
            }
            picks.Add(new Pick(Lang.T("find_disc"), FindDisc));
            picks.Add(new Pick(Lang.T("pick_disc"), PickDisc));
            picks.Add(new Pick(Lang.T("cancel"), null));
            Shell.Choose(Lang.T("disc"), HasDisc ? app.Edition.Label + "\n" + app.Iso : string.IsNullOrEmpty(app.Iso) ? Lang.T("disc_first") : Lang.T("disc_missing", app.Iso), picks.ToArray());
        }

        void PickDisc()
        {
            var d = new Microsoft.Win32.OpenFileDialog { Filter = Lang.T("disc_filter") + " (*.iso;*.bin;*.img)|*.iso;*.bin;*.img", CheckFileExists = true };
            if (HasDisc) d.InitialDirectory = Path.GetDirectoryName(app.Iso);
            if (d.ShowDialog(Shell.Window) == true) UseDisc(d.FileName);
        }

        // An image of neither edition is refused here, and the disc in use stays.
        void UseDisc(string file)
        {
            if (Edition.Of(file) == null)
            {
                string serial = Edition.SerialOf(file);
                Log.Write("disc refused: " + (serial ?? "not a PlayStation 2 disc"));
                Shell.Choose(Lang.T("disc_refused"), Lang.T("disc_bad") + "\n\n" + (serial == null ? Lang.T("disc_unknown") : Lang.T("disc_serial", serial)), new Pick(Lang.T("pick_disc"), PickDisc), new Pick(Lang.T("cancel"), null));
                return;
            }
            app.Iso = file;
            Shell.Reopen();
            Shell.Choose(app.Edition.Label, Lang.T("disc_chosen"), new Pick(Lang.T("menu_play"), StartGame), new Pick(Lang.T("close"), null));
        }

        void FindDisc()
        {
            List<string> found = null;
            Do(Lang.T("find_disc"), cancel => { Report(Lang.T("searching"), -1); found = DiscFinder.Find(app.P.Root, app.Iso, TimeSpan.FromSeconds(25), cancel); }, e =>
            {
                if (e is OperationCanceledException) return;
                if (e != null) throw e;
                if (found.Count == 0) Shell.Choose(Lang.T("find_disc"), Lang.T("disc_not_found"), new Pick(Lang.T("pick_disc"), PickDisc), new Pick(Lang.T("cancel"), null));
                else if (found.Count == 1) UseDisc(found[0]);
                else Shell.Choose(Lang.T("disc_found"), "", found.Take(8).Select(f => new Pick(Edition.Of(f).Name + "  ·  " + Path.GetFileName(f) + "\n" + Path.GetDirectoryName(f), () => UseDisc(f))).Concat(new[] { new Pick(Lang.T("cancel"), null) }).ToArray());
            });
        }

        // The disc is checked whole once; then the game starts, or IronAdvisor offers itself the first time.
        void StartGame()
        {
            WhenReady(StartGame, () =>
            {
                if (AdvisorOffers())
                {
                    Shell.Choose(Lang.T("adv_title"), Lang.T("adv_intro"), new Pick(Lang.T("adv_run"), Measure), new Pick(Lang.T("adv_skip"), () => { app.SetSetting("advisor", "skipped"); Run(false); }));
                    return;
                }
                Run(false);
            });
        }

        // What any way of playing needs first; again: to go on from a question or a check.
        void WhenReady(Action again, Action then)
        {
            if (Busy || gameRunning) return;
            if (room != null) { Go("online"); return; }  // one game at a time
            if (app.Setting("legal", "") != "1") { Legal(again); return; }
            if (!HasDisc) { ChangeDisc(); return; }
            if (!app.GameReady())
            {
                if (app.Prebuilt || app.Edition != Edition.Pal) Problem(Lang.T("not_verified", app.Edition.Exe));
                else Shell.Choose(Lang.T("st_build"), Lang.T("gen_needed"), new Pick(Lang.T("gen_button"), BuildGame), new Pick(Lang.T("cancel"), null));
                return;
            }
            if (app.Prebuilt && !app.DiscReady)
            {
                Do(app.Edition.Label, app.Prepare, e =>
                {
                    if (e == null) again();
                    else if (!(e is OperationCanceledException)) Problem(app.LastError);
                });
                return;
            }
            then();
        }

        // ---- Online: IronNet -------------------------------------------------------------------------------------------

        static readonly string[] Ways = { "lan", "local", "internet" };  // automatic, this PC, and by hand for who has no meeting service
        static readonly string[] Delays = { "0", "1", "2", "3", "4", "5", "6", "7", "8" };
        static readonly string[] Seen = "1 0".Split(' '), SeenByAll = "2 1 0".Split(' ');
        string Server { get { return Net("server", Meeting.Default); } }
        bool Agreed { get { return Net("seen", "") == "2" || Net("seen", "") == "1" && Server == ""; } }  // to what is seen of this player, and by whom
        string Who { get { string w = Net("open", Server == "" ? "1" : "2"); return w == "2" && Server == "" ? "1" : w; } }
        string Net(string key, string otherwise) { return app.Setting("online_" + key, otherwise); }
        static string DelayName(string v) { return v == "0" ? Lang.T("on_auto") : v == "1" ? Lang.T("on_frame") : Lang.T("on_frames", v); }

        // What this player is called in the rooms: never the name of the Windows account.
        string Nick
        {
            get
            {
                string n = Net("name", "");
                if (n == "") app.SetSetting("online_name", n = Lang.T("on_player") + " " + new Random().Next(1000, 9999).ToString(CultureInfo.InvariantCulture));
                return n;
            }
        }

        void Online(StackPanel p)
        {
            if (room != null) { Room(p); return; }
            Func<bool> can = () => !Busy && !gameRunning;
            Shell.Act(p, "on_quick", Lang.T("on_quick"), Quick, null, () => Lang.T(Server == "" ? "on_quick_near" : "on_quick_help"), can);
            if (near.Server != "" && near.Server != "calling") Shell.Paragraph(p, People(near.Server, near.Players, near.Seeking));
            Shell.Heading(p, Lang.T("on_settings"));
            foreach (var x in near.All.Take(24))
            {
                string id = x.Id;
                Func<Neighbour> now = () => near.All.FirstOrDefault(y => y.Id == id) ?? x;
                Shell.Act(p, "near:" + id, x.Name == "" ? Lang.T("on_player") : x.Name, () => EnterNear(now()), () => NearText(now()), () => NearHelp(now()), () => can() && Enterable(now()));
            }
            if (near.All.Count == 0) Shell.Paragraph(p, Lang.T(near.Failed ? "on_search_failed" : !Agreed && !certifying ? "on_search_off" : "on_nobody"));
            if (!Agreed && !certifying) Shell.Act(p, "on_search", Lang.T("on_search"), () => Welcome(null), null, null, can);
            Shell.Act(p, "on_create", Lang.T("on_create"), Create, null, () => Lang.T("on_create_help"), can);
            Shell.Act(p, "on_join", Lang.T("on_join"), Join, null, () => Lang.T("on_join_help"), can);
            Shell.Heading(p, Lang.T("on_you"));
            Shell.Act(p, "on_name", Lang.T("on_name"), () => Shell.Ask(Lang.T("on_name"), Lang.T("on_name_help"), Nick, Lang.T("on_save"), null, v => { v = CleanNick(v); if (v != "") app.SetSetting("online_name", v); near.Stop(); Shell.Reopen(); }, false), () => Nick, () => Lang.T("on_name_help"));
            if (Net("way", "lan") != "internet") Shell.Choice(p, "on_who", Lang.T("on_who"), Server == "" ? Seen : SeenByAll, () => Who, v => app.SetSetting("online_open", v), v => Lang.T("on_who_" + v), () => Lang.T("on_who_" + Who + "_help"));
            Shell.Act(p, "online_more", Lang.T("page_online_more"), () => Go("online_more"), () => "›", () => Lang.T("on_more_help"));
            if (Server == "") Shell.Paragraph(p, Lang.T("on_no_server"));
            Shell.Paragraph(p, Lang.T("on_about"));
        }

        string People(string state, int players, int seeking)
        {
            return state == "in" || state == "wait" ? Lang.T("on_people", players, seeking) : Lang.T(state == "norelay" ? "on_srv_norelay" : state == "other" ? "on_srv_other" : state == "version" ? "on_srv_version" : state == "full" ? "on_srv_full" : "on_srv_down");
        }

        string Method { get { string m = Net("method", "delay"); return Array.IndexOf(OnlineRoom.Methods, m) < 0 ? "delay" : m; } }
        string FixedDelay { get { return Method == "delay" ? Net("delay", "0") : "0"; } }  // one chosen by hand is only for the delay method

        // What nobody needs in order to play.
        void OnlineMore(StackPanel p)
        {
            Shell.Act(p, "on_server", Lang.T("on_server"), () => Shell.Ask(Lang.T("on_server"), Lang.T("on_server_help"), Server, Lang.T("on_save"), Lang.T("on_server_paste"), v =>
            {
                v = (v ?? "").Trim();
                if (v != "" && !Meeting.Valid(v)) { Shell.Message(Lang.T("on_server"), Lang.T("on_server_bad")); return; }
                app.SetSetting("online_server", v);
                Shell.Reopen();
            }, false), () => Server == "" ? "—" : Meeting.Host(Server), () => Lang.T("on_server_help"), () => room == null);
            if (Server != "" || Net("hide", "0") == "1") Shell.Toggle(p, "on_hide", Lang.T("on_hide"), () => Net("hide", "0") == "1", v => app.SetSetting("online_hide", v ? "1" : "0"), () => Lang.T("on_hide_help"));
            if (Advanced || Net("way", "lan") != "lan") Shell.Choice(p, "on_way", Lang.T("on_way"), Ways, () => Net("way", "lan"), v => { app.SetSetting("online_way", v); Ui(() => { Shell.Reopen(); Shell.Rows.First(r => r.Id == "on_way").Focus(); }); }, v => Lang.T("on_way_" + v), () => Lang.T("on_way_" + Net("way", "lan") + "_help"));
            if (Net("way", "lan") == "internet")
            {
                Shell.Act(p, "on_public", Lang.T("on_public"), () => Shell.Ask(Lang.T("on_public"), Lang.T("on_public_help"), Net("public", ""), Lang.T("on_save"), null, v => { app.SetSetting("online_public", v); Shell.Update(); }),
                    () => Net("public", "") == "" ? "—" : Net("public", ""), () => Lang.T("on_public_help"));
                Shell.Toggle(p, "on_upnp", Lang.T("on_upnp"), () => Net("upnp", "0") == "1", v => app.SetSetting("online_upnp", v ? "1" : "0"), () => Lang.T("on_upnp_help"));
            }
            Shell.Choice(p, "on_method", Lang.T("on_method"), OnlineRoom.Methods, () => Method, v => { app.SetSetting("online_method", v); Ui(() => { Shell.Reopen(); Shell.Rows.First(r => r.Id == "on_method").Focus(); }); }, v => Lang.T("on_method_" + v), () => Lang.T("on_method_" + Method + "_help"), () => room == null);
            if (Method == "delay") Shell.Choice(p, "on_delay", Lang.T("on_delay"), Delays, () => Net("delay", "0"), v => app.SetSetting("online_delay", v), DelayName, () => Lang.T("on_delay_help"));
            Shell.Toggle(p, "on_links", Lang.T("on_links"), () => Invitation.Registered(App.Self), Links, () => Lang.T("on_links_help"));
            Shell.Act(p, "on_logs", Lang.T("on_logs"), () => { Directory.CreateDirectory(app.OnlineLogs); Shell.OpenPath(app.OnlineLogs); }, () => Lang.T("on_open_folder"), () => Lang.T("on_logs_help"));
        }

        static string CleanNick(string s)
        {
            s = System.Text.RegularExpressions.Regex.Replace(s ?? "", @"[\p{C}\p{M}]", "");
            s = System.Text.RegularExpressions.Regex.Replace(s, @"\s+", " ").Trim();
            return s.Length > 20 ? s.Substring(0, 20).Trim() : s;
        }

        void Links(bool on)
        {
            try { if (on) Invitation.Register(App.Self); else Invitation.Unregister(App.Self); app.SetSetting("online_links", on ? "1" : "0"); }
            catch (Exception e) { Log.Write("invitation links: " + e.Message); Problem(e.Message); }
        }

        // ---- The local network: looked at only while this page is in front of the player and there is no room ---------------

        void Look()
        {
            bool want = Shell.PageId == "online" && room == null && !gameRunning && !Busy && Agreed && app.Setting("legal", "") == "1";
            if (certifying) return;
            if (!want) { near.Stop(); return; }
            if (near.Looking || near.Failed || !File.Exists(app.GameExe) || !app.GameReady()) return;
            try { near.Start(app.LookAround(), new Dictionary<string, string> { { "scope", Net("way", "lan") == "local" ? "local" : "lan" }, { "port", Net("port", "5305") }, { "name", Nick }, { "version", app.S.Current }, { "server", Server }, { "me", Server == "" ? "" : Me }, { "hide", Net("hide", "0") } }); }
            catch (Exception e) { Log.Write("local network: " + e.Message); near.Failed = true; }
        }

        string shape = "";
        void NearChanged()
        {
            if (Shell.Asleep || Shell.PageId != "online" || room != null) return;
            if (near.Shape != shape && !Shell.DialogOpen) { shape = near.Shape; Shell.Reopen(); }
            else Shell.Update();
        }

        static Edition EditionOf(Neighbour n) { return n.Edition == "us" ? Edition.Us : Edition.Pal; }
        static string NearText(Neighbour n)
        {
            bool other = n.Room && n.Match != "none" && n.Match != "edition";
            return string.Join("  ·  ", new[] { EditionOf(n).Name, n.Quality < 0 ? "—" : Lang.T("on_c" + n.Quality), Lang.T("on_p_" + (other ? "other" : n.Place)) });
        }
        // The other edition's rooms can be entered too when its disc has been used here.
        bool Enterable(Neighbour n)
        {
            if (!n.Room) return n.Fits;
            return n.CanEnter || n.Place == "closed" && (n.Fits || n.Match == "edition") || n.Place == "open" && n.Code != "" && n.Match == "edition" && app.IsoOf(EditionOf(n)) != "";
        }
        string NearHelp(Neighbour n)
        {
            if (n.Match == "edition") return Lang.T(n.Room && app.IsoOf(EditionOf(n)) != "" ? "on_near_switch" : "on_near_edition", EditionOf(n).Name);
            if (!n.Fits) return Lang.T("on_near_other", app.S.Current);
            if (n.Where == "far") return Lang.T("on_near_far", Lang.T("on_c" + Math.Max(0, n.Quality)), n.Mark);
            return Lang.T("on_near_" + n.Place) + (n.Where == "here" ? " " + Lang.T("on_near_here") : "");
        }
        void EnterNear(Neighbour n)
        {
            if (n.Place == "seeking") Quick();
            else if (!n.Room) Create();
            else if (n.Place == "closed") Join();
            else Enter(n.Code);
        }

        // Into a room, with the edition it was made with.
        void Enter(string code)
        {
            var e = Invitation.EditionOf(code);
            if (e != null && e != app.Edition)
            {
                string iso = app.IsoOf(e);
                if (iso == "") { Shell.Message(Lang.T("on_join"), Lang.T("on_near_edition", e.Name)); return; }
                app.Iso = iso;
                near.Stop();
            }
            WhenReady(() => Enter(code), () => Open(new OnlineRoom(false) { Of = app.Edition }, app.OnlineGame, new Dictionary<string, string> { { "code", code }, { "delay", FixedDelay }, { "name", Nick }, { "version", app.S.Current }, { "scope", Net("way", "lan") == "local" ? "local" : "lan" }, { "server", Server }, { "me", Server == "" ? "" : Me }, { "hide", Net("hide", "0") }, { "method", Method } }));
        }

        // The first time: what is going to be seen on the network, and whether the links open here. Nothing is sent before.
        bool Welcome(Action then)
        {
            if (Agreed || certifying) return false;
            Action<bool> go = links => { app.SetSetting("online_seen", Server == "" ? "1" : "2"); if (links) Links(true); Shell.Reopen(); if (then != null) then(); };
            Shell.Choose(Lang.T(Server == "" ? "on_hello" : "page_online"), Lang.T(Server == "" ? "on_hello_text" : "on_hello_far", Nick), new Pick(Lang.T("on_hello_links"), () => go(true)), new Pick(Lang.T("on_hello_plain"), () => go(false)), new Pick(Lang.T("cancel"), null));
            return true;
        }

        // A link that was opened: nobody enters a room without saying so here.
        void Offer()
        {
            if (invited == null || Busy || gameRunning || Shell.Asleep || app.Setting("legal", "") != "1") return;
            string code = invited;
            invited = null;
            if (code == "") { Shell.Message(Lang.T("on_invited"), Lang.T("on_e_code")); return; }
            if (room != null) { Shell.Message(Lang.T("on_invited"), Lang.T("on_invited_busy")); return; }
            Shell.Choose(Lang.T("on_invited"), Lang.T("on_invited_text"), new Pick(Lang.T("cancel"), null), new Pick(Lang.T("on_enter"), () => Enter(code)));
        }

        void Room(StackPanel p)
        {
            var r = room;
            if (r.Quick) { Looking(p); return; }
            if (r.Host)
            {
                Shell.Act(p, "on_link", Lang.T("on_link"), () => Copy("on_link", Invitation.Link(r.Code)), () => r.Code == "" ? "…" : Lang.T("on_copy"), () => Lang.T(r.Server == "in" ? "on_link_far_help" : "on_link_help"), () => r.Code != "");
                Shell.Act(p, "on_code", Lang.T("on_code"), () => Copy("on_code", r.Code), () => r.Code == "" ? "…" : Lang.T("on_copy"), () => Lang.T("on_code_help"), () => r.Code != "");
                if (r.Code != "") Shell.Paragraph(p, r.Code, "#FFFFFF");
                if (r.Seen) Shell.Paragraph(p, Lang.T("on_seen_" + (r.Listed ? "2" : r.Open_ ? "1" : "0")));
                if (r.Server != "" && r.Server != "in" && r.Server != "calling") Shell.Paragraph(p, People(r.Server, 0, 0));
            }
            if (r.Rival != "") Shell.Act(p, "on_rival", Lang.T("on_rival"), null, () => r.Rival);
            Shell.Act(p, "on_state", Lang.T("on_state"), null, () => Lang.T(r.Joined ? "on_" + r.Where : "on_s_" + r.State));
            if (r.Auto) Shell.Act(p, "on_line", Lang.T("on_line"), null, () => LineText(r));
            else
            {
                Shell.Act(p, "on_ping", Lang.T("on_ping"), null, () => !r.Known ? "—" : r.Ping < 1 ? "< 1 ms" : r.Ping.ToString("0", CultureInfo.InvariantCulture) + " ms");
                Shell.Act(p, "on_quality", Lang.T("on_quality"), null, () => !r.Known ? "—" : Lang.T("on_q" + r.Quality), () => !r.Known ? "" : Lang.T("on_quality_help", r.Jitter.ToString("0", CultureInfo.InvariantCulture), r.Loss.ToString("0.0", CultureInfo.InvariantCulture)));
                Shell.Act(p, "on_agreed", Lang.T("on_agreed"), null, () => r.Delay == 0 ? "—" : (r.Rollback ? "Rollback · " : "") + DelayName(r.Delay.ToString(CultureInfo.InvariantCulture)), () => Lang.T("on_agreed_help"));
                if (!r.Playing && Method == "delay") Shell.Choice(p, "on_delay", Lang.T("on_delay"), Delays, () => Net("delay", "0"), v => { app.SetSetting("online_delay", v); r.SetDelay(int.Parse(v, CultureInfo.InvariantCulture)); }, DelayName, () => Lang.T("on_delay_help"));
            }
            if (r.Auto) Shell.Paragraph(p, Lang.T("on_start_alone"));
            else if (r.Host) Shell.Act(p, "on_start", Lang.T("on_start"), r.Start, null, () => Lang.T(r.Joined ? "on_start_help" : "on_start_wait"), () => r.Joined && r.Answers > 20);
            else Shell.Paragraph(p, Lang.T("on_guest_wait"));
            Shell.Act(p, "on_close", Lang.T("on_close"), r.Cancel, null, null, () => !r.Playing);
        }

        static string LineText(OnlineRoom r)
        {
            return !r.Known ? "—" : Lang.T("on_c" + Math.Max(r.Quality, Meeting.Quality(r.Ping))) + "  ·  " + (r.Ping < 1 ? "< 1" : r.Ping.ToString("0", CultureInfo.InvariantCulture)) + " ms";
        }

        // A quick match: who, how the line is, and nothing to decide.
        void Looking(StackPanel p)
        {
            Func<OnlineRoom> r = () => second != null && room.State == "seeking" ? second : room;  // the one that is farther on
            Shell.Act(p, "on_state", Lang.T("on_state"), null, () => Lang.T("on_s_" + r().State), () => Lang.T(Server == "" ? "on_quick_near" : "on_seeking_help"));
            Shell.Act(p, "on_rival", Lang.T("on_rival"), null, () => r().Rival == "" ? "—" : r().Rival);
            Shell.Act(p, "on_line", Lang.T("on_line"), null, () => LineText(r()));
            if (Server != "") Shell.Act(p, "on_people", Lang.T("on_people_title"), null, () => room.Server == "" || room.Server == "calling" ? "…" : room.Server == "in" || room.Server == "wait" ? room.Players.ToString(CultureInfo.InvariantCulture) : "—", () => room.Server == "" || room.Server == "calling" ? "" : People(room.Server, room.Players, room.Seeking));
            Shell.Act(p, "on_stop", Lang.T("on_stop"), () => { if (second != null) second.Cancel(); room.Cancel(); }, null, null, () => !room.Playing);
        }

        string Me { get { return Meeting.Me(Path.Combine(app.P.User, "online.id")); } }

        void Quick() { if (!Welcome(Quick)) WhenReady(Quick, OpenQuick); }

        // With the discs this player has: the one in use and, when it has been checked before, the other one too. Whoever finds first, plays.
        void OpenQuick()
        {
            Func<Edition, Dictionary<string, string>> want = e => new Dictionary<string, string>
            {
                { "scope", Net("way", "lan") == "local" ? "local" : "lan" }, { "port", Net("port", "5305") }, { "language", Lang.Code }, { "aspect", set["aspect"] == "16:9" ? "16:9" : "4:3" },
                { "name", Nick }, { "version", app.S.Current }, { "server", Server }, { "me", Server == "" ? "" : Me }, { "hide", Net("hide", "0") }, { "method", Method },
            };
            var mine = app.Edition;
            Open(new OnlineRoom(false) { Quick = true, Of = mine }, app.OnlineGame, want(mine));
            if (room == null) return;
            foreach (var e in Edition.All.Where(x => x != mine && app.IsoOf(x) != ""))
                try
                {
                    var psi = app.OnlineGame(e);
                    if (psi != null) Open(new OnlineRoom(false) { Quick = true, Of = e }, () => psi, want(e));
                }
                catch (Exception x) { Log.Write("quick match, " + e.Name + ": " + x.Message); }  // it looks with one
        }

        void Copy(string what, string text)
        {
            try { Clipboard.SetText(text); Shell.Message(Lang.T(what), Lang.T(what == "on_link" ? "on_copied_link" : "on_copied")); }
            catch (System.Runtime.InteropServices.ExternalException e) { Problem(e.Message); }
        }

        void Create() { if (!Welcome(Create)) WhenReady(Create, OpenRoom); }
        void Join() { AskCode(); }

        void OpenRoom()
        {
            string way = Net("way", "lan");
            if (way == "internet" && Net("public", "") == "" && Net("upnp", "0") != "1") { Shell.Message(Lang.T("on_create"), Lang.T("on_e_address")); return; }
            string who = way == "internet" ? "0" : Who;
            Open(new OnlineRoom(true) { Auto = who != "0", Of = app.Edition }, app.OnlineGame, new Dictionary<string, string>
            {
                { "scope", way }, { "public", way == "internet" ? Net("public", "") : "" }, { "upnp", way == "internet" ? Net("upnp", "0") : "0" }, { "port", Net("port", "5305") },
                { "delay", FixedDelay }, { "language", Lang.Code }, { "aspect", set["aspect"] == "16:9" ? "16:9" : "4:3" },
                { "open", who == "0" ? "0" : "1" }, { "listed", who == "2" ? "1" : "0" }, { "auto", who == "0" ? "0" : "1" }, { "name", Nick }, { "version", app.S.Current },
                { "server", Server }, { "me", Server == "" ? "" : Me }, { "hide", Net("hide", "0") }, { "method", Method },
            });
        }

        void AskCode()
        {
            Shell.Ask(Lang.T("on_join"), Lang.T("on_join_help"), "", Lang.T("on_enter"), Lang.T("on_paste"), text =>
            {
                string code = Invitation.Code(text);
                if (code != "") Enter(code);
                else if (text != "") Shell.Message(Lang.T("on_join"), Lang.T("on_e_code"));
            });
        }

        void Open(OnlineRoom r, Func<ProcessStartInfo> game, Dictionary<string, string> want)
        {
            if (Busy || gameRunning || (room != null && (!r.Quick || second != null))) return;
            near.Stop();  // one thing at a time on the network
            if (r.Host) { r.Seen = want["scope"] != "internet"; r.Open_ = want["open"] == "1"; r.Listed = want["listed"] == "1"; }
            try
            {
                r.Record = new OnlineLog(app.OnlineLogs, r.Quick ? "quick" : r.Host ? "host" : "guest", Diagnostics.Cleaner(app));
                foreach (var l in OnlineLog.About(app, r.Of, Recorded(want))) r.Record.Line(l);
            }
            catch (Exception e) { Log.Write("online log: " + e.Message); }  // a room does not depend on its record
            string drawn = "";
            r.Changed += () => Ui(() =>
            {
                if (room != r && second != r || Shell.Asleep) return;
                if (r.Playing && second != null)  // the first of the two to find somebody is the one that is played
                {
                    var other = r == room ? second : room;
                    room = r;
                    second = null;
                    other.Drop();
                    app.Use(r.Of);
                }
                if (r == second) { Shell.Update(); return; }
                if (r.Playing && !gameRunning) { gameRunning = true; Shell.StopPads(); Shell.CloseDialog(); }
                if (r.State == "ready") { Shell.Sleep(); return; }  // the match is on the screen
                string now = r.State + r.Code + r.Rival;  // what changes the lines of the page, not only their values
                if (Shell.PageId == "online" && now != drawn && !Shell.DialogOpen) { drawn = now; Shell.Reopen(); }
                else Shell.Update();
            });
            r.Ended += () => Ui(() =>
            {
                if (second == r) { second = null; Shell.Update(); return; }
                if (room != r) return;
                if (second != null && !r.Playing && r.End != "cancelled") { room = second; second = null; Shell.Reopen(); return; }
                if (second != null) { second.Drop(); second = null; }
                room = null;
                bool was = gameRunning;
                gameRunning = false;
                if (Shell.Asleep) Shell.Wake();
                else { if (was) Shell.StartPads(); Shell.Reopen(); }
                Shell.Update();
                string why = r.End == "" ? "crash" : r.End;
                if (why != "left" && why != "cancelled") Shell.Message(Lang.T("page_online"), why == "crash" ? Ended(r.Exit) : Lang.Has("on_e_" + why) ? Lang.T("on_e_" + why) : Lang.T("on_e_network"));
                Offer();
            });
            try { r.Open(game(), want); }
            catch (Exception e) { if (r.Record != null) r.Record.Dispose(); if (room == null) Problem(e.Message); else Log.Write("quick match: " + e.Message); return; }
            if (room != null) { second = r; return; }
            room = r;
            Go("online");
        }

        // What explains how a session went: the picture and what was asked for. Neither names nor addresses.
        Dictionary<string, string> Recorded(Dictionary<string, string> want)
        {
            var d = new Dictionary<string, string>();
            foreach (var k in new[] { "api", "scale", "output", "window", "aspect", "isa", "present", "profile" }) d[k] = set[k];
            foreach (var k in new[] { "scope", "open", "listed", "delay", "method", "language" }) if (want.ContainsKey(k)) d["room_" + k] = want[k];
            return d;
        }

        const int NoMemory = 53;  // runtime/src/memory.cpp: what the game answers when its fixed memory is taken
        static string Ended(int code) { return code == NoMemory ? Lang.T("err_memory") : Lang.T("game_exited", code); }

        // The window stays until the game's own is there, then it goes with all it holds in memory, and comes back at the end.
        void Run(bool setup, int page = 0)
        {
            if (Busy || gameRunning) return;
            Process p;
            try { p = app.StartGame(setup, page); }
            catch (Exception e) { Problem(e.Message); return; }
            gameRunning = true;
            Shell.StopPads();
            Task.Run(() =>
            {
                for (int i = 0; i < 100 && !p.HasExited && p.MainWindowHandle == IntPtr.Zero; ++i) { Thread.Sleep(200); p.Refresh(); }
                if (!p.HasExited) Ui(() => { if (gameRunning) Shell.Sleep(); });
                p.WaitForExit();
                int code = p.ExitCode;
                p.Dispose();
                Ui(() =>
                {
                    gameRunning = false;
                    if (app.AdoptGameLanguage()) Shell.Theme.Footer = Lang.T("unofficial");
                    set.Reload();
                    if (Shell.Asleep) Shell.Wake();
                    else { Shell.StartPads(); Shell.Reopen(); }
                    if (code != 0) Problem(Ended(code));
                    Offer();
                });
            });
        }

        // Kit packages: the game is built here from the player's disc, with build tools that may have to be downloaded.
        void BuildGame()
        {
            WithTools(() => Do(Lang.T("gen_button"), app.Generate, e =>
            {
                if (e == null) Shell.Message(app.Edition.Label, Lang.T("gen_ready", app.S.Current));
                else if (!(e is OperationCanceledException)) Problem(app.LastError);
            }));
        }

        void WithTools(Action then)
        {
            if (app.Prebuilt) { then(); return; }
            var plan = app.PlanTools();
            if (plan.Need.Count == 0) { then(); return; }
            if (plan.Free < plan.Space) { Problem(Lang.T("tools_no_space", ToolchainSetup.Size(plan.Space), ToolchainSetup.Size(plan.Free), plan.Folder)); return; }
            bool consent = plan.Consent != null && !app.MicrosoftLicense;
            string text = Lang.T("tools_intro") + "\n\n" + string.Join("\n", plan.Need.Select(n => "·  " + n.Component.Name + "  (" + ToolchainSetup.Size(n.Remaining) + ")")) + "\n\n"
                + Lang.T("tools_sizes", ToolchainSetup.Size(plan.Download), ToolchainSetup.Size(plan.Space), ToolchainSetup.Size(plan.Free)) + (consent ? "\n\n" + Lang.T("tools_accept") : "");
            var picks = new List<Pick> { new Pick(Lang.T("tools_continue"), () => { if (consent) { app.MicrosoftLicense = true; Log.Write("Microsoft licence accepted in the window"); } then(); }) };
            if (consent) picks.Add(new Pick(Lang.T("tools_license", plan.Consent.Component.LicenseName), () => { Shell.OpenPath(plan.Consent.Component.LicenseUrl); WithTools(then); }));
            picks.Add(new Pick(Lang.T("cancel"), null));
            Shell.Choose(Lang.T("tools_title"), text, picks.ToArray());
        }

        // ---- Settings --------------------------------------------------------------------------------------------------

        void Config(StackPanel p)
        {
            Shell.Act(p, "disc", Lang.T("disc"), ChangeDisc, () => HasDisc ? app.Edition.Name : Lang.T("disc_missing_short"), () => HasDisc ? app.Edition.Label + "  ·  " + Path.GetFileName(app.Iso) : Lang.T("disc_none"));
            foreach (var x in new[] { "video", "controls", "saves", "system" })
            {
                string id = x;
                Shell.Act(p, id, Lang.T("page_" + id), () => Go(id), () => "›", () => Lang.T("help_" + id));
            }
            Shell.Act(p, "defaults", Lang.T("defaults"), () => Shell.Choose(Lang.T("defaults"), Lang.T("defaults_help"), new Pick(Lang.T("reset"), () => { set.Reset(); Shell.Reopen(); }), new Pick(Lang.T("cancel"), null)), () => Lang.T("reset"), () => Lang.T("defaults_help"));
        }

        // ---- Picture ---------------------------------------------------------------------------------------------------

        // The values of each setting and the menu's words for them (Spanish: Lang.M turns them into the chosen language).
        static readonly string[,] Apis = { { "auto", "Automática" }, { "vulkan", "Vulkan" }, { "d3d12", "DirectX 12" }, { "d3d11", "DirectX 11" } };
        static readonly string[,] Filters = { { "bilinear", "Bilineal" }, { "fsr", "FSR 1" }, { "lanczos", "Lanczos" } };
        static readonly string[,] Modes = { { "525p", "Progresivo 525p, 60 Hz" }, { "pal60", "PAL 60 Hz" }, { "pal50", "PAL 50 Hz (original)" } };
        static readonly string[,] ModesUs = { { "525p", "Progresivo 525p, 60 Hz" }, { "ntsc", "NTSC 60 Hz (original)" } };
        static readonly string[,] Aspects = { { "4:3", "4:3 (original)" }, { "16:9", "16:9" }, { "fill", "Llenar la pantalla" } };
        static readonly string[,] Windows = { { "fullscreen", "Completa" }, { "borderless", "Sin bordes" }, { "window", "Ventana" } };
        static readonly string[,] Outputs = { { "720", "1280 x 720" }, { "900", "1600 x 900" }, { "1080", "1920 x 1080" }, { "native", "La de la pantalla" } };
        static readonly string[,] Sharpness = { { "off", "No" }, { "soft", "Suave" }, { "medium", "Media" }, { "strong", "Fuerte" } };
        static readonly string[,] Presents = { { "mailbox", "Sin cortes, sin esperas" }, { "fifo", "Con sincronía vertical" }, { "immediate", "Inmediata (con cortes)" } };
        static readonly string[,] Monitors = { { "off", "No" }, { "fps", "Solo FPS" }, { "full", "Completo" } };
        static readonly string[,] Isas = { { "auto", "Automática" }, { "sse2", "SSE2" }, { "sse41", "SSE4.1" }, { "avx2", "AVX2" } };

        static string Name(string[,] list, string value)
        {
            for (int i = 0; i < list.GetLength(0); ++i) if (list[i, 0] == value) return Lang.M(list[i, 1]);
            return value;
        }

        void Choice(Panel p, string key, string title, string[,] list, string help, Func<bool> active = null)
        {
            Shell.Choice(p, key, Lang.M(title), Enumerable.Range(0, list.GetLength(0)).Select(i => list[i, 0]).ToArray(), () => set[key], v => set[key] = v, v => Name(list, v), () => Lang.M(help), active);
        }

        void Flag(Panel p, string key, string title, string help) { Shell.Toggle(p, key, Lang.M(title), () => set.On(key), v => set.Turn(key, v), () => Lang.M(help)); }

        void VideoMode(Panel p)
        {
            if (app.Edition == Edition.Us) Choice(p, "video", "Modo de vídeo", ModesUs, "Los dos son del propio Tekken 5. Necesita reiniciar el juego.");
            else Choice(p, "video", "Modo de vídeo", Modes, "Los tres son del propio Tekken 5. No existe progresivo a 50 Hz. Necesita reiniciar el juego.");
        }
        void Aspect(Panel p) { Choice(p, "aspect", "Formato de imagen", Aspects, "16:9 usa la vista ancha del propio juego. Si no cambia, revisa PANORÁMICO en AJUSTES DE PANTALLA."); }
        void Scale(Panel p)
        {
            Shell.Choice(p, "scale", Lang.M("Resolución interna"), GameSettings.Scales, () => set["scale"], v => set["scale"] = v, v =>
            {
                double x = double.Parse(v, CultureInfo.InvariantCulture);
                return "x" + Num(v) + "  ·  " + (int)(640 * x) + " x " + (int)(448 * x);
            }, () => Lang.M("Más alta: más nitidez y más trabajo para la gráfica. No cambia la de salida. Necesita reiniciar el juego."));
        }

        void Video(StackPanel p)
        {
            Shell.Heading(p, Lang.T("picture"));
            Scale(p);
            Choice(p, "upscale", "Escalado a la pantalla", Filters, "Bilineal: el más ligero. FSR 1 y Lanczos: bordes más definidos, más trabajo para la gráfica. Necesita reiniciar el juego.");
            Choice(p, "sharpness", "Nitidez", Sharpness, "Realza los detalles. No actúa con el escalado bilineal. Necesita reiniciar el juego.", () => set["upscale"] != "bilinear");
            Flag(p, "fxaa", "Suavizado de bordes", "Suaviza los bordes dentados y, un poco, los textos. Necesita reiniciar el juego.");
            Aspect(p);
            Shell.Heading(p, Lang.T("screen"));
            VideoMode(p);
            Choice(p, "window", "Pantalla", Windows, "Completa usa la resolución de salida; Sin bordes, la del escritorio. F11 cambia en el juego.");
            Choice(p, "output", "Resolución de salida", Outputs, "La de la pantalla o la ventana. Si la pantalla no tiene ese modo, se usa el suyo.", () => set["window"] != "borderless");
            if (Shown("present")) Choice(p, "present", "Sincronización de imagen", Presents, "Recomendada: sin cortes, sin esperas. Necesita reiniciar el juego.");
            if (Shown("api")) Choice(p, "api", "Tecnología gráfica", Apis, "Automática elige la adecuada para tu gráfica. Las tres dan la misma imagen. Necesita reiniciar el juego.");
        }

        void Controls(StackPanel p)
        {
            Shell.Heading(p, Lang.T("sound"));
            Shell.Slider(p, "volume", Lang.M("Volumen"), 0, 100, 5, () => set.Number("volume"), v => set["volume"] = v.ToString(CultureInfo.InvariantCulture), " %");
            if (Shown("audio_ms")) Shell.Slider(p, "audio_ms", Lang.M("Retardo del sonido"), 20, 200, 5, () => set.Number("audio_ms"), v => set["audio_ms"] = v.ToString(CultureInfo.InvariantCulture), " ms", () => Lang.M("Súbelo solo si el sonido se corta. Necesita reiniciar el juego."));
            Shell.Heading(p, Lang.T("controls"));
            for (int i = 1; i <= 2; ++i)
            {
                int player = i;
                Shell.Act(p, "buttons" + i, Lang.T("buttons") + "  ·  " + Lang.T("player", i), () => Run(true, 4 + player), () => Lang.T("open"), () => Lang.T("buttons_help"), () => app.GameReady() && !gameRunning);
            }
            Flag(p, "rumble", "Vibración", "Actívala también en el juego: OPCIONES, CONFIGURACIÓN DEL MANDO.");
            Shell.Slider(p, "deadzone", Lang.M("Zona muerta del stick"), 0, 50, 1, () => set.Number("deadzone"), v => set["deadzone"] = v.ToString(CultureInfo.InvariantCulture), " %", () => Lang.M("Cuánto hay que mover el stick para que el juego lo note."));
        }

        void SystemPage(StackPanel p)
        {
            Shell.Heading(p, "Launcher");
            Shell.Choice(p, "language", Lang.T("language"), Lang.Codes, () => Lang.Code, v =>
            {
                Lang.Set(v);
                app.Language = v;
                Ui(() => { Rebuild("system"); Shell.Window.UpdateLayout(); Shell.Rows.First(r => r.Id == "language").Focus(); });
            }, v => Lang.Names[Array.IndexOf(Lang.Codes, v)], () => Lang.T("language_note"));
            Shell.Toggle(p, "animation", Lang.T("animation"), () => Shell.Animated, v => { app.SetSetting("animation", v ? "1" : "0"); Shell.Animation(v); }, () => Lang.T("animation_help"));
            Shell.Toggle(p, "advanced", Lang.T("advanced"), () => app.Setting("advanced", "0") == "1", v => { app.SetSetting("advanced", v ? "1" : "0"); Ui(() => { Shell.Reopen(); Shell.Rows.First(r => r.Id == "advanced").Focus(); }); }, () => Lang.T("advanced_help"));
            Shell.Heading(p, Lang.T("performance"));
            Choice(p, "monitor", "Monitor de rendimiento", Monitors, "Muestra sobre el juego los fotogramas por segundo o todas las medidas.");
            if (Shown("isa")) Choice(p, "isa", "Modo del procesador", Isas, "Automática elige la mejor de este procesador. Necesita reiniciar el juego.");
            if (Shown("profile")) Flag(p, "profile", "Registro técnico de imagen", "Solo para investigar un problema: escribe medidas mientras juegas. Necesita reiniciar el juego.");
            Flag(p, "fast_boot", "Arranque rápido", "Se salta por ti el minijuego StarBlade del principio. No: arranque original.");
            Shell.Heading(p, Lang.T("files"));
            Shell.Act(p, "user_folder", Lang.T("user_folder"), () => { Directory.CreateDirectory(app.P.Game); Shell.OpenPath(app.P.Game); }, () => Lang.T("open"));
            Shell.Act(p, "diagnostics", Lang.T("diag_button"), SaveDiagnostics, () => Lang.T("create"));
        }

        void SaveDiagnostics()
        {
            var d = new Microsoft.Win32.SaveFileDialog { Filter = Lang.T("diag_filter") + " (*.txt)|*.txt", FileName = "Tekken5NativeRecomp-diagnostics.txt" };
            if (d.ShowDialog(Shell.Window) != true) return;
            Diagnostics.Save(app, d.FileName);
            Shell.Message(Lang.T("diag_button"), Lang.T("diag_saved", d.FileName));
        }

        // ---- Benchmark: IronAdvisor ------------------------------------------------------------------------------------------------

        // Once, before the first game, unless the player already has settings of their own from an older version.
        bool AdvisorOffers()
        {
            if (Advised != null || app.Setting("advisor", "") != "") return false;
            return !Directory.Exists(Path.Combine(app.P.Game, "shaders"));  // never played here
        }

        // The last measurement with the edition in use.
        AdvisorRecord Advised
        {
            get
            {
                if (adviceOf != app.Edition) { advice = AdvisorRecord.Load(app.P); adviceOf = app.Edition; }
                return advice;
            }
        }

        void Advice(StackPanel p)
        {
            var a = Advised;
            Shell.Act(p, "measure", Lang.T("adv_again"), Measure, () => Lang.T("adv_run"), () => Lang.T("adv_again_help"), () => HasDisc && app.GameReady() && !gameRunning);
            if (a == null) { Shell.Paragraph(p, Lang.T("adv_intro")); return; }
            if (!a.Applied) Shell.Act(p, "apply", Lang.T("adv_recommended"), () => { a.Apply(app.P); Shell.Reopen(); }, () => Lang.T("adv_apply"));
            Shell.Heading(p, Lang.T("adv_recommended"));
            Shell.Paragraph(p, a.Text(), "#FFFFFF");
            Shell.Heading(p, Lang.T("adv_machine"));
            foreach (var l in a.MachineLines) Shell.Paragraph(p, l);
            if (!Advanced || a.ResultLines.Count == 0) return;
            Shell.Heading(p, Lang.T("adv_results") + "  ·  " + a.When);
            foreach (var l in a.ResultLines) Shell.Paragraph(p, l);
        }

        void Measure()
        {
            if (Busy || gameRunning) return;
            if (!app.DiscReady && !(HasDisc && app.Prebuilt)) { Shell.Message(Lang.T("page_advisor"), Lang.T("adv_needs_disc")); return; }
            AdvisorRecord record = null;
            Do(Lang.T("page_advisor"), cancel =>
            {
                if (!app.DiscReady) app.Prepare(cancel);
                record = AdvisorRecord.Measure(app, cancel, Report);
            }, e =>
            {
                Shell.Window.Activate();
                if (e is OperationCanceledException) return;
                if (e != null) { Problem(e.Message); return; }
                advice = record;
                adviceOf = app.Edition;
                app.SetSetting("advisor", "done");
                Go("advisor");
                Shell.Choose(Lang.T("adv_recommended"), record.Text(), new Pick(Lang.T("adv_apply"), () => { record.Apply(app.P); Shell.Reopen(); }), new Pick(Lang.T("adv_keep"), null));
            });
        }

        // ---- Memory card -------------------------------------------------------------------------------------------------

        void Saves(StackPanel p)
        {
            Shell.Heading(p, Lang.T("card_file"));
            Shell.Toggle(p, "memory_card", Lang.M("Tarjeta de memoria"), () => set.On("memory_card"), v => set.Turn("memory_card", v), () => Lang.M("Tarjeta de 8 MB en la ranura 1, en la carpeta user. Necesita reiniciar el juego."));
            bool there = CardCopies.Whole(card.Card);
            if (there) Shell.Act(p, "copy", Lang.T("copy_now"), () => { card.Make(); Shell.Reopen(); }, () => Lang.T("create"), null, () => !gameRunning);
            else Shell.Paragraph(p, Lang.T("card_none"));
            Shell.Paragraph(p, Lang.T("modes_card"));
            var all = card.All();
            string pending = card.PendingName;
            Shell.Heading(p, Lang.T("copies", all.Count));
            foreach (var x in all)
            {
                var f = x;
                string when = f.LastWriteTime.ToString("g", CultureInfo.GetCultureInfo(Lang.Code));
                Shell.Act(p, "copy:" + f.Name, when, () =>
                {
                    if (f.Name == pending) Shell.Choose(when, Lang.T("restore_pending"), new Pick(Lang.T("restore_cancel"), () => { card.CancelRestore(); Shell.Reopen(); }), new Pick(Lang.T("close"), null));
                    else Shell.Choose(when, Lang.T("restore_help"), new Pick(Lang.T("restore"), () => { card.Restore(f.Name); Shell.Reopen(); }), new Pick(Lang.T("cancel"), null));
                }, () => Lang.T("restore"), () => f.Name == pending ? Lang.T("restore_pending") : f.Name, () => !gameRunning);
            }
        }

        // ---- Cheats: IronCheats --------------------------------------------------------------------------------------------------

        void Cheats(StackPanel p)
        {
            Shell.Toggle(p, "enabled", Lang.M("Trucos activados"), () => set.CheatsOn, v => set.SetCheat("enabled", v ? "1" : "0"), () => Lang.M("Interruptor general. Apagado, el juego es exactamente el original. Al usar un truco, la sesión deja de guardarse en la tarjeta."));
            for (int i = 1; i <= 2; ++i)
            {
                string key = "p" + i + ".damage";
                Shell.Choice(p, key, Lang.M("Daño de P" + i), GameSettings.Damages, () => set.Cheat(key), v => set.SetCheat(key, v), v => "x" + Num(v), () => Lang.M("Multiplica el daño que hace el jugador " + key[1] + ". Se aplica al golpe siguiente."), () => set.CheatsOn);
            }
            Cheat(p, "p1.infinite_health", "Vida infinita P1", "El jugador 1 no pierde vida. Los golpes y sus efectos se ven igual.");
            Cheat(p, "p2.infinite_health", "Vida infinita P2", "El jugador 2 no pierde vida. Los golpes y sus efectos se ven igual.");
            Cheat(p, "p1.one_hit_ko", "KO de un golpe P1", "Cualquier daño que haga el jugador 1 deja al rival sin vida.");
            Cheat(p, "p2.one_hit_ko", "KO de un golpe P2", "Cualquier daño que haga el jugador 2 deja al rival sin vida.");
            Cheat(p, "infinite_time", "Tiempo infinito", "El reloj del asalto no avanza. El ritmo del juego no cambia.");
            Shell.Paragraph(p, Lang.T("cheats_live"));
        }

        void Cheat(Panel p, string id, string title, string help)
        {
            Shell.Toggle(p, id, Lang.M(title), () => set.Cheat(id) == "1", v => set.SetCheat(id, v ? "1" : "0"), () => Lang.M(help), () => set.CheatsOn);
        }

        // ---- Updates ------------------------------------------------------------------------------------------------------

        static string NotesText(UpdateOffer o)
        {
            string n = o.Manifest.NotesFor(Lang.Code);
            return (string.IsNullOrEmpty(n) ? o.Body ?? "" : n).Replace("\r\n", "\n");
        }

        void Updates(StackPanel p)
        {
            Shell.Paragraph(p, Lang.T("installed_version", app.S.Current) + (updates == "" ? "" : "\n" + updates), "#FFFFFF");
            if (Paths.Managed) return;
            Func<bool> can = () => !Busy && !gameRunning;
            if (app.Offer != null) Shell.Act(p, "offer", Lang.T("new_version"), ShowOffer, () => Lang.T("see"), () => "v" + app.S.Current + "  →  v" + app.Offer.Version, can);
            Shell.Act(p, "check", Lang.T("check_now"), CheckUpdates, null, null, can);
            Shell.Toggle(p, "auto_update", Lang.T("auto_update"), () => app.AutoUpdate, v => app.AutoUpdate = v);
            Shell.Choice(p, "channel", Lang.T("channel"), new[] { "stable", "preview" }, () => app.Channel, v => app.Channel = v, v => Lang.T("channel_" + v));
            if (app.PreviousUsable) Shell.Act(p, "rollback", Lang.T("rollback", app.S.Previous), Rollback, null, null, can);
        }

        void About(StackPanel p)
        {
            Shell.Paragraph(p, "Tekken 5 Native Recomp  v" + app.S.Current + (BuildInfo.Channel == "stable" ? "" : "  ·  " + BuildInfo.Channel), "#FFFFFF");
            Shell.Paragraph(p, Lang.T("credits"));
            Shell.Act(p, "legal", Lang.T("legal_title"), () => Shell.Message(Lang.T("legal_title"), Lang.T("legal_text")), () => Lang.T("see"));
            string licenses = Path.Combine(app.P.Version(app.S.Current), "licenses");
            if (Directory.Exists(licenses)) Shell.Act(p, "licenses", Lang.T("licenses"), () => Shell.OpenPath(licenses), () => Lang.T("open"));
            Shell.Act(p, "repository", Lang.T("repository"), () => Shell.OpenPath("https://github.com/Isaaki87/Tekken5NativeRecomp"), () => Lang.T("open"));
        }

        static string Reason(Exception e) { return Lang.T("offline", e is WebException ? ((WebException)e).Status.ToString() : e.Message); }

        void CheckUpdates()
        {
            UpdateOffer offer = null;
            Do(Lang.T("page_updates"), cancel => { Report(Lang.T("checking"), -1); offer = app.Check(false); }, e =>
            {
                if (e is OperationCanceledException) return;
                updates = e != null ? Reason(e) : offer == null ? Lang.T("up_to_date") : Lang.T("available", offer.Version);
                Shell.Reopen();
                if (offer != null) ShowOffer();
            });
        }

        // At the start, behind the menu. What it finds installs itself, unless the player is already doing something.
        async void CheckQuietly()
        {
            if (looking) return;
            looking = true;
            UpdateOffer offer = null;
            Exception failure = null;
            try { offer = await Task.Run(() => app.Check(true)); }
            catch (Exception e) { failure = e; }
            looking = false;
            updates = failure != null ? Reason(failure) : offer == null ? Lang.T("up_to_date") : Lang.T("available", offer.Version);
            if (Busy || gameRunning || Shell.Asleep) return;
            Shell.Reopen();
            if (offer != null && !Shell.DialogOpen) Install();
        }

        void ShowOffer()
        {
            var o = app.Offer;
            if (o != null) Shell.Choose(Lang.T("whats_new", o.Version), NotesText(o), new Pick(Lang.T("install"), Install), new Pick(Lang.T("later"), null));
        }

        void Install()
        {
            var offer = app.Offer;
            if (offer == null || gameRunning) return;
            if (offer.Manifest.Prebuilt || !app.GameReady() && !File.Exists(app.Iso)) InstallNow(offer);
            else WithTools(() => InstallNow(offer));
        }

        void InstallNow(UpdateOffer offer)
        {
            var r = UpdateResult.None;
            Do(Lang.T("installing", offer.Version), cancel => r = app.Install(offer, cancel), e =>
            {
                if (r == UpdateResult.Failed || r == UpdateResult.NeedDisc) { updates = app.LastError; Problem(app.LastError); }
                if (r != UpdateResult.Installed && r != UpdateResult.InstalledRestart) return;
                app.Offer = null;
                updates = Lang.T("installed_ok", app.S.Current);
                if (r == UpdateResult.InstalledRestart) { app.SwapAndRestart(); Shell.Window.Close(); return; }
                Rebuild(Shell.PageId);
                Shell.Message(Lang.T("page_updates"), updates);
            });
        }

        void Rollback()
        {
            Shell.Choose(Lang.T("rollback", app.S.Previous), Lang.T("rollback_ask", app.S.Previous), new Pick(Lang.T("rollback", app.S.Previous), () =>
            {
                if (!app.Rollback()) return;
                app.Offer = null;
                updates = Lang.T("rollback_done", app.S.Current);
                Rebuild("updates");
                Shell.FocusFirst();
            }), new Pick(Lang.T("cancel"), null));
        }
    }

    // The player's disc images somewhere on this PC, of either edition: by their exact size and the name of their program.
    // The whole image is checked later, as any other.
    static class DiscFinder
    {
        static readonly string[] Skip = { "windows", "program files", "program files (x86)", "programdata", "$recycle.bin", "system volume information", "appdata", "node_modules", ".git", "recovery", "perflogs" };

        public static List<string> Find(string root, string known, TimeSpan limit, CancellationToken cancel)
        {
            var places = new List<string>();
            Action<string> add = d => { if (!string.IsNullOrEmpty(d) && Directory.Exists(d) && !places.Contains(d, StringComparer.OrdinalIgnoreCase)) places.Add(d); };
            if (!string.IsNullOrEmpty(known)) add(Path.GetDirectoryName(known));
            add(root);
            add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads"));
            add(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory));
            add(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments));
            foreach (var d in DriveInfo.GetDrives())
                if (d.IsReady && (d.DriveType == DriveType.Fixed || d.DriveType == DriveType.Removable)) add(d.RootDirectory.FullName);
            var found = new List<string>();
            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            var clock = Stopwatch.StartNew();
            var queue = new Queue<KeyValuePair<string, int>>(places.Select(x => new KeyValuePair<string, int>(x, 0)));  // by levels: the nearest first
            while (queue.Count > 0 && clock.Elapsed < limit)
            {
                cancel.ThrowIfCancellationRequested();
                var at = queue.Dequeue();
                if (!seen.Add(at.Key.TrimEnd('\\'))) continue;
                try
                {
                    foreach (var f in Directory.EnumerateFiles(at.Key, "*.iso")) if (!found.Contains(f, StringComparer.OrdinalIgnoreCase) && Edition.Candidate(f)) found.Add(f);
                    if (at.Value < 4)
                        foreach (var d in new DirectoryInfo(at.Key).EnumerateDirectories())
                            if ((d.Attributes & (FileAttributes.ReparsePoint | FileAttributes.System)) == 0 && !Skip.Contains(d.Name.ToLowerInvariant())) queue.Enqueue(new KeyValuePair<string, int>(d.FullName, at.Value + 1));
                }
                catch (UnauthorizedAccessException) { }
                catch (IOException) { }
            }
            return found;
        }
    }
}
