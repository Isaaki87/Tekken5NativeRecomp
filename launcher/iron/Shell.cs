// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
//
// IronShell: the window every launcher of the Iron ports can share (after Tekken Tag Tournament Native Recomp's), with the
// shape of Dragon Quest VIII Native Recomp's Adventure Launcher: a main menu over a moving picture, pages that are pushed
// and popped, rows that take the focus whole, dialogs inside the window, a theme that is a folder, and keyboard, mouse and
// controller doing the same nine things. Everything is laid out in units of a 1280x720 picture and grows with the window;
// a page longer than the window follows the focus, without a scroll bar. Nothing here knows a game.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

namespace IronLauncher
{
    public enum Nav { Up, Down, Left, Right, Accept, Back, PrevPage, NextPage, Extra }

    // One setting: the whole row takes the focus. Left and right change the value; accept runs it or goes to the next value.
    public sealed class Row : Button
    {
        public string Id;
        public Func<string> Value, Help;
        public Func<bool> On, Active;
        public Func<int> Level;  // 0..100: drawn as a bar
        public Action<int> Adjust;
        public Action Run;
        public TextBlock Title, ValueText;
        internal Border Pill, Bar;
        internal FrameworkElement Knob;
    }

    public sealed class Pick
    {
        public readonly string Label;
        public readonly Action Run;
        public Pick(string label, Action run) { Label = label; Run = run; }
    }

    public sealed class Page
    {
        public string Id;
        public Func<string> Title;
        public Action<StackPanel> Build;
        public string Parent = "";   // "" : of the main menu
    }

    // A line of the main menu.
    public sealed class Entry
    {
        public string Id;
        public Func<string> Title, Note;
        public Action Run;
        public Func<bool> Active;
    }

    public class Shell
    {
        const string TextMain = "#F3ECE4", TextDim = "#C0B4AA", PanelColor = "#22FFFFFF", Edge = "#4A2A22";
        public const string Home = "home";
        static readonly BrushConverter converter = new BrushConverter();
        public static Brush Color(string c) { return (Brush)converter.ConvertFromString(c); }

        public readonly Window Window;
        public readonly Theme Theme;
        public readonly List<Page> Pages = new List<Page>();
        public readonly List<Row> Rows = new List<Row>();
        public readonly List<Entry> Menu = new List<Entry>();
        public Func<IEnumerable<KeyValuePair<string, string>>> Status = () => new KeyValuePair<string, string>[0];  // the card of the main menu; "+" before a value: good
        public Action Extra;              // Y, or F2, on the main menu
        public Func<string[]> Characters = () => new string[0];
        public bool Animated = true;
        public readonly Func<string, string> Words;  // yes, no, close, cancel, home_keys, home_pad, page_keys, page_pad, more
        public string PageId { get; private set; }
        public bool DialogOpen { get { return dialog != null; } }
        public Action<Exception> Failed;  // what a page's action threw
        public Action Changed;            // after any setting is changed
        public event Action Opened;  // a page is drawn, also when it is the same again
        public Func<bool> MayClose = () => true;

        readonly ScaleTransform zoom = new ScaleTransform(1, 1);
        readonly Canvas host = new Canvas();
        Point mouse = new Point(double.NaN, 0);
        Grid layers, root;
        StackPanel side;
        ContentControl body;
        ScrollViewer scroll;
        TextBlock hints, help, up, down;
        Scene scene;
        string[] cast;
        string menuAt;
        Border dialog, busy;
        TextBlock busyText;
        ProgressBar busyBar;
        ScrollViewer dialogText;
        UIElement before;
        Pads pads;
        DispatcherTimer padTimer;
        readonly bool[] held = new bool[9];
        readonly int[] repeat = new int[9];
        int padCount = -1;

        public Shell(Theme theme, Func<string, string> words)
        {
            Theme = theme;
            Words = words;
            var work = SystemParameters.WorkArea;
            Window = new Window
            {
                Title = theme.Title, Width = Math.Min(1296, work.Width - 24), Height = Math.Min(759, work.Height - 24), MinWidth = 640, MinHeight = 400,
                WindowStartupLocation = WindowStartupLocation.CenterScreen, Background = Color("#050304"), Foreground = Color(TextMain),
                FontFamily = new FontFamily(theme.Get("font", "Bahnschrift, Segoe UI")), FontSize = 18, UseLayoutRounding = true, Icon = theme.Icon,
            };
            if (work.Height < 860) Window.WindowState = WindowState.Maximized;  // a handheld or a small screen
            TextOptions.SetTextFormattingMode(Window, TextFormattingMode.Ideal);
            Window.Resources = (ResourceDictionary)XamlReader.Parse(Styles.Replace("@accent", theme.Accent).Replace("@dark", theme.AccentDark).Replace("@gold", theme.Gold));
            Window.Closing += (s, e) => e.Cancel = !MayClose();
            Window.Closed += (s, e) => { StopPads(); if (scene != null) scene.Release(); };
            Window.Activated += (s, e) => Animate();
            Window.Deactivated += (s, e) => Animate();
            Window.StateChanged += (s, e) => Animate();
            Window.PreviewKeyDown += (s, e) => e.Handled = KeyPressed(e.Key == Key.System ? e.SystemKey : e.Key, e.IsRepeat);
            host.SizeChanged += (s, e) => Place(e.NewSize.Width, e.NewSize.Height);
            Window.Content = host;
            Window.Loaded += (s, e) => { StartPads(); FocusFirst(); Animate(); };
        }

        // Everything follows the window: it reads the same on a seven inch screen and on a large monitor.
        void Place(double w, double h)
        {
            if (layers == null || !(w > 0) || !(h > 0)) return;
            layers.Width = w;
            layers.Height = h;
            zoom.ScaleX = zoom.ScaleY = Math.Max(0.4, Math.Min(w / 1280, h / 720));
        }

        const string Styles = @"<ResourceDictionary xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' xmlns:x='http://schemas.microsoft.com/winfx/2006/xaml'>
 <Style TargetType='Button'>
  <Setter Property='Foreground' Value='#F3ECE4'/><Setter Property='Background' Value='#26201F'/><Setter Property='BorderBrush' Value='Transparent'/><Setter Property='BorderThickness' Value='2'/>
  <Setter Property='Padding' Value='20,8'/><Setter Property='FontSize' Value='18'/><Setter Property='FocusVisualStyle' Value='{x:Null}'/><Setter Property='Cursor' Value='Hand'/>
  <Setter Property='Template'><Setter.Value><ControlTemplate TargetType='Button'>
   <Border x:Name='b' Background='{TemplateBinding Background}' BorderBrush='{TemplateBinding BorderBrush}' BorderThickness='{TemplateBinding BorderThickness}' Padding='{TemplateBinding Padding}'>
    <ContentPresenter HorizontalAlignment='{TemplateBinding HorizontalContentAlignment}' VerticalAlignment='{TemplateBinding VerticalContentAlignment}'/></Border>
   <ControlTemplate.Triggers>
    <Trigger Property='IsMouseOver' Value='True'><Setter TargetName='b' Property='Opacity' Value='0.92'/></Trigger>
    <Trigger Property='IsKeyboardFocused' Value='True'><Setter TargetName='b' Property='BorderBrush' Value='@gold'/><Setter TargetName='b' Property='Background' Value='@accent'/></Trigger>
    <Trigger Property='IsEnabled' Value='False'><Setter TargetName='b' Property='Opacity' Value='0.4'/></Trigger>
   </ControlTemplate.Triggers></ControlTemplate></Setter.Value></Setter>
 </Style>
 <Style x:Key='line' TargetType='Button'>
  <Setter Property='Foreground' Value='#F3ECE4'/><Setter Property='Background' Value='Transparent'/><Setter Property='FontSize' Value='18'/><Setter Property='FocusVisualStyle' Value='{x:Null}'/>
  <Setter Property='HorizontalContentAlignment' Value='Stretch'/><Setter Property='Cursor' Value='Hand'/>
  <Setter Property='Template'><Setter.Value><ControlTemplate TargetType='Button'>
   <Grid><Rectangle x:Name='f' Visibility='Hidden'><Rectangle.Fill><LinearGradientBrush EndPoint='1,0'><GradientStop Color='@accent' Offset='0'/><GradientStop Color='@dark' Offset='0.45'/><GradientStop Color='#00C8161A' Offset='1'/></LinearGradientBrush></Rectangle.Fill></Rectangle>
    <Rectangle x:Name='g' Visibility='Hidden' Fill='@gold' Width='5' HorizontalAlignment='Left'/>
    <Border Padding='{TemplateBinding Padding}' Background='Transparent'><ContentPresenter HorizontalAlignment='{TemplateBinding HorizontalContentAlignment}' VerticalAlignment='Center'/></Border></Grid>
   <ControlTemplate.Triggers>
    <Trigger Property='IsKeyboardFocused' Value='True'><Setter TargetName='f' Property='Visibility' Value='Visible'/><Setter TargetName='g' Property='Visibility' Value='Visible'/></Trigger>
   </ControlTemplate.Triggers></ControlTemplate></Setter.Value></Setter>
 </Style>
</ResourceDictionary>";

        // ---- Pieces --------------------------------------------------------------------------------------------------

        public static TextBlock Label(string s, double size = 18, string color = TextDim, bool strong = false)
        {
            return new TextBlock { Text = s, FontSize = size, Foreground = Color(color), TextWrapping = TextWrapping.Wrap, FontWeight = strong ? FontWeights.SemiBold : FontWeights.Normal };
        }

        public void Guard(Action a)
        {
            try { a(); }
            catch (Exception e) when (Failed != null) { Failed(e); }
        }

        public Button Command(string text, Action a, bool strong = false)
        {
            var b = new Button { Content = text, Margin = new Thickness(0, 0, 10, 0), MinHeight = 44 };
            if (strong) { b.Background = Color(Theme.AccentDark); b.FontWeight = FontWeights.SemiBold; }
            AutomationProperties.SetName(b, text);
            b.Click += (s, e) => Guard(a);
            return b;
        }

        public ProgressBar Progress(bool visible)
        {
            return new ProgressBar
            {
                Height = 6, Margin = new Thickness(0, 6, 0, 18), Maximum = 1, Visibility = visible ? Visibility.Visible : Visibility.Collapsed,
                Foreground = Color(Theme.Accent), Background = Color("#3A2C28"), BorderThickness = new Thickness(0),
            };
        }

        public void Heading(Panel p, string text)
        {
            p.Children.Add(new TextBlock
            {
                Text = text.ToUpperInvariant(), FontSize = 14, FontWeight = FontWeights.SemiBold, Foreground = Color(Theme.Gold), TextWrapping = TextWrapping.Wrap,
                Margin = new Thickness(16, p.Children.Count == 0 ? 0 : 10, 0, 4),
            });
        }

        public TextBlock Paragraph(Panel p, string s, string color = TextDim)
        {
            var t = Label(s, 16, color);
            t.Margin = new Thickness(16, 2, 16, 8);
            p.Children.Add(t);
            return t;
        }

        Row Add(Panel p, Row r, string title)
        {
            r.Style = (Style)Window.Resources["line"];
            r.Padding = new Thickness(16, 2, 8, 2);
            r.Height = 40;
            r.MouseMove += (s, e) => Hover(r, e);
            r.GotKeyboardFocus += (s, e) => { if (help != null) help.Text = r.Help == null ? "" : r.Help(); Follow(r); };
            var g = new DockPanel { LastChildFill = true };
            var right = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center };
            DockPanel.SetDock(right, Dock.Right);
            g.Children.Add(right);
            if (r.On != null)
            {
                r.Knob = new Border { Width = 18, Height = 18, CornerRadius = new CornerRadius(9), Background = Brushes.White, Margin = new Thickness(3) };
                r.Pill = new Border { Width = 46, Height = 24, CornerRadius = new CornerRadius(12), Child = r.Knob, Margin = new Thickness(0, 0, 6, 0) };
                right.Children.Add(r.Pill);
            }
            else if (r.Value != null)
            {
                r.ValueText = Label("", 18, TextMain, true);
                if (r.Adjust == null) { r.ValueText.Margin = new Thickness(0, 0, 12, 0); right.Children.Add(r.ValueText); }
                else
                {
                    r.ValueText.TextAlignment = TextAlignment.Center;
                    r.ValueText.VerticalAlignment = VerticalAlignment.Center;
                    right.Children.Add(Arrow(r, "◀", -1));
                    var c = new StackPanel { Width = 270, VerticalAlignment = VerticalAlignment.Center };
                    c.Children.Add(r.ValueText);
                    if (r.Level != null)
                    {
                        r.Bar = new Border { Height = 5, CornerRadius = new CornerRadius(2.5), Background = Color(Theme.Accent), HorizontalAlignment = HorizontalAlignment.Left };
                        c.Children.Add(new Border { Height = 5, CornerRadius = new CornerRadius(2.5), Background = Color("#4A3A34"), Child = r.Bar, Margin = new Thickness(4, 3, 4, 0) });
                    }
                    right.Children.Add(c);
                    right.Children.Add(Arrow(r, "▶", 1));
                }
            }
            var left = new StackPanel { VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 12, 0) };
            r.Title = Label(title, 18, TextMain);
            r.Title.TextWrapping = TextWrapping.NoWrap;
            r.Title.TextTrimming = TextTrimming.CharacterEllipsis;
            left.Children.Add(r.Title);
            g.Children.Add(left);
            r.Content = g;
            AutomationProperties.SetName(r, title);
            r.Click += (s, e) => Guard(() =>
            {
                if (r.Active != null && !r.Active()) return;
                if (r.Run != null) r.Run();
                else Change(r, 1);
            });
            Rows.Add(r);
            p.Children.Add(r);
            return r;
        }

        TextBlock Arrow(Row r, string glyph, int step)
        {
            var a = new TextBlock { Text = glyph, FontSize = 16, Width = 32, TextAlignment = TextAlignment.Center, VerticalAlignment = VerticalAlignment.Center, Foreground = Color(Theme.Gold), Background = Brushes.Transparent, Padding = new Thickness(0, 6, 0, 6) };
            a.PreviewMouseLeftButtonDown += (s, e) => { e.Handled = true; r.Focus(); Guard(() => Change(r, step)); };
            return a;
        }

        public void Change(Row r, int step)
        {
            if (r.Adjust == null || r.Active != null && !r.Active()) return;
            r.Adjust(step);
            if (Changed != null) Changed();
            Update();
        }

        // Every value of the page is read again: one setting can change what another row says.
        public void Update()
        {
            foreach (var r in Rows)
            {
                r.Opacity = r.Active == null || r.Active() ? 1 : 0.42;
                if (help != null && r.IsKeyboardFocused) help.Text = r.Help == null ? "" : r.Help();
                if (r.ValueText != null) r.ValueText.Text = r.Value();
                if (r.On != null)
                {
                    bool v = r.On();
                    r.Pill.Background = Color(v ? Theme.Accent : "#4A3A34");
                    r.Knob.HorizontalAlignment = v ? HorizontalAlignment.Right : HorizontalAlignment.Left;
                }
                if (r.Bar != null) r.Bar.Width = 262.0 * Math.Max(0, Math.Min(100, r.Level())) / 100;
                AutomationProperties.SetHelpText(r, r.On != null ? Words(r.On() ? "yes" : "no") : r.Value == null ? "" : r.Value());
            }
        }

        public Row Choice(Panel p, string id, string title, IList<string> values, Func<string> get, Action<string> set, Func<string, string> label, Func<string> help = null, Func<bool> active = null)
        {
            return Add(p, new Row
            {
                Id = id, Value = () => label(get()), Help = help, Active = active,
                Adjust = d => { int i = values.IndexOf(get()); set(values[i < 0 ? 0 : (i + d + values.Count) % values.Count]); },
            }, title);
        }

        public Row Toggle(Panel p, string id, string title, Func<bool> get, Action<bool> set, Func<string> help = null, Func<bool> active = null)
        {
            return Add(p, new Row { Id = id, On = get, Help = help, Active = active, Adjust = d => set(!get()) }, title);
        }

        public Row Slider(Panel p, string id, string title, int low, int high, int step, Func<int> get, Action<int> set, string unit, Func<string> help = null)
        {
            return Add(p, new Row
            {
                Id = id, Level = () => (get() - low) * 100 / (high - low), Value = () => get() + unit, Help = help,
                Adjust = d => set(Math.Max(low, Math.Min(high, get() + d * step))),
            }, title);
        }

        public Row Act(Panel p, string id, string title, Action run, Func<string> value = null, Func<string> help = null, Func<bool> active = null)
        {
            return Add(p, new Row { Id = id, Run = run, Value = value, Help = help, Active = active }, title);
        }

        // ---- Frame ---------------------------------------------------------------------------------------------------

        // Draws the whole window again: at the start, after a game, and when the language or the theme changes.
        public void Build(string page)
        {
            if (scene != null) scene.Release();
            layers = new Grid { Background = Color("#050304") };
            if (cast == null) cast = Characters();
            scene = new Scene(Theme, cast, Pixels());
            layers.Children.Add(scene);
            root = new Grid { LayoutTransform = zoom };
            layers.Children.Add(root);
            dialog = busy = null;
            host.Children.Clear();
            host.Children.Add(layers);
            Place(host.ActualWidth, host.ActualHeight);
            Open(page);
            Animate();
        }

        int Pixels()  // the tallest the pictures are shown at
        {
            var s = PresentationSource.FromVisual(Window);
            double dpi = s == null || s.CompositionTarget == null ? 1 : s.CompositionTarget.TransformToDevice.M22;
            return (int)Math.Max(720, SystemParameters.PrimaryScreenHeight * dpi);
        }

        // The picture moves only on the main menu of a window that is in front.
        void Animate()
        {
            if (scene != null) scene.Move(Animated && PageId == Home && dialog == null && busy == null && Window.IsActive && Window.WindowState != WindowState.Minimized);
        }
        public void Animation(bool on) { Animated = on; Animate(); }
        public bool Moving { get { return scene != null && scene.Moving; } }

        public void Open(string id)
        {
            PageId = id;
            Rows.Clear();
            root.Children.Clear();
            help = up = down = null;
            scroll = null;
            side = null;
            if (id == Home) Front(); else Inside(Pages.First(x => x.Id == id));
            hints = Label("", 14);
            hints.HorizontalAlignment = HorizontalAlignment.Right;
            hints.VerticalAlignment = VerticalAlignment.Bottom;
            hints.Margin = new Thickness(0, 0, 48, 18);
            root.Children.Add(hints);
            Update();
            Hints();
            Animate();
            if (Opened != null) Opened();
        }

        // The main menu: the logo, the lines, what is in use, and whose project this is.
        void Front()
        {
            var logo = new StackPanel { HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(Theme.Number("logo_x", 40), Theme.Number("logo_y", 16), 0, 0) };
            var picture = Theme.Picture("logo", "logo.png", 480);
            double wide = Theme.Number("logo_width", 440);
            if (picture != null) logo.Children.Add(new Image { Source = picture, Width = wide, HorizontalAlignment = HorizontalAlignment.Left });
            else
            {
                var steel = new LinearGradientBrush { EndPoint = new Point(0, 1) };
                foreach (var g in new[] { "#FFFFFF|0", "#CFD6E0|0.2", "#7D8794|0.44", "#1C1F27|0.49", "#4A2A22|0.54", "#D98A55|0.72", "#FFF1DC|0.86", "#8A5A45|1" })
                    steel.GradientStops.Add(new GradientStop((Color)ColorConverter.ConvertFromString(g.Split('|')[0]), double.Parse(g.Split('|')[1], System.Globalization.CultureInfo.InvariantCulture)));
                logo.Children.Add(new TextBlock { Text = Theme.Brand, FontSize = 78, FontWeight = FontWeights.Bold, FontStyle = FontStyles.Italic, Foreground = steel, Margin = new Thickness(14, 24, 0, 0) });
            }
            var second = Theme.Picture("sublogo", "sublogo.png", 200) ?? (picture == null ? Theme.SecondLogo : null);
            if (second != null) logo.Children.Add(new Image { Source = second, Width = Theme.Number("sublogo_width", 350), HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(Theme.Number("sublogo_x", 40), Theme.Number("sublogo_y", 0), 0, 0) });
            else if (picture == null) logo.Children.Add(new TextBlock { Text = "NATIVE RECOMP", FontSize = 28, FontWeight = FontWeights.Bold, FontStyle = FontStyles.Italic, Foreground = Color(TextMain), Margin = new Thickness(18, 0, 0, 0) });
            root.Children.Add(logo);

            side = new StackPanel { Width = 400, HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(Theme.Number("menu_x", 56), Theme.Number("menu_y", 250), 0, 0) };
            foreach (var x in Menu)
            {
                var entry = x;
                bool can = x.Active == null || x.Active();
                var text = new TextBlock { Foreground = Color(can ? TextMain : "#978C84"), FontSize = 24 };
                text.Inlines.Add(x.Title());
                if (x.Note != null && x.Note() != "") text.Inlines.Add(new System.Windows.Documents.Run("   " + x.Note()) { FontSize = 14, Foreground = Color(TextDim) });
                var b = new Button { Style = (Style)Window.Resources["line"], Content = text, Tag = x.Id, Height = 44, Padding = new Thickness(24, 0, 0, 0) };
                AutomationProperties.SetName(b, x.Title());
                b.MouseMove += (s, e) => Hover(b, e);
                b.GotKeyboardFocus += (s, e) => menuAt = entry.Id;
                b.Click += (s, e) => { if (entry.Active == null || entry.Active()) Guard(entry.Run); };
                side.Children.Add(b);
            }
            root.Children.Add(side);

            var card = new StackPanel { Orientation = Orientation.Horizontal };
            foreach (var x in Status())
            {
                var c = new StackPanel { Margin = new Thickness(16, 0, 16, 0) };
                c.Children.Add(Label(x.Key, 14));
                bool good = x.Value.StartsWith("+", StringComparison.Ordinal);
                var v = Label(good ? x.Value.Substring(1) : x.Value, 16, good ? "#8BE3A6" : TextMain, true);
                v.TextWrapping = TextWrapping.NoWrap;
                c.Children.Add(v);
                card.Children.Add(c);
            }
            root.Children.Add(new Border
            {
                Child = card, Background = Color("#D90B0506"), BorderBrush = Color(Theme.Accent), BorderThickness = new Thickness(0, 3, 0, 0), Padding = new Thickness(4, 9, 4, 9),
                HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(0, 0, 48, 50),
            });
            var foot = Label(Theme.Footer, 14);
            foot.Margin = new Thickness(56, 0, 0, 18);
            foot.MaxWidth = 720;
            foot.HorizontalAlignment = HorizontalAlignment.Left;
            foot.VerticalAlignment = VerticalAlignment.Bottom;
            root.Children.Add(foot);
        }

        void Inside(Page page)
        {
            var p = new StackPanel();
            help = Label("", 16);
            help.Margin = new Thickness(16, 8, 16, 0);
            help.Height = 44;
            page.Build(p);
            scroll = new ScrollViewer { Content = p, VerticalScrollBarVisibility = ScrollBarVisibility.Hidden, HorizontalScrollBarVisibility = ScrollBarVisibility.Disabled, Focusable = false, CanContentScroll = false };
            scroll.ScrollChanged += (s, e) => More();
            body = new ContentControl { Focusable = false, Content = scroll };
            KeyboardNavigation.SetDirectionalNavigation(body, KeyboardNavigationMode.Contained);
            var d = new DockPanel { LastChildFill = true };
            var title = Label(page.Title(), 30, TextMain, true);
            title.Margin = new Thickness(16, 0, 0, 8);
            DockPanel.SetDock(title, Dock.Top);
            d.Children.Add(title);
            DockPanel.SetDock(help, Dock.Bottom);
            d.Children.Add(help);
            up = Mark(Dock.Top, "▲", d);
            down = Mark(Dock.Bottom, "▼", d);
            d.Children.Add(body);
            root.Children.Add(new Border
            {
                Child = d, Background = Color("#EC0B0607"), BorderBrush = Color(Theme.Accent), BorderThickness = new Thickness(0, 3, 0, 0), Padding = new Thickness(20, 18, 20, 8),
                Width = 900, HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(56, 28, 0, 50),
            });
        }

        // The line under the mouse takes the focus when the mouse moves, not when a page opens under a mouse at rest.
        void Hover(UIElement line, MouseEventArgs e)
        {
            var at = e.GetPosition(host);
            if (at == mouse) return;
            bool first = double.IsNaN(mouse.X);
            mouse = at;
            if (!first && !line.IsKeyboardFocused) line.Focus();
        }

        // Where a page goes on past the window.
        TextBlock Mark(Dock side, string glyph, DockPanel d)
        {
            var t = new TextBlock { Text = glyph, FontSize = 12, Height = 15, Foreground = Color(Theme.Gold), HorizontalAlignment = HorizontalAlignment.Center, Visibility = Visibility.Hidden };
            DockPanel.SetDock(t, side);
            d.Children.Add(t);
            return t;
        }

        void More()
        {
            if (scroll == null) return;
            up.Visibility = scroll.VerticalOffset > 1 ? Visibility.Visible : Visibility.Hidden;
            down.Visibility = scroll.VerticalOffset < scroll.ScrollableHeight - 1 ? Visibility.Visible : Visibility.Hidden;
        }

        // The page moves so that the row is seen with the next one; the first row brings the page's top.
        void Follow(FrameworkElement r)
        {
            if (scroll == null || !scroll.IsAncestorOf(r) || scroll.ScrollableHeight < 1) return;
            double at = r.TranslatePoint(new Point(0, 0), (UIElement)scroll.Content).Y, room = 46;
            if (Rows.Count > 0 && r == Rows[0]) scroll.ScrollToVerticalOffset(0);
            else if (at - room < scroll.VerticalOffset) scroll.ScrollToVerticalOffset(at - room);
            else if (at + r.ActualHeight + room > scroll.VerticalOffset + scroll.ViewportHeight) scroll.ScrollToVerticalOffset(at + r.ActualHeight + room - scroll.ViewportHeight);
        }

        // The page again, the focus and the place where they were: something outside its rows changed.
        public void Reopen()
        {
            var f = Keyboard.FocusedElement as Row;
            string id = f == null ? null : f.Id;
            bool away = !Window.IsKeyboardFocusWithin;
            double at = scroll == null ? 0 : scroll.VerticalOffset;
            Open(PageId);
            Window.UpdateLayout();
            if (scroll != null) scroll.ScrollToVerticalOffset(at);
            if (dialog != null || busy != null || away) return;
            var r = id == null ? null : Rows.FirstOrDefault(x => x.Id == id);
            if (r != null) r.Focus();
            else FocusFirst();
        }

        // Back: to the page this one was opened from, on the line that opened it.
        public void Back()
        {
            if (PageId == Home) return;
            string from = PageId, to = Pages.First(x => x.Id == PageId).Parent;
            Open(to == "" ? Home : to);
            Window.UpdateLayout();
            var r = Rows.FirstOrDefault(x => x.Id == from);
            if (r != null) r.Focus();
            else FocusFirst();
        }

        void Hints() { if (hints != null) hints.Text = Words((PageId == Home ? "home_" : "page_") + (pads != null && pads.Count > 0 ? "pad" : "keys")); }

        // ---- While something is being done: its text, how far it is, and a way to stop it --------------------------------

        public void Busy(string title, Action cancel)
        {
            if (busy != null) Done();
            before = Keyboard.FocusedElement as UIElement;
            var p = new StackPanel { Width = 700 };
            p.Children.Add(Label(title, 28, TextMain, true));
            busyText = Label("", 18, "#E0D8D0");
            busyText.Margin = new Thickness(0, 12, 0, 8);
            busyText.MinHeight = 48;
            p.Children.Add(busyText);
            busyBar = Progress(true);
            busyBar.IsIndeterminate = true;
            p.Children.Add(busyBar);
            var b = Command(Words("cancel"), cancel);
            b.HorizontalAlignment = HorizontalAlignment.Left;
            p.Children.Add(b);
            busy = Box(p);
            layers.Children.Add(busy);
            root.IsEnabled = false;
            Animate();
            Window.UpdateLayout();
            b.Focus();
        }

        public void BusyWith(string text, double part)
        {
            if (busy == null) return;
            busyText.Text = text;
            busyBar.IsIndeterminate = part < 0;
            if (part >= 0) busyBar.Value = Math.Min(1, part);
        }

        public void Done()
        {
            if (busy == null) return;
            layers.Children.Remove(busy);
            busy = null;
            if (dialog == null) root.IsEnabled = true;
            if (before != null && before.IsVisible) before.Focus(); else FocusFirst();
            Animate();
        }

        Border Box(UIElement inside)
        {
            return new Border
            {
                Background = Color("#C0050304"),
                Child = new Border
                {
                    Child = inside, Background = Color("#F20B0607"), BorderBrush = Color(Theme.Accent), BorderThickness = new Thickness(0, 3, 0, 0),
                    Padding = new Thickness(40, 28, 40, 26), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center, LayoutTransform = zoom,
                },
            };
        }

        // ---- While the game runs: no window, no pictures, no timers -------------------------------------------------------

        [System.Runtime.InteropServices.DllImport("kernel32.dll")]
        static extern bool SetProcessWorkingSetSize(IntPtr process, IntPtr least, IntPtr most);

        public void Sleep()
        {
            StopPads();
            if (scene != null) scene.Release();
            scene = null;
            Window.Hide();
            host.Children.Clear();
            layers = root = null;
            side = null;
            scroll = null;
            body = null;
            Rows.Clear();
            for (int i = 0; i < 2; ++i) { GC.Collect(); GC.WaitForPendingFinalizers(); }
            SetProcessWorkingSetSize(Process.GetCurrentProcess().Handle, new IntPtr(-1), new IntPtr(-1));
        }

        public void Wake()
        {
            Build(PageId);
            Window.Show();
            Window.Activate();
            StartPads();
            Window.UpdateLayout();
            FocusFirst();
        }
        public bool Asleep { get { return layers == null; } }

        // ---- Dialogs, inside the window: a controller reaches them -----------------------------------------------------

        public void Choose(string title, string text, params Pick[] picks)
        {
            if (dialog != null) CloseDialog();
            before = Keyboard.FocusedElement as UIElement;
            var p = new StackPanel { Width = 820 };
            p.Children.Add(Label(title, 28, TextMain, true));
            var t = Label(text, 18, "#E0D8D0");
            t.LineHeight = 25;
            t.Visibility = text == "" ? Visibility.Collapsed : Visibility.Visible;
            dialogText = new ScrollViewer { Content = t, MaxHeight = 400, VerticalScrollBarVisibility = ScrollBarVisibility.Hidden, Focusable = false, Margin = new Thickness(0, 12, 0, 20) };
            p.Children.Add(dialogText);
            bool list = picks.Length > 4 || picks.Any(x => x.Label.Contains("\n"));
            Panel line = list ? (Panel)new StackPanel() : new WrapPanel();
            foreach (var x in picks)
            {
                var pick = x;
                var b = Command(x.Label, () => { CloseDialog(); if (pick.Run != null) pick.Run(); });
                b.Margin = new Thickness(0, 0, 12, 8);
                b.GotKeyboardFocus += (s, e) => b.BringIntoView();
                if (list) b.HorizontalContentAlignment = HorizontalAlignment.Left;
                line.Children.Add(b);
            }
            p.Children.Add(list ? new ScrollViewer { Content = line, MaxHeight = 380, VerticalScrollBarVisibility = ScrollBarVisibility.Hidden, Focusable = false } : (UIElement)line);
            dialog = Box(p);
            KeyboardNavigation.SetTabNavigation(dialog, KeyboardNavigationMode.Cycle);
            layers.Children.Add(dialog);
            root.IsEnabled = false;
            Animate();
            Window.UpdateLayout();
            ((UIElement)line.Children[0]).Focus();
        }

        // A line of text from the player. paste: with a button for what is in the clipboard, which a controller can press too.
        public void Ask(string title, string text, string value, string accept, string paste, Action<string> then, bool capitals = true)
        {
            var box = new TextBox
            {
                Text = value, FontSize = 20, Foreground = Color(TextMain), Background = Color("#1A0E0C"), BorderBrush = Color(Theme.Accent), BorderThickness = new Thickness(0, 0, 0, 2),
                CaretBrush = Color(TextMain), Padding = new Thickness(12, 9, 12, 9), Margin = new Thickness(0, 0, 0, 20), MaxLength = 400, CharacterCasing = capitals ? CharacterCasing.Upper : CharacterCasing.Normal,
            };
            AutomationProperties.SetName(box, title);
            var picks = new List<Pick> { new Pick(accept, () => then(box.Text.Trim())) };
            if (paste != null) picks.Add(new Pick(paste, () => { string c = ""; try { c = Clipboard.GetText(); } catch (System.Runtime.InteropServices.ExternalException) { } then((c ?? "").Trim()); }));
            picks.Add(new Pick(Words("cancel"), null));
            Choose(title, text, picks.ToArray());
            ((StackPanel)((Border)dialog.Child).Child).Children.Insert(2, box);
            box.KeyDown += (s, e) => { if (e.Key == Key.Enter) { e.Handled = true; string t = box.Text.Trim(); CloseDialog(); then(t); } };
            Window.UpdateLayout();
            box.Focus();
            box.SelectAll();
        }

        public void Message(string title, string text) { Choose(title, text, new Pick(Words("close"), null)); }

        public void CloseDialog()
        {
            if (dialog == null) return;
            layers.Children.Remove(dialog);
            dialog = null;
            dialogText = null;
            root.IsEnabled = true;
            if (before != null && before.IsVisible) before.Focus();
            else FocusFirst();
            Animate();
        }

        // ---- Keyboard and controller: the same nine orders ------------------------------------------------------------

        static IEnumerable<X> Tree<X>(DependencyObject o) where X : DependencyObject
        {
            for (int i = 0; o != null && i < VisualTreeHelper.GetChildrenCount(o); ++i)
            {
                var c = VisualTreeHelper.GetChild(o, i);
                if (c is X) yield return (X)c;
                foreach (var y in Tree<X>(c)) yield return y;
            }
        }

        public void FocusFirst()
        {
            if (layers == null || dialog != null || busy != null) return;
            Window.UpdateLayout();
            Button b = side != null ? side.Children.Cast<Button>().FirstOrDefault(x => (string)x.Tag == menuAt) ?? side.Children.Cast<Button>().FirstOrDefault()
                                    : Tree<Button>(body).FirstOrDefault(x => x.IsEnabled && x.IsVisible);
            if (b != null) b.Focus();
        }

        bool KeyPressed(Key k, bool again)
        {
            switch (k)
            {
                case Key.Up: return Do(Nav.Up);
                case Key.Down: return Do(Nav.Down);
                case Key.Left: return Do(Nav.Left);
                case Key.Right: return Do(Nav.Right);
                case Key.Enter: case Key.Space: return again || Do(Nav.Accept);
                case Key.Escape: case Key.Back: return again || Do(Nav.Back);
                case Key.PageUp: return Do(Nav.PrevPage);
                case Key.PageDown: return Do(Nav.NextPage);
                case Key.F2: return again || Do(Nav.Extra);
                case Key.F11:
                    if (again) return true;
                    bool full = Window.WindowStyle == WindowStyle.None;
                    Window.WindowState = WindowState.Normal;
                    Window.WindowStyle = full ? WindowStyle.SingleBorderWindow : WindowStyle.None;
                    if (!full) Window.WindowState = WindowState.Maximized;
                    return true;
            }
            return false;
        }

        static FocusNavigationDirection Way(Nav n)
        {
            return n == Nav.Up ? FocusNavigationDirection.Up : n == Nav.Down ? FocusNavigationDirection.Down : n == Nav.Left ? FocusNavigationDirection.Left : FocusNavigationDirection.Right;
        }

        public bool Do(Nav n)
        {
            if (layers == null) return true;
            var f = Keyboard.FocusedElement as UIElement;
            if (busy != null)
            {
                if (n == Nav.Accept) Press(f);
                return true;
            }
            if (dialog != null)
            {
                bool tall = dialogText != null && dialogText.ScrollableHeight > 1;
                if (n == Nav.Back) CloseDialog();
                else if (n == Nav.Accept) Press(f);
                else if (tall && (n == Nav.Up || n == Nav.Down)) dialogText.ScrollToVerticalOffset(dialogText.VerticalOffset + (n == Nav.Up ? -50 : 50));
                else if (n <= Nav.Right && f != null) f.MoveFocus(new TraversalRequest(n == Nav.Up || n == Nav.Left ? FocusNavigationDirection.Previous : FocusNavigationDirection.Next));
                return true;
            }
            if (PageId == Home)
            {
                int at = f is Button ? side.Children.IndexOf(f) : -1;
                if (at < 0) FocusFirst();
                else if (n == Nav.Accept) Press(f);
                else if (n == Nav.Extra) { if (Extra != null) Guard(Extra); }
                else if (n == Nav.Up || n == Nav.Down) side.Children[(at + (n == Nav.Down ? 1 : -1) + side.Children.Count) % side.Children.Count].Focus();
                return true;
            }
            if (n == Nav.Back) { Back(); return true; }
            if (n == Nav.PrevPage || n == Nav.NextPage)
            {
                // The sections beside this one: the pages with the same parent.
                string parent = Pages.First(x => x.Id == PageId).Parent;
                var near = Pages.Where(x => x.Parent == parent && parent != "").ToList();
                if (near.Count < 2) return true;
                Open(near[(near.FindIndex(x => x.Id == PageId) + (n == Nav.NextPage ? 1 : -1) + near.Count) % near.Count].Id);
                FocusFirst();
                return true;
            }
            if (!(f is Button)) { FocusFirst(); return true; }
            if (n == Nav.Accept) { Press(f); return true; }
            var row = f as Row;
            if (row != null && row.Adjust != null && (n == Nav.Left || n == Nav.Right)) { Guard(() => Change(row, n == Nav.Left ? -1 : 1)); return true; }
            if (n > Nav.Right) return true;
            bool moved = f.MoveFocus(new TraversalRequest(Way(n)));
            if (!moved || Keyboard.FocusedElement == f)
            {
                if (scroll != null && n == Nav.Up) scroll.ScrollToVerticalOffset(0);
                else if (scroll != null && n == Nav.Down) scroll.ScrollToVerticalOffset(scroll.ScrollableHeight);
            }
            return true;
        }

        static void Press(UIElement f)
        {
            var b = f as Button;
            if (b != null && b.IsEnabled) b.RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent));
        }

        public void StartPads()
        {
            if (padTimer != null) return;
            pads = new Pads();
            for (int i = 0; i < held.Length; ++i) held[i] = true;  // a button still pressed is not a new press
            padTimer = new DispatcherTimer(DispatcherPriority.Input) { Interval = TimeSpan.FromMilliseconds(30) };
            padTimer.Tick += (s, e) => PadTick();
            padTimer.Start();
            Hints();
        }

        public void StopPads()  // while the game runs, the controllers are the game's
        {
            if (padTimer != null) padTimer.Stop();
            padTimer = null;
            pads = null;
        }

        void PadTick()
        {
            var now = pads.Read();
            if (pads.Count != padCount) { padCount = pads.Count; Hints(); }
            if (!Window.IsActive) { for (int i = 0; i < held.Length; ++i) held[i] = true; return; }
            for (int i = 0; i < held.Length; ++i)
            {
                if (!now[i]) { held[i] = false; repeat[i] = 0; continue; }
                bool fire = !held[i];
                held[i] = true;
                if (i < 4 && ++repeat[i] > 13 && repeat[i] % 4 == 0) fire = true;
                if (!fire) continue;
                Do((Nav)i);
                if (i >= 4) break;
            }
        }

        public static void OpenPath(string path) { Process.Start(new ProcessStartInfo(path) { UseShellExecute = true }); }

        // The window as a picture of any size, for the documentation and the tests, and what fits at that size.
        public List<string> Save(string png, int width = 0, int height = 0)
        {
            Place(width > 0 ? width : host.ActualWidth, height > 0 ? height : host.ActualHeight);
            Window.UpdateLayout();
            if (scene != null) scene.Draw();
            More();
            var tight = Tight();
            var target = new RenderTargetBitmap((int)layers.Width, (int)layers.Height, 96, 96, PixelFormats.Pbgra32);
            target.Render(layers);
            var e = new PngBitmapEncoder();
            e.Frames.Add(BitmapFrame.Create(target));
            using (var f = System.IO.File.Create(png)) e.Save(f);
            Place(host.ActualWidth, host.ActualHeight);
            return tight;
        }

        // What does not fit where it is, for the tests: texts wider than their place, and how much of the page is out of sight.
        public List<string> Tight()
        {
            var l = new List<string>();
            if (scroll != null && scroll.ScrollableHeight > 1) l.Add("scrolls " + (int)scroll.ScrollableHeight);
            foreach (var t in Tree<TextBlock>(layers))
            {
                if (!t.IsVisible || t.ActualWidth < 1) continue;
                var free = new TextBlock { FontFamily = t.FontFamily, FontSize = t.FontSize, FontWeight = t.FontWeight, FontStyle = t.FontStyle, Text = t.Text };
                free.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity));
                if (t.TextWrapping == TextWrapping.NoWrap && free.DesiredSize.Width > t.ActualWidth + 1.5 && t.Text != "") l.Add("cut: " + t.Text);
                var at = t.TransformToAncestor(layers).TransformBounds(new Rect(t.RenderSize));
                if (at.Right > layers.ActualWidth + 1 || at.Left < -1 || scroll == null && at.Bottom > layers.ActualHeight + 1) l.Add("outside: " + t.Text);
            }
            if (help != null) foreach (var r in Rows.Where(x => x.Help != null))
            {
                var m = Label(r.Help(), 16);
                m.FontFamily = Window.FontFamily;
                m.Measure(new Size(828, double.PositiveInfinity));
                if (m.DesiredSize.Height > 44) l.Add("long help: " + r.Help());
            }
            var foot = side == null ? null : root.Children.OfType<TextBlock>().FirstOrDefault(t => t.Text == Theme.Footer);
            if (foot != null && foot.TransformToAncestor(root).TransformBounds(new Rect(foot.RenderSize)).Right > hints.TransformToAncestor(root).TransformBounds(new Rect(hints.RenderSize)).Left) l.Add("footer over hints");
            return l;
        }
    }
}
