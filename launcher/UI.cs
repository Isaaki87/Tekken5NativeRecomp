// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The launcher window. Every text comes from Lang; changing the language redraws them all at once.
using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Net;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace T5Launcher
{
    sealed class MainForm : Form
    {
        readonly App app;
        readonly bool afterUpdate;
        static readonly Color Back = Color.FromArgb(18, 18, 22), Panel = Color.FromArgb(30, 30, 36), Text1 = Color.FromArgb(235, 235, 235),
            Text2 = Color.FromArgb(160, 160, 170), Accent = Color.FromArgb(200, 30, 40), Good = Color.FromArgb(90, 200, 120), Bad = Color.FromArgb(240, 110, 90);

        Label title, subtitle, discLabel, discStatus, langLabel, langNote, updLabel, updStatus, notesLabel, status;
        TextBox discPath, notes;
        Button browse, play, generate, settings, folder, licenses, diagnostics, checkNow, install, rollback, cancel;
        ComboBox language, channel;
        CheckBox auto;
        ProgressBar bar;
        CancellationTokenSource work;
        bool busy, gameRunning;

        public MainForm(App app, bool afterUpdate)
        {
            this.app = app;
            this.afterUpdate = afterUpdate;
            Text = "Tekken 5 Native Recomp";
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = Back;
            ForeColor = Text1;
            Font = new Font("Segoe UI", 9.5f);
            // The layout is written in 96 DPI pixels; fonts are in points and already follow the screen,
            // so the positions and sizes are scaled to the screen's DPI once everything is in place.
            SuspendLayout();
            AutoScaleDimensions = new SizeF(96f, 96f);
            AutoScaleMode = AutoScaleMode.Dpi;
            ClientSize = new Size(860, 640);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch (ArgumentException) { }
            Build();
            ResumeLayout(false);
            PerformAutoScale();
            var area = Screen.FromPoint(Cursor.Position).WorkingArea;
            if (Height > area.Height)
            {
                AutoScroll = true;
                Height = area.Height;
            }
            ApplyTexts();
            RefreshState();
            Shown += (s, e) => Startup();
            FormClosing += (s, e) =>
            {
                if (busy && work != null) work.Cancel();
            };
        }

        Label L(int x, int y, int w, int h, float size = 9.5f, FontStyle style = FontStyle.Regular, Color? c = null)
        {
            var l = new Label { Left = x, Top = y, Width = w, Height = h, Font = new Font("Segoe UI", size, style), ForeColor = c ?? Text1, BackColor = Color.Transparent };
            Controls.Add(l);
            return l;
        }

        Button B(int x, int y, int w, int h, EventHandler click, bool accent = false)
        {
            var b = new Button { Left = x, Top = y, Width = w, Height = h, FlatStyle = FlatStyle.Flat, BackColor = accent ? Accent : Panel, ForeColor = Text1, Cursor = Cursors.Hand };
            b.FlatAppearance.BorderColor = accent ? Accent : Color.FromArgb(70, 70, 80);
            b.Click += click;
            Controls.Add(b);
            return b;
        }

        void Build()
        {
            title = L(28, 18, 600, 40, 20f, FontStyle.Bold);
            title.Text = "TEKKEN 5  NATIVE RECOMP";
            subtitle = L(30, 58, 600, 22, 10f, FontStyle.Regular, Text2);

            discLabel = L(30, 96, 600, 22, 10f, FontStyle.Bold);
            discPath = new TextBox { Left = 30, Top = 120, Width = 660, ReadOnly = true, BackColor = Panel, ForeColor = Text1, BorderStyle = BorderStyle.FixedSingle };
            Controls.Add(discPath);
            browse = B(700, 118, 130, 28, (s, e) => ChooseDisc());
            discStatus = L(30, 148, 800, 22, 9f, FontStyle.Regular, Text2);

            langLabel = L(30, 180, 200, 22, 10f, FontStyle.Bold);
            language = new ComboBox { Left = 30, Top = 204, Width = 200, DropDownStyle = ComboBoxStyle.DropDownList, BackColor = Panel, ForeColor = Text1, FlatStyle = FlatStyle.Flat };
            language.Items.AddRange(Lang.Names);
            language.SelectedIndex = Array.IndexOf(Lang.Codes, Lang.Code);
            language.SelectedIndexChanged += (s, e) =>
            {
                string code = Lang.Codes[language.SelectedIndex];
                if (code == Lang.Code) return;
                Lang.Set(code);
                app.Language = code;
                ApplyTexts();
                RefreshState();
            };
            Controls.Add(language);
            langNote = L(240, 200, 590, 40, 9f, FontStyle.Regular, Text2);

            play = B(30, 252, 260, 56, (s, e) => Play(false), true);
            play.Font = new Font("Segoe UI", 16f, FontStyle.Bold);
            generate = B(30, 252, 260, 56, (s, e) => RunGenerate(), true);
            generate.Font = new Font("Segoe UI", 12f, FontStyle.Bold);
            settings = B(300, 252, 170, 26, (s, e) => Play(true));
            folder = B(300, 282, 170, 26, (s, e) => { Directory.CreateDirectory(app.P.User); Process.Start("explorer.exe", "\"" + app.P.User + "\""); });
            licenses = B(480, 282, 120, 26, (s, e) =>
            {
                string d = Path.Combine(app.P.Version(app.S.Current), "licenses");
                if (Directory.Exists(d)) Process.Start("explorer.exe", "\"" + d + "\"");
            });

            diagnostics = B(610, 282, 220, 26, (s, e) => SaveDiagnostics());
            bar = new ProgressBar { Left = 30, Top = 322, Width = 800, Height = 10, Style = ProgressBarStyle.Continuous, Visible = false };
            Controls.Add(bar);

            updLabel = L(30, 344, 800, 22, 10f, FontStyle.Bold);
            auto = new CheckBox { Left = 30, Top = 368, Width = 460, Height = 24, ForeColor = Text1, Checked = app.AutoUpdate };
            auto.CheckedChanged += (s, e) => app.AutoUpdate = auto.Checked;
            Controls.Add(auto);
            channel = new ComboBox { Left = 510, Top = 368, Width = 160, DropDownStyle = ComboBoxStyle.DropDownList, BackColor = Panel, ForeColor = Text1, FlatStyle = FlatStyle.Flat };
            channel.SelectedIndexChanged += (s, e) => app.Channel = channel.SelectedIndex == 1 ? "preview" : "stable";
            Controls.Add(channel);
            checkNow = B(680, 366, 150, 28, (s, e) => CheckUpdates(false));
            updStatus = L(30, 398, 800, 40, 9.5f);
            install = B(30, 440, 220, 30, (s, e) => InstallOffer(true), true);
            rollback = B(260, 440, 300, 30, (s, e) => Rollback());
            cancel = B(710, 440, 120, 30, (s, e) => { if (work != null) work.Cancel(); });
            notesLabel = L(30, 478, 800, 20, 9.5f, FontStyle.Bold);
            notes = new TextBox { Left = 30, Top = 500, Width = 800, Height = 100, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, BackColor = Panel, ForeColor = Text1, BorderStyle = BorderStyle.FixedSingle };
            Controls.Add(notes);
            status = L(30, 608, 800, 22, 9f, FontStyle.Regular, Text2);
        }

        void ApplyTexts()
        {
            subtitle.Text = Lang.T("subtitle", app.S.Current);
            if (Paths.Managed) updStatus.Text = Lang.T("managed_updates");
            discLabel.Text = Lang.T("disc");
            browse.Text = Lang.T("browse");
            langLabel.Text = Lang.T("language");
            langNote.Text = Lang.T("language_note");
            play.Text = Lang.T("play");
            generate.Text = Lang.T("gen_button");
            settings.Text = Lang.T("game_settings");
            folder.Text = Lang.T("user_folder");
            licenses.Text = Lang.T("licenses");
            diagnostics.Text = Lang.T("diag_button");
            updLabel.Text = Lang.T("updates") + "  ·  " + Lang.T("installed_version", app.S.Current);
            auto.Text = Lang.T("auto_update");
            int ch = app.Channel == "preview" ? 1 : 0;
            channel.Items.Clear();
            channel.Items.AddRange(new object[] { Lang.T("channel") + ": " + Lang.T("channel_stable"), Lang.T("channel") + ": " + Lang.T("channel_preview") });
            channel.SelectedIndex = ch;
            checkNow.Text = Lang.T("check_now");
            install.Text = Lang.T("install");
            cancel.Text = Lang.T("cancel");
            rollback.Text = Lang.T("rollback", app.S.Previous);
            notesLabel.Text = app.Offer != null ? Lang.T("whats_new", app.Offer.Version) : "";
            if (app.Offer != null) notes.Text = NotesText(app.Offer);
        }

        static string NotesText(UpdateOffer o)
        {
            string n = o.Manifest.NotesFor(Lang.Code);
            if (string.IsNullOrEmpty(n)) n = o.Body ?? "";
            return n.Replace("\r\n", "\n").Replace("\n", Environment.NewLine);
        }

        void SetDiscStatus()
        {
            string iso = app.Iso;
            discPath.Text = iso;
            if (string.IsNullOrEmpty(iso)) { discStatus.Text = Lang.T("disc_none"); discStatus.ForeColor = Text2; }
            else if (!File.Exists(iso)) { discStatus.Text = Lang.T("disc_missing", iso); discStatus.ForeColor = Bad; }
            else if (Generator.DiscVerified(app.P, iso)) { discStatus.Text = Lang.T("disc_ok"); discStatus.ForeColor = Good; }
            else { discStatus.Text = ""; }
        }

        void RefreshState()
        {
            SetDiscStatus();
            bool ready = app.GameReady();
            play.Visible = ready;
            generate.Visible = !ready && !app.Prebuilt;
            if (app.Prebuilt && !app.DiscReady && !busy && string.IsNullOrEmpty(status.Text)) status.Text = Lang.T("disc_first");
            else if (!ready && !busy && string.IsNullOrEmpty(status.Text)) status.Text = Lang.T(app.Prebuilt ? "not_verified" : "gen_needed", "tekken5.exe");
            play.Enabled = generate.Enabled = settings.Enabled = !busy && !gameRunning;
            settings.Enabled &= ready;
            generate.Enabled &= File.Exists(app.Iso);
            checkNow.Enabled = browse.Enabled = language.Enabled = channel.Enabled = !busy;
            install.Visible = app.Offer != null;
            install.Enabled = !busy;
            rollback.Visible = app.PreviousUsable;
            rollback.Enabled = !busy && !gameRunning;
            cancel.Visible = busy;
            bar.Visible = busy;
            notes.Visible = notesLabel.Visible = app.Offer != null;
            if (Paths.Managed) auto.Visible = channel.Visible = checkNow.Visible = install.Visible = rollback.Visible = false;
        }

        void Ui(Action a)
        {
            if (IsDisposed) return;
            if (InvokeRequired) BeginInvoke(a);
            else a();
        }

        void Report(string text, double f)
        {
            Ui(() =>
            {
                status.Text = text;
                status.ForeColor = Text2;
                if (f < 0) bar.Style = ProgressBarStyle.Marquee;
                else
                {
                    bar.Style = ProgressBarStyle.Continuous;
                    bar.Value = Math.Max(0, Math.Min(1000, (int)(f * 1000)));
                }
            });
        }

        bool Begin()
        {
            if (busy) { status.Text = Lang.T("busy"); return false; }
            busy = true;
            work = new CancellationTokenSource();
            bar.Maximum = 1000;
            bar.Value = 0;
            app.Progress = Report;
            RefreshState();
            return true;
        }

        void End()
        {
            busy = false;
            Ui(RefreshState);
        }

        void Startup()
        {
            if (!string.IsNullOrEmpty(Environment.GetEnvironmentVariable("T5_SHOT_DIALOG")))
            {
                ConfirmTools();  // draws the build tools dialog into that PNG and closes
                Close();
                return;
            }
            ActiveControl = play.Visible ? (Control)play : generate;
            if (afterUpdate) status.Text = Lang.T("installed_ok", app.S.Current);
            if (Paths.Managed) updStatus.Text = Lang.T("managed_updates");  // its own updates, never this launcher's
            else if (app.AutoUpdate) CheckUpdates(true);
            else updStatus.Text = Lang.T("updates_off");
        }

        void ChooseDisc()
        {
            using (var d = new OpenFileDialog { Filter = Lang.T("disc_filter") + " (*.iso;*.bin;*.img)|*.iso;*.bin;*.img", CheckFileExists = true })
            {
                if (!string.IsNullOrEmpty(app.Iso) && File.Exists(app.Iso)) d.InitialDirectory = Path.GetDirectoryName(app.Iso);
                if (d.ShowDialog(this) != DialogResult.OK) return;
                app.Iso = d.FileName;
                discStatus.Text = "";
                RefreshState();
            }
        }

        void Play(bool setup)
        {
            if (busy || gameRunning) return;
            if (app.Prebuilt && !setup && !app.DiscReady)
            {
                if (string.IsNullOrEmpty(app.Iso) || !File.Exists(app.Iso)) ChooseDisc();
                if (string.IsNullOrEmpty(app.Iso) || !File.Exists(app.Iso) || !Begin()) return;
                var token = work.Token;
                Task.Run(() =>
                {
                    bool ok = false;
                    try
                    {
                        app.Prepare(token);
                        ok = true;
                    }
                    catch (OperationCanceledException) { Ui(() => status.Text = ""); }
                    catch (Exception) { Ui(() => { status.Text = app.LastError; status.ForeColor = Bad; }); }
                    End();
                    if (ok) Ui(() => Play(false));
                });
                return;
            }
            Process p;
            try
            {
                p = app.StartGame(setup);
            }
            catch (Exception e)
            {
                status.Text = e.Message;
                status.ForeColor = Bad;
                return;
            }
            gameRunning = true;
            status.Text = Lang.T("game_running");
            RefreshState();
            Task.Run(() =>
            {
                p.WaitForExit();
                int code = p.ExitCode;
                Ui(() =>
                {
                    gameRunning = false;
                    if (app.AdoptGameLanguage())
                    {
                        language.SelectedIndex = Array.IndexOf(Lang.Codes, Lang.Code);
                        ApplyTexts();
                    }
                    status.Text = Lang.T("game_exited", code);
                    RefreshState();
                });
            });
        }

        // Before a generation that has to download build tools: what, how much, where, and Microsoft's licence when its
        // libraries are among them. False: the player declined, or there is not enough space (said in the status line).
        bool ConfirmTools()
        {
            if (app.Prebuilt) return true;  // the package carries the game built: no tools
            ToolPlan plan;
            try { plan = app.PlanTools(); }
            catch (Exception e) { status.Text = e.Message; status.ForeColor = Bad; return false; }
            if (plan.Need.Count == 0) return true;
            if (plan.Free < plan.Space)
            {
                status.Text = Lang.T("tools_no_space", ToolchainSetup.Size(plan.Space), ToolchainSetup.Size(plan.Free), plan.Folder);
                status.ForeColor = Bad;
                return false;
            }
            bool consent = plan.Consent != null && !app.MicrosoftLicense;
            using (var f = new Form { Text = Lang.T("tools_title"), FormBorderStyle = FormBorderStyle.FixedDialog, MaximizeBox = false, MinimizeBox = false, ShowInTaskbar = false,
                                      StartPosition = FormStartPosition.CenterParent, BackColor = BackColor, ForeColor = Text1, Font = Font, AutoScaleMode = AutoScaleMode.None,
                                      AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink, Padding = new Padding(12) })
            {
                // Laid out by content, so longer translations and large display scales never cut a line.
                var flow = new FlowLayoutPanel { FlowDirection = FlowDirection.TopDown, WrapContents = false, AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink, Dock = DockStyle.Fill };
                float k;  // pixels per 1/96 inch on this screen: the dialog is laid out in real pixels
                using (var g = CreateGraphics()) k = g.DpiX / 96f;
                int width = (int)(560 * k);
                f.Padding = new Padding((int)(12 * k));
                Func<Control, Control> wide = c => { c.MaximumSize = new Size(width, 0); c.Margin = new Padding(3, 3, 3, 9); return c; };
                flow.Controls.Add(wide(new Label { AutoSize = true, ForeColor = Text1,
                    Text = Lang.T("tools_intro") + "\r\n\r\n" + string.Join("\r\n", plan.Need.Select(n => "·  " + n.Component.Name + "  (" + ToolchainSetup.Size(n.Remaining) + ")"))
                         + "\r\n\r\n" + Lang.T("tools_sizes", ToolchainSetup.Size(plan.Download), ToolchainSetup.Size(plan.Space), ToolchainSetup.Size(plan.Free)) }));
                // A check box does not wrap its text by itself: it gets the height the wrapped text needs.
                var accept = new CheckBox { AutoSize = false, ForeColor = Text1, Text = Lang.T("tools_accept"), Width = width, TextAlign = ContentAlignment.MiddleLeft, CheckAlign = ContentAlignment.MiddleLeft };
                accept.Height = TextRenderer.MeasureText(accept.Text, Font, new Size(width - (int)(28 * k), 0), TextFormatFlags.WordBreak).Height + (int)(8 * k);
                if (consent)
                {
                    var link = new LinkLabel { AutoSize = true, LinkColor = Accent, ActiveLinkColor = Text1, Text = Lang.T("tools_license", plan.Consent.Component.LicenseName) };
                    link.Links.Add(link.Text.Length - plan.Consent.Component.LicenseName.Length, plan.Consent.Component.LicenseName.Length, plan.Consent.Component.LicenseUrl);
                    link.LinkClicked += (s, e) => Process.Start(new ProcessStartInfo((string)e.Link.LinkData) { UseShellExecute = true });
                    flow.Controls.Add(wide(link));
                    accept.MinimumSize = accept.Size;  // fixed: MaximumSize would cut its height to nothing
                    accept.Margin = new Padding(3, 3, 3, 9);
                    flow.Controls.Add(accept);
                }
                var buttons = new FlowLayoutPanel { FlowDirection = FlowDirection.RightToLeft, AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink, Anchor = AnchorStyles.Right, Margin = new Padding(0, 6, 0, 0) };
                var no = new Button { Text = Lang.T("cancel"), AutoSize = true, MinimumSize = new Size((int)(90 * k), (int)(30 * k)), DialogResult = DialogResult.Cancel, FlatStyle = FlatStyle.Flat, BackColor = Panel, ForeColor = Text1 };
                var ok = new Button { Text = Lang.T("tools_continue"), AutoSize = true, MinimumSize = new Size((int)(150 * k), (int)(30 * k)), DialogResult = DialogResult.OK, FlatStyle = FlatStyle.Flat, BackColor = Accent, ForeColor = Text1, Enabled = !consent };
                accept.CheckedChanged += (s, e) => ok.Enabled = accept.Checked;
                buttons.Controls.Add(no);
                buttons.Controls.Add(ok);
                flow.Controls.Add(buttons);
                f.Controls.Add(flow);
                f.AcceptButton = ok;
                f.CancelButton = no;
                string shot = Environment.GetEnvironmentVariable("T5_SHOT_DIALOG");  // documentation and certification
                if (!string.IsNullOrEmpty(shot))
                    f.Shown += (s, e) =>
                    {
                        Application.DoEvents();
                        using (var bmp = new Bitmap(f.Width, f.Height))
                        {
                            f.DrawToBitmap(bmp, new Rectangle(0, 0, bmp.Width, bmp.Height));
                            bmp.Save(shot, System.Drawing.Imaging.ImageFormat.Png);
                        }
                        f.DialogResult = DialogResult.Cancel;
                    };
                if (f.ShowDialog(this) != DialogResult.OK) return false;
                if (consent)
                {
                    app.MicrosoftLicense = true;
                    Log.Write("Microsoft licence accepted in the window");
                }
            }
            return true;
        }

        void SaveDiagnostics()
        {
            using (var d = new SaveFileDialog { Filter = Lang.T("diag_filter") + " (*.txt)|*.txt", FileName = "Tekken5NativeRecomp-diagnostics.txt" })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                try
                {
                    Diagnostics.Save(app, d.FileName);
                    status.Text = Lang.T("diag_saved", d.FileName);
                    status.ForeColor = Good;
                }
                catch (Exception e) { status.Text = e.Message; status.ForeColor = Bad; }
            }
        }

        void RunGenerate()
        {
            if (busy || !ConfirmTools()) return;
            if (!Begin()) return;
            var token = work.Token;
            Task.Run(() =>
            {
                try
                {
                    app.Generate(token);
                    Ui(() => { status.Text = Lang.T("gen_ready", app.S.Current); status.ForeColor = Good; });
                }
                catch (OperationCanceledException) { Ui(() => status.Text = ""); }
                catch (Exception)
                {
                    Ui(() => { status.Text = app.LastError; status.ForeColor = Bad; });
                }
                End();
            });
        }

        void CheckUpdates(bool automatic)
        {
            if (!Begin()) return;
            updStatus.Text = Lang.T("checking");
            updStatus.ForeColor = Text1;
            Task.Run(() =>
            {
                UpdateOffer offer = null;
                try
                {
                    offer = app.Check(automatic);
                    Ui(() =>
                    {
                        updStatus.Text = offer == null ? Lang.T("up_to_date") : Lang.T("available", offer.Version);
                        updStatus.ForeColor = offer == null ? Good : Text1;
                        ApplyTexts();
                    });
                }
                catch (Exception e)
                {
                    string why = e is WebException ? ((WebException)e).Status.ToString() : e.Message;
                    Log.Write("update check: " + e.Message);
                    Ui(() => { updStatus.Text = Lang.T("offline", why); updStatus.ForeColor = Text2; });
                }
                End();
                // Automatic updates download and install without asking; the game in use is never touched meanwhile.
                if (offer != null && automatic) Ui(() => InstallOffer(false));
            });
        }

        void InstallOffer(bool ask)
        {
            var offer = app.Offer;
            if (offer == null || gameRunning) return;
            if (ask && MessageBox.Show(this, Lang.T("confirm_install", offer.Version), Text, MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            if (busy || !offer.Manifest.Prebuilt && (app.GameReady() || File.Exists(app.Iso)) && !ConfirmTools()) return;
            if (!Begin()) return;
            var token = work.Token;
            Task.Run(() =>
            {
                UpdateResult r;
                try
                {
                    r = app.Install(offer, token);
                }
                catch (OperationCanceledException)
                {
                    r = UpdateResult.None;
                }
                Ui(() =>
                {
                    switch (r)
                    {
                        case UpdateResult.Installed:
                            app.Offer = null;
                            updStatus.Text = Lang.T("installed_ok", app.S.Current);
                            updStatus.ForeColor = Good;
                            ApplyTexts();
                            break;
                        case UpdateResult.InstalledRestart:
                            updStatus.Text = Lang.T("restarting");
                            try
                            {
                                app.SwapAndRestart();
                                Close();
                                return;
                            }
                            catch (Exception e)
                            {
                                updStatus.Text = e.Message;
                            }
                            break;
                        case UpdateResult.Failed:
                        case UpdateResult.NeedDisc:
                            updStatus.Text = app.LastError;
                            updStatus.ForeColor = Bad;
                            break;
                    }
                    status.Text = "";
                });
                End();
            });
        }

        void Rollback()
        {
            if (busy || gameRunning || !app.PreviousUsable) return;
            if (MessageBox.Show(this, Lang.T("rollback_ask", app.S.Previous), Text, MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            if (app.Rollback())
            {
                status.Text = Lang.T("rollback_done", app.S.Current);
                app.Offer = null;
                ApplyTexts();
                RefreshState();
            }
        }
    }
}
