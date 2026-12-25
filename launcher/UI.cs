// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Tekken 5's pages on the shared window (iron/Shell.cs): the disc and the game, the settings of tekken5.ini, IronAdvisor,
// the memory card's copies, IronCheats and the updates. What they do is App's; nothing here touches a version's files.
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
        const string Good = "#7FD89A", Bad = "#FF9A86";
        public readonly Shell Shell;
        readonly App app;
        readonly GameSettings set;
        readonly CardCopies card;
        CancellationTokenSource work;  // not null: something is being done, and can be cancelled
        bool gameRunning;
        string status = "", statusColor = Good, updates = "";
        TextBlock statusText;
        ProgressBar bar;
        AdvisorRecord advice;

        bool Busy { get { return work != null; } }

        public MainWindow(App app, bool afterUpdate)
        {
            this.app = app;
            set = new GameSettings(app.P);
            card = new CardCopies(app.P);
            advice = AdvisorRecord.Load(app.P);
            BitmapFrame icon;
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("t5.ico")) icon = BitmapFrame.Create(s, BitmapCreateOptions.PreservePixelFormat, BitmapCacheOption.OnLoad);
            Shell = new Shell(new Theme { Title = "Tekken 5 Native Recomp", Brand = "TEKKEN 5", Icon = icon }, k => Lang.T(k));
            Shell.Failed = e => { Log.Write("window: " + e); Shell.Message(Lang.T("problem"), e.Message); };
            Shell.MayClose = () => { if (work != null) work.Cancel(); return true; };
            foreach (var x in new[] { "play", "video", "controls", "advisor", "system", "saves", "cheats", "about" })
            {
                string id = x;
                Shell.Pages.Add(new IronLauncher.Page { Id = id, Title = () => Lang.T("page_" + id), Build = p => BuildPage(id, p) });
            }
            if (afterUpdate) Say(Lang.T("installed_ok", app.S.Current));
            updates = Paths.Managed ? Lang.T("managed_updates") : app.AutoUpdate ? "" : Lang.T("updates_off");
            Rebuild("play");
            Shell.Window.Activated += (s, e) => { if (!Busy && !Shell.DialogOpen) { set.Reload(); Shell.Update(); } };  // the game's own menu may have changed them
            Shell.Window.Loaded += (s, e) => Startup();
        }

        void Rebuild(string page)
        {
            Shell.Theme.Footer = "v" + app.S.Current + (BuildInfo.Channel == "stable" ? "" : " · " + BuildInfo.Channel) + "\n" + Lang.T("unofficial");
            Shell.Build(page);
        }

        void Startup()
        {
            Shell.FocusFirst();
            if (!Paths.Managed && app.AutoUpdate) CheckUpdates(true);
        }

        void Ui(Action a) { Shell.Window.Dispatcher.BeginInvoke(a); }
        void Say(string text, string color = Good) { status = text; statusColor = color; if (statusText != null) { statusText.Visibility = text == "" ? Visibility.Collapsed : Visibility.Visible; statusText.Text = text; statusText.Foreground = Shell.Color(color); } }

        void Report(string text, double f)
        {
            Ui(() =>
            {
                if (!Busy) return;
                Say(text, "#C9CAD2");
                if (bar == null) return;
                bar.IsIndeterminate = f < 0;
                if (f >= 0) bar.Value = Math.Min(1, f);
            });
        }

        // Work away from the window: the page shows its progress and a button to stop it.
        async void Do(Action<CancellationToken> action, Action<Exception> then)
        {
            if (Busy) { Say(Lang.T("busy")); return; }
            work = new CancellationTokenSource();
            app.Progress = Report;
            Say("");
            Shell.Reopen();
            Exception failure = null;
            var token = work.Token;
            try { await Task.Run(() => action(token)); }
            catch (Exception e) { failure = e; }
            work.Dispose();
            work = null;
            Say("");
            if (failure != null && !(failure is OperationCanceledException)) Log.Write("window: " + failure.Message);
            Shell.Guard(() => then(failure));
            Shell.Reopen();
        }

        void BuildPage(string id, StackPanel p)
        {
            statusText = null;
            bar = null;
            set.Reload();
            switch (id)
            {
                case "play": Play(p); break;
                case "video": Video(p); break;
                case "controls": Controls(p); break;
                case "advisor": Advice(p); break;
                case "system": SystemPage(p); break;
                case "saves": Saves(p); break;
                case "cheats": Cheats(p); break;
                default: About(p); break;
            }
        }

        void Working(Panel p)
        {
            bar = Shell.Progress(Busy);
            bar.IsIndeterminate = Busy;
            p.Children.Add(bar);
        }

        TextBlock StatusLine(Panel p)
        {
            statusText = Shell.Label(status, 13.5, statusColor);
            statusText.Margin = new Thickness(0, 0, 0, 10);
            statusText.Visibility = status == "" ? Visibility.Collapsed : Visibility.Visible;
            p.Children.Add(statusText);
            return statusText;
        }

        // ---- Play ----------------------------------------------------------------------------------------------------

        bool HasDisc { get { return !string.IsNullOrEmpty(app.Iso) && File.Exists(app.Iso); } }

        void Play(StackPanel p)
        {
            bool ready = app.GameReady(), can = !Busy && !gameRunning;
            string state = Busy ? "st_busy" : gameRunning ? "st_running" : !HasDisc ? "st_nodisc" : !ready ? (app.Prebuilt ? "st_damaged" : "st_build") : app.Prebuilt && !app.DiscReady ? "st_check" : "st_ready";
            var c = new StackPanel();
            c.Children.Add(Shell.Label(Lang.T(state), 22, "#FFFFFF", true));
            string about = !HasDisc ? (string.IsNullOrEmpty(app.Iso) ? Lang.T("disc_none") : Lang.T("disc_missing", app.Iso)) : !ready ? Lang.T(app.Prebuilt ? "not_verified" : "gen_needed", "tekken5.exe") : Summary();
            var line = Shell.Label(about, 13.5);
            line.Margin = new Thickness(0, 3, 0, 12);
            c.Children.Add(line);
            StatusLine(c);
            Working(c);
            var buttons = new WrapPanel();
            if (Busy) buttons.Children.Add(Shell.Command(Lang.T("cancel"), () => work.Cancel()));
            else if (!HasDisc)
            {
                buttons.Children.Add(Shell.Command(Lang.T("find_disc"), FindDisc, true));
                buttons.Children.Add(Shell.Command(Lang.T("pick_disc"), PickDisc));
            }
            else
            {
                var b = Shell.Command(Lang.T(ready || app.Prebuilt ? "play" : "gen_button").ToUpperInvariant(), ready || app.Prebuilt ? (Action)StartGame : BuildGame, true);
                b.FontSize = 21;
                b.MinWidth = 240;
                b.MinHeight = 58;
                b.IsEnabled = can && (ready || !app.Prebuilt);
                buttons.Children.Add(b);
            }
            c.Children.Add(buttons);
            p.Children.Add(Shell.Card(c, ready && HasDisc));
            if (app.Offer != null && !Busy) Shell.Act(p, "offer", Lang.T("new_version"), ShowOffer, () => Lang.T("see"), () => "v" + app.S.Current + "  →  v" + app.Offer.Version);
            if (set.CheatsActive) Shell.Paragraph(p, Lang.T("cheats_on"), "#F6B9C0");
            Shell.Heading(p, Lang.T("quick"));
            VideoMode(p);
            Scale(p);
            Aspect(p);
            if (HasDisc)
            {
                Shell.Heading(p, Lang.T("disc"));
                Shell.Act(p, "disc", Path.GetFileName(app.Iso), () => Shell.Choose(Lang.T("disc"), app.Iso, new Pick(Lang.T("pick_disc"), PickDisc), new Pick(Lang.T("find_disc"), FindDisc), new Pick(Lang.T("cancel"), null)),
                    () => Lang.T("change"), () => app.DiscReady ? Lang.T("disc_ok") : "", () => can);
            }
        }

        string Summary()
        {
            return string.Join("  ·  ", Name(Apis, set["api"]), "x" + Num(set["scale"]), Name(Filters, set["upscale"]), Name(Modes, set["video"]), Name(Aspects, set["aspect"]));
        }

        static string Num(string scale) { return Lang.Code == "en" ? scale : scale.Replace('.', ','); }

        void PickDisc()
        {
            var d = new Microsoft.Win32.OpenFileDialog { Filter = Lang.T("disc_filter") + " (*.iso;*.bin;*.img)|*.iso;*.bin;*.img", CheckFileExists = true };
            if (HasDisc) d.InitialDirectory = Path.GetDirectoryName(app.Iso);
            if (d.ShowDialog(Shell.Window) == true) UseDisc(d.FileName);
        }

        void UseDisc(string file)
        {
            app.Iso = file;
            Say("");
            Shell.Open("play");
            Shell.FocusFirst();
        }

        void FindDisc()
        {
            List<string> found = null;
            Do(cancel => { Report(Lang.T("searching"), -1); found = DiscFinder.Find(app.P.Root, app.Iso, TimeSpan.FromSeconds(25), cancel); }, e =>
            {
                if (e is OperationCanceledException) return;
                if (e != null) throw e;
                if (found.Count == 0) Shell.Choose(Lang.T("find_disc"), Lang.T("disc_not_found"), new Pick(Lang.T("pick_disc"), PickDisc), new Pick(Lang.T("cancel"), null));
                else if (found.Count == 1) UseDisc(found[0]);
                else Shell.Choose(Lang.T("disc_found"), "", found.Take(8).Select(f => new Pick(Path.GetFileName(f) + "\n" + Path.GetDirectoryName(f), () => UseDisc(f))).Concat(new[] { new Pick(Lang.T("cancel"), null) }).ToArray());
            });
        }

        // The disc is checked whole once; then the game starts, or IronAdvisor offers itself the first time.
        void StartGame()
        {
            if (Busy || gameRunning) return;
            if (app.Prebuilt && !app.DiscReady)
            {
                Do(app.Prepare, e =>
                {
                    if (e == null) StartGame();
                    else if (!(e is OperationCanceledException)) Say(app.LastError, Bad);
                });
                return;
            }
            if (AdvisorOffers())
            {
                Shell.Choose(Lang.T("adv_title"), Lang.T("adv_intro"), new Pick(Lang.T("adv_run"), Measure), new Pick(Lang.T("adv_skip"), () => { app.SetSetting("advisor", "skipped"); Run(false); }));
                return;
            }
            Run(false);
        }

        void Run(bool setup, int page = 0)
        {
            if (Busy || gameRunning) return;
            Process p;
            try { p = app.StartGame(setup, page); }
            catch (Exception e) { Say(e.Message, Bad); Shell.Open("play"); return; }
            gameRunning = true;
            Say(Lang.T("game_running"));
            Shell.StopPads();
            Shell.Reopen();
            Task.Run(() =>
            {
                p.WaitForExit();
                int code = p.ExitCode;
                p.Dispose();
                Ui(() =>
                {
                    gameRunning = false;
                    Shell.StartPads();
                    if (app.AdoptGameLanguage()) Rebuild(Shell.PageId);
                    Say(code == 0 ? "" : Lang.T("game_exited", code), Bad);
                    Shell.Reopen();
                });
            });
        }

        // Kit packages: the game is built here from the player's disc, with build tools that may have to be downloaded.
        void BuildGame()
        {
            WithTools(() => Do(app.Generate, e =>
            {
                if (e == null) Say(Lang.T("gen_ready", app.S.Current));
                else if (!(e is OperationCanceledException)) Say(app.LastError, Bad);
            }));
        }

        void WithTools(Action then)
        {
            if (app.Prebuilt) { then(); return; }
            var plan = app.PlanTools();
            if (plan.Need.Count == 0) { then(); return; }
            if (plan.Free < plan.Space) { Say(Lang.T("tools_no_space", ToolchainSetup.Size(plan.Space), ToolchainSetup.Size(plan.Free), plan.Folder), Bad); return; }
            bool consent = plan.Consent != null && !app.MicrosoftLicense;
            string text = Lang.T("tools_intro") + "\n\n" + string.Join("\n", plan.Need.Select(n => "·  " + n.Component.Name + "  (" + ToolchainSetup.Size(n.Remaining) + ")")) + "\n\n"
                + Lang.T("tools_sizes", ToolchainSetup.Size(plan.Download), ToolchainSetup.Size(plan.Space), ToolchainSetup.Size(plan.Free)) + (consent ? "\n\n" + Lang.T("tools_accept") : "");
            var picks = new List<Pick> { new Pick(Lang.T("tools_continue"), () => { if (consent) { app.MicrosoftLicense = true; Log.Write("Microsoft licence accepted in the window"); } then(); }) };
            if (consent) picks.Add(new Pick(Lang.T("tools_license", plan.Consent.Component.LicenseName), () => { Shell.OpenPath(plan.Consent.Component.LicenseUrl); WithTools(then); }));
            picks.Add(new Pick(Lang.T("cancel"), null));
            Shell.Choose(Lang.T("tools_title"), text, picks.ToArray());
        }

        // ---- Picture ---------------------------------------------------------------------------------------------------

        // The values of each setting and the menu's words for them (Spanish: Lang.M turns them into the chosen language).
        static readonly string[,] Apis = { { "auto", "Automática" }, { "vulkan", "Vulkan" }, { "d3d12", "DirectX 12" }, { "d3d11", "DirectX 11" } };
        static readonly string[,] Filters = { { "bilinear", "Bilineal" }, { "fsr", "FSR 1" }, { "lanczos", "Lanczos" } };
        static readonly string[,] Modes = { { "pal50", "PAL 50 Hz (original)" }, { "pal60", "PAL 60 Hz" }, { "525p", "Progresivo 525p, 60 Hz" } };
        static readonly string[,] Aspects = { { "4:3", "4:3 (original)" }, { "16:9", "16:9" }, { "fill", "Llenar la pantalla" } };
        static readonly string[,] Windows = { { "fullscreen", "Completa" }, { "borderless", "Completa sin cambiar de modo" }, { "window", "Ventana" } };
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

        void VideoMode(Panel p) { Choice(p, "video", "Modo de vídeo", Modes, "Los tres son del propio Tekken 5. No existe progresivo a 50 Hz. Necesita reiniciar el juego."); }
        void Aspect(Panel p) { Choice(p, "aspect", "Formato de imagen", Aspects, "La consola recibe el formato al arrancar. Si el juego conserva otro ajuste, revisa PANORÁMICO en AJUSTES DE PANTALLA."); }
        void Scale(Panel p)
        {
            Shell.Choice(p, "scale", Lang.M("Resolución interna"), GameSettings.Scales, () => set["scale"], v => set["scale"] = v, v =>
            {
                double x = double.Parse(v, CultureInfo.InvariantCulture);
                return "x" + Num(v) + "  ·  " + (int)(640 * x) + " x " + (int)(448 * x);
            }, () => Lang.M("Veces la de PS2 (640x448). Independiente de la salida. Necesita reiniciar el juego."));
        }

        void Video(StackPanel p)
        {
            Shell.Heading(p, Lang.T("picture"));
            Scale(p);
            Choice(p, "upscale", "Escalado a la pantalla", Filters, "Bilineal: el más ligero. FSR 1 y Lanczos: bordes más definidos, más trabajo para la gráfica. Necesita reiniciar el juego.");
            Choice(p, "sharpness", "Nitidez", Sharpness, "Realce RCAS de FSR. No actúa con el escalado bilineal. Necesita reiniciar el juego.", () => set["upscale"] != "bilinear");
            Flag(p, "fxaa", "Suavizado de bordes", "FXAA. Suaviza también un poco los textos. Necesita reiniciar el juego.");
            Aspect(p);
            Shell.Heading(p, Lang.T("screen"));
            VideoMode(p);
            Choice(p, "window", "Pantalla", Windows, "Completa usa la resolución de salida. La segunda deja el escritorio como está. F11 cambia en el juego.");
            Choice(p, "output", "Resolución de salida", Outputs, "La de la pantalla o la ventana. Si la pantalla no tiene ese modo, se usa el suyo.", () => set["window"] != "borderless");
            Choice(p, "present", "Presentación", Presents, "Recomendada: sin cortes, sin esperas. Necesita reiniciar el juego.");
            Choice(p, "api", "API gráfica", Apis, "Automática: Vulkan, luego DirectX 12, luego 11, según lo que tenga la tarjeta. Las tres dan la misma imagen. Necesita reiniciar el juego.");
        }

        void Controls(StackPanel p)
        {
            Shell.Heading(p, Lang.T("sound"));
            Shell.Slider(p, "volume", Lang.M("Volumen"), 0, 100, 5, () => set.Number("volume"), v => set["volume"] = v.ToString(CultureInfo.InvariantCulture), " %");
            Shell.Slider(p, "audio_ms", Lang.M("Colchón de audio"), 20, 200, 5, () => set.Number("audio_ms"), v => set["audio_ms"] = v.ToString(CultureInfo.InvariantCulture), " ms", () => Lang.M("Menos: menor retardo. Más: más margen ante tirones. Necesita reiniciar el juego."));
            Shell.Heading(p, Lang.T("controls"));
            for (int i = 1; i <= 2; ++i)
            {
                int player = i;
                Shell.Act(p, "buttons" + i, Lang.T("buttons") + "  ·  " + Lang.T("player", i), () => Run(true, 4 + player), () => Lang.T("open"), () => Lang.T("buttons_help"), () => app.GameReady() && !Busy && !gameRunning);
            }
            Flag(p, "rumble", "Vibración", "Actívala también en el juego: OPCIONES, CONFIGURACIÓN DEL MANDO.");
            Shell.Slider(p, "deadzone", Lang.M("Zona muerta del stick"), 0, 50, 1, () => set.Number("deadzone"), v => set["deadzone"] = v.ToString(CultureInfo.InvariantCulture), " %");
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
            Shell.Heading(p, Lang.T("performance"));
            Choice(p, "monitor", "Monitor de rendimiento", Monitors, "Se ve sobre el juego. Para medir sin influir, déjalo apagado: el registro se guarda igual.");
            Choice(p, "isa", "Instrucciones (ISA)", Isas, "Automática elige la mejor de este procesador. Necesita reiniciar el juego.");
            Flag(p, "profile", "Medidas del renderizador", "IronProfile: una línea de medidas por segundo en user/logs. Apagado no cuesta nada. Necesita reiniciar el juego.");
            Flag(p, "fast_boot", "Arranque rápido", "Pasa StarBlade pulsando START por ti en cuanto el juego lo permite. No: arranque original.");
            Shell.Heading(p, Lang.T("files"));
            Shell.Act(p, "user_folder", Lang.T("user_folder"), () => { Directory.CreateDirectory(app.P.User); Shell.OpenPath(app.P.User); }, () => Lang.T("open"));
            Shell.Act(p, "diagnostics", Lang.T("diag_button"), SaveDiagnostics, () => Lang.T("create"));
            Shell.Act(p, "defaults", Lang.T("defaults"), () => Shell.Choose(Lang.T("defaults"), Lang.T("defaults_help"), new Pick(Lang.T("reset"), () => { set.Reset(); Shell.Reopen(); }), new Pick(Lang.T("cancel"), null)), () => Lang.T("reset"), () => Lang.T("defaults_help"));
            StatusLine(p);
        }

        void SaveDiagnostics()
        {
            var d = new Microsoft.Win32.SaveFileDialog { Filter = Lang.T("diag_filter") + " (*.txt)|*.txt", FileName = "Tekken5NativeRecomp-diagnostics.txt" };
            if (d.ShowDialog(Shell.Window) != true) return;
            Diagnostics.Save(app, d.FileName);
            Say(Lang.T("diag_saved", d.FileName));
        }

        // ---- IronAdvisor ------------------------------------------------------------------------------------------------

        // Once, before the first game, unless the player already has settings of their own from an older version.
        bool AdvisorOffers()
        {
            if (advice != null || Setting("advisor") != "") return false;
            return !Directory.Exists(Path.Combine(app.P.User, "shaders"));  // never played here
        }

        string Setting(string key) { return app.Setting(key, ""); }

        void Advice(StackPanel p)
        {
            var c = new StackPanel();
            c.Children.Add(Shell.Label("IronAdvisor", 22, "#FFFFFF", true));
            var intro = Shell.Label(Lang.T("adv_intro"), 13.5);
            intro.Margin = new Thickness(0, 3, 0, 12);
            c.Children.Add(intro);
            StatusLine(c);
            Working(c);
            var line = new WrapPanel();
            if (Busy) line.Children.Add(Shell.Command(Lang.T("cancel"), () => work.Cancel()));
            else
            {
                var b = Shell.Command(Lang.T("adv_again"), Measure, true);
                b.IsEnabled = app.GameReady() && !gameRunning;
                line.Children.Add(b);
                if (advice != null && !advice.Applied) line.Children.Add(Shell.Command(Lang.T("adv_apply"), () => { advice.Apply(app.P); Shell.Reopen(); }));
            }
            c.Children.Add(line);
            p.Children.Add(Shell.Card(c, advice != null));
            if (advice == null) return;
            Shell.Heading(p, Lang.T("adv_recommended"));
            Shell.Paragraph(p, advice.Text(), "#FFFFFF");
            Shell.Heading(p, Lang.T("adv_machine"));
            foreach (var l in advice.MachineLines) Shell.Paragraph(p, l);
            if (advice.ResultLines.Count == 0) return;
            Shell.Heading(p, Lang.T("adv_results") + "  ·  " + advice.When);
            foreach (var l in advice.ResultLines) Shell.Paragraph(p, l);
        }

        void Measure()
        {
            if (Busy || gameRunning) return;
            if (!app.DiscReady && !(HasDisc && app.Prebuilt)) { Shell.Message("IronAdvisor", Lang.T("adv_needs_disc")); return; }
            AdvisorRecord record = null;
            Shell.Open("advisor");
            Do(cancel =>
            {
                if (!app.DiscReady) app.Prepare(cancel);
                record = AdvisorRecord.Measure(app, cancel, Report);
            }, e =>
            {
                Shell.Window.Activate();
                if (e is OperationCanceledException) return;
                if (e != null) { Say(e.Message, Bad); return; }
                advice = record;
                app.SetSetting("advisor", "done");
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

        // ---- IronCheats --------------------------------------------------------------------------------------------------

        void Cheats(StackPanel p)
        {
            Shell.Heading(p, "IronCheats");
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

        void About(StackPanel p)
        {
            Shell.Heading(p, Lang.T("updates"));
            Shell.Paragraph(p, Lang.T("installed_version", app.S.Current) + (updates == "" ? "" : "\n" + updates), "#FFFFFF");
            StatusLine(p);
            Working(p);
            if (Busy) p.Children.Add(Shell.Command(Lang.T("cancel"), () => work.Cancel()));
            Func<bool> can = () => !Busy && !gameRunning;
            if (!Paths.Managed)
            {
                if (app.Offer != null) Shell.Act(p, "offer", Lang.T("new_version"), ShowOffer, () => Lang.T("see"), () => "v" + app.S.Current + "  →  v" + app.Offer.Version, can);
                Shell.Act(p, "check", Lang.T("check_now"), () => CheckUpdates(false), null, null, can);
                Shell.Toggle(p, "auto_update", Lang.T("auto_update"), () => app.AutoUpdate, v => app.AutoUpdate = v);
                Shell.Choice(p, "channel", Lang.T("channel"), new[] { "stable", "preview" }, () => app.Channel, v => app.Channel = v, v => Lang.T("channel_" + v));
                if (app.PreviousUsable) Shell.Act(p, "rollback", Lang.T("rollback", app.S.Previous), Rollback, null, null, can);
            }
            Shell.Heading(p, Lang.T("project"));
            Shell.Act(p, "repository", Lang.T("repository"), () => Shell.OpenPath("https://github.com/Isaaki87/Tekken5NativeRecomp"), () => Lang.T("open"));
            string licenses = Path.Combine(app.P.Version(app.S.Current), "licenses");
            if (Directory.Exists(licenses)) Shell.Act(p, "licenses", Lang.T("licenses"), () => Shell.OpenPath(licenses), () => Lang.T("open"));
        }

        void CheckUpdates(bool automatic)
        {
            if (Busy) return;
            updates = Lang.T("checking");
            UpdateOffer offer = null;
            Do(cancel => offer = app.Check(automatic), e =>
            {
                if (e != null) updates = Lang.T("offline", e is WebException ? ((WebException)e).Status.ToString() : e.Message);
                else updates = offer == null ? Lang.T("up_to_date") : Lang.T("available", offer.Version);
                // Automatic updates download and install without asking; the game in use is never touched meanwhile.
                if (offer != null && automatic) Install();
                else if (offer != null) ShowOffer();
            });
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
            Do(cancel => r = app.Install(offer, cancel), e =>
            {
                if (r == UpdateResult.Failed || r == UpdateResult.NeedDisc) { updates = app.LastError; Say(app.LastError, Bad); }
                if (r != UpdateResult.Installed && r != UpdateResult.InstalledRestart) return;
                app.Offer = null;
                updates = Lang.T("installed_ok", app.S.Current);
                if (r == UpdateResult.InstalledRestart) { app.SwapAndRestart(); Shell.Window.Close(); return; }
                Rebuild(Shell.PageId);
            });
        }

        void Rollback()
        {
            Shell.Choose(Lang.T("rollback", app.S.Previous), Lang.T("rollback_ask", app.S.Previous), new Pick(Lang.T("rollback", app.S.Previous), () =>
            {
                if (!app.Rollback()) return;
                app.Offer = null;
                updates = Lang.T("rollback_done", app.S.Current);
                Rebuild("about");
                Shell.FocusFirst();
            }), new Pick(Lang.T("cancel"), null));
        }
    }

    // The player's disc image somewhere on this PC: by its exact size and the name of its program. The whole image is
    // checked later, as any other.
    static class DiscFinder
    {
        const long Size = 4100685824;
        static readonly string[] Skip = { "windows", "program files", "program files (x86)", "programdata", "$recycle.bin", "system volume information", "appdata", "node_modules", ".git", "recovery", "perflogs" };

        static bool Matches(string file)
        {
            try
            {
                if (new FileInfo(file).Length != Size) return false;
                using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                {
                    // Volume descriptor, sector 16: the root directory's sector and length; its entries hold the names.
                    var s = new byte[2048];
                    f.Position = 16 * 2048;
                    if (f.Read(s, 0, 2048) != 2048 || s[1] != 'C' || s[2] != 'D') return false;
                    long at = BitConverter.ToUInt32(s, 158) * 2048L;
                    var dir = new byte[Math.Min(65536, BitConverter.ToInt32(s, 166))];
                    f.Position = at;
                    int n = f.Read(dir, 0, dir.Length);
                    return System.Text.Encoding.ASCII.GetString(dir, 0, n).Contains("SCES_532.02");
                }
            }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
            catch (OverflowException) { return false; }
        }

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
                    foreach (var f in Directory.EnumerateFiles(at.Key, "*.iso")) if (!found.Contains(f, StringComparer.OrdinalIgnoreCase) && Matches(f)) found.Add(f);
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
