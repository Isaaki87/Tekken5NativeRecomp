// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
//
// IronShell: the window every launcher of the Iron ports can share (after Tekken Tag Tournament Native Recomp's): a
// sidebar of pages, rows that take the focus whole, dialogs inside the window, and keyboard, mouse and controller doing
// the same eight things. Nothing here knows a game: a port gives its name, its colour, its words and its pages.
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
    public enum Nav { Up, Down, Left, Right, Accept, Back, PrevPage, NextPage }

    public sealed class Theme
    {
        public string Title, Brand, SubBrand = "NATIVE RECOMP", Footer = "";
        public string Accent = "#D42A40", AccentLight = "#FF7486";
        public ImageSource Icon;
    }

    // One setting: the whole row takes the focus. Left and right change the value; accept runs it or goes to the next value.
    public sealed class Row : Button
    {
        public string Id;
        public Func<string> Value, Help;
        public Func<bool> On, Active;
        public Func<int> Level;  // 0..100: drawn as a bar
        public Action<int> Adjust;
        public Action Run;
        public TextBlock Title, HelpText, ValueText;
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
    }

    public class Shell
    {
        const string TextMain = "#F4F4F6", TextDim = "#A6A7B0", PanelColor = "#17181E", Edge = "#26272F";
        static readonly BrushConverter converter = new BrushConverter();
        public static Brush Color(string c) { return (Brush)converter.ConvertFromString(c); }

        public readonly Window Window;
        public readonly Theme Theme;
        public readonly List<Page> Pages = new List<Page>();
        public readonly List<Row> Rows = new List<Row>();
        public readonly Func<string, string> Words;  // yes, no, close, keys_hint, pad_hint
        public string PageId { get; private set; }
        public bool DialogOpen { get { return dialog != null; } }
        public Action<Exception> Failed;  // what a page's action threw
        public Action Changed;            // after any setting is changed
        public Func<bool> MayClose = () => true;

        readonly ScaleTransform zoom = new ScaleTransform(1, 1);
        Grid layers, root;
        StackPanel side;
        ContentControl body;
        TextBlock hints;
        Border dialog;
        ScrollViewer dialogText;
        UIElement before;
        Pads pads;
        DispatcherTimer padTimer;
        readonly bool[] held = new bool[8];
        readonly int[] repeat = new int[8];
        int padCount = -1;

        public Shell(Theme theme, Func<string, string> words)
        {
            Theme = theme;
            Words = words;
            var work = SystemParameters.WorkArea;
            Window = new Window
            {
                Title = theme.Title, Width = Math.Min(1120, work.Width - 24), Height = Math.Min(700, work.Height - 24), MinWidth = 640, MinHeight = 400,
                WindowStartupLocation = WindowStartupLocation.CenterScreen, Background = Color("#0E0F13"), Foreground = Color(TextMain),
                FontFamily = new FontFamily("Segoe UI"), FontSize = 15, UseLayoutRounding = true, Icon = theme.Icon,
            };
            if (work.Height < 780) Window.WindowState = WindowState.Maximized;  // a handheld or a small screen
            TextOptions.SetTextFormattingMode(Window, TextFormattingMode.Ideal);
            Window.Resources = (ResourceDictionary)XamlReader.Parse(Styles);
            Window.Closing += (s, e) => e.Cancel = !MayClose();
            Window.Closed += (s, e) => StopPads();
            Window.PreviewKeyDown += (s, e) => e.Handled = KeyPressed(e.Key == Key.System ? e.SystemKey : e.Key, e.IsRepeat);
            Window.SizeChanged += (s, e) => Fit(e.NewSize.Width, e.NewSize.Height);
            Window.Loaded += (s, e) => { StartPads(); FocusSide(); };
        }

        // The size of the letters follows the window: read the same on a seven inch screen and on a large monitor.
        public void Fit(double w, double h)
        {
            if (!(w > 0) || !(h > 0)) return;
            zoom.ScaleX = zoom.ScaleY = Math.Max(0.8, Math.Min(2.6, Math.Min(w / 1060, h / 640)));
        }

        const string Styles = @"<ResourceDictionary xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' xmlns:x='http://schemas.microsoft.com/winfx/2006/xaml'>
 <Style TargetType='Button'>
  <Setter Property='Foreground' Value='#F4F4F6'/><Setter Property='Background' Value='#22232B'/><Setter Property='BorderBrush' Value='Transparent'/><Setter Property='BorderThickness' Value='2'/>
  <Setter Property='Padding' Value='16,8'/><Setter Property='FontSize' Value='15'/><Setter Property='FocusVisualStyle' Value='{x:Null}'/><Setter Property='Cursor' Value='Hand'/>
  <Setter Property='Template'><Setter.Value><ControlTemplate TargetType='Button'>
   <Border x:Name='b' Background='{TemplateBinding Background}' BorderBrush='{TemplateBinding BorderBrush}' BorderThickness='{TemplateBinding BorderThickness}' CornerRadius='7' Padding='{TemplateBinding Padding}'>
    <ContentPresenter HorizontalAlignment='{TemplateBinding HorizontalContentAlignment}' VerticalAlignment='{TemplateBinding VerticalContentAlignment}'/></Border>
   <ControlTemplate.Triggers>
    <Trigger Property='IsMouseOver' Value='True'><Setter TargetName='b' Property='Opacity' Value='0.88'/></Trigger>
    <Trigger Property='IsKeyboardFocused' Value='True'><Setter TargetName='b' Property='BorderBrush' Value='#FF5A6E'/></Trigger>
    <Trigger Property='IsEnabled' Value='False'><Setter TargetName='b' Property='Opacity' Value='0.4'/></Trigger>
   </ControlTemplate.Triggers></ControlTemplate></Setter.Value></Setter>
 </Style>
 <Style TargetType='ScrollBar'><Setter Property='Width' Value='8'/><Setter Property='MinWidth' Value='8'/><Setter Property='Template'><Setter.Value><ControlTemplate TargetType='ScrollBar'>
  <Track x:Name='PART_Track' IsDirectionReversed='True'><Track.Thumb><Thumb><Thumb.Template><ControlTemplate TargetType='Thumb'><Border Background='#4A4B57' CornerRadius='4' Margin='1,0,1,0'/></ControlTemplate></Thumb.Template></Thumb></Track.Thumb></Track>
 </ControlTemplate></Setter.Value></Setter></Style>
</ResourceDictionary>";

        // ---- Pieces --------------------------------------------------------------------------------------------------

        public static TextBlock Label(string s, double size = 15, string color = TextDim, bool strong = false)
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
            var b = new Button { Content = text, Margin = new Thickness(0, 0, 10, 0), MinHeight = 40 };
            if (strong) { b.Background = Color("#BF2033"); b.FontWeight = FontWeights.SemiBold; }
            AutomationProperties.SetName(b, text);
            b.Click += (s, e) => Guard(a);
            return b;
        }

        public Border Card(UIElement child, bool lit)
        {
            return new Border
            {
                Child = child, Background = Color(PanelColor), CornerRadius = new CornerRadius(9), Padding = new Thickness(22, 18, 22, 18),
                Margin = new Thickness(0, 0, 0, 12), BorderBrush = Color(lit ? "#5A1E2A" : Edge), BorderThickness = new Thickness(1),
            };
        }

        public ProgressBar Progress(bool visible)
        {
            return new ProgressBar
            {
                Height = 6, Margin = new Thickness(0, 0, 0, 12), Maximum = 1, Visibility = visible ? Visibility.Visible : Visibility.Collapsed,
                Foreground = Color(Theme.Accent), Background = Color("#34353F"), BorderThickness = new Thickness(0),
            };
        }

        public void Heading(Panel p, string text)
        {
            p.Children.Add(new TextBlock
            {
                Text = text.ToUpperInvariant(), FontSize = 12.5, FontWeight = FontWeights.SemiBold, Foreground = Color(Theme.AccentLight), TextWrapping = TextWrapping.Wrap,
                Margin = new Thickness(4, p.Children.Count == 0 ? 0 : 12, 0, 6),
            });
        }

        public TextBlock Paragraph(Panel p, string s, string color = TextDim)
        {
            var t = Label(s, 13.5, color);
            t.Margin = new Thickness(4, 2, 0, 10);
            p.Children.Add(t);
            return t;
        }

        Row Add(Panel p, Row r, string title)
        {
            r.Style = (Style)Window.Resources[typeof(Button)];
            r.Background = Color(PanelColor);
            r.HorizontalContentAlignment = HorizontalAlignment.Stretch;
            r.Padding = new Thickness(14, 7, 10, 7);
            r.Margin = new Thickness(0, 0, 0, 5);
            r.MinHeight = 50;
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
                r.ValueText = Label("", 15, TextMain, true);
                if (r.Adjust == null) { r.ValueText.Margin = new Thickness(0, 0, 8, 0); right.Children.Add(r.ValueText); }
                else
                {
                    r.ValueText.TextAlignment = TextAlignment.Center;
                    r.ValueText.VerticalAlignment = VerticalAlignment.Center;
                    right.Children.Add(Arrow(r, "◀", -1));
                    var c = new StackPanel { Width = 210, VerticalAlignment = VerticalAlignment.Center };
                    c.Children.Add(r.ValueText);
                    if (r.Level != null)
                    {
                        r.Bar = new Border { Height = 5, CornerRadius = new CornerRadius(2.5), Background = Color(Theme.Accent), HorizontalAlignment = HorizontalAlignment.Left };
                        c.Children.Add(new Border { Height = 5, CornerRadius = new CornerRadius(2.5), Background = Color("#34353F"), Child = r.Bar, Margin = new Thickness(4, 3, 4, 0) });
                    }
                    right.Children.Add(c);
                    right.Children.Add(Arrow(r, "▶", 1));
                }
            }
            var left = new StackPanel { VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 12, 0) };
            r.Title = Label(title, 16, TextMain);
            left.Children.Add(r.Title);
            if (r.Help != null) { r.HelpText = Label("", 12.5); left.Children.Add(r.HelpText); }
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
            var a = new TextBlock { Text = glyph, FontSize = 15, Width = 30, TextAlignment = TextAlignment.Center, VerticalAlignment = VerticalAlignment.Center, Foreground = Color("#8A8B95"), Background = Brushes.Transparent, Padding = new Thickness(0, 8, 0, 8) };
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
                if (r.Help != null) { r.HelpText.Text = r.Help(); r.HelpText.Visibility = r.HelpText.Text == "" ? Visibility.Collapsed : Visibility.Visible; }
                if (r.ValueText != null) r.ValueText.Text = r.Value();
                if (r.On != null)
                {
                    bool v = r.On();
                    r.Pill.Background = Color(v ? Theme.Accent : "#3A3B45");
                    r.Knob.HorizontalAlignment = v ? HorizontalAlignment.Right : HorizontalAlignment.Left;
                }
                if (r.Bar != null) r.Bar.Width = 202.0 * Math.Max(0, Math.Min(100, r.Level())) / 100;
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

        // Draws the whole window again: at the start and when the language changes.
        public void Build(string page)
        {
            layers = new Grid { Background = Color("#0E0F13") };
            root = new Grid { LayoutTransform = zoom };
            root.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(212) });
            root.ColumnDefinitions.Add(new ColumnDefinition());
            var left = new DockPanel { Background = Color("#121319"), LastChildFill = true };
            var brand = new StackPanel { Margin = new Thickness(20, 18, 12, 14) };
            brand.Children.Add(new TextBlock { Text = Theme.Brand, FontSize = 21, FontWeight = FontWeights.Bold, Foreground = Color(TextMain) });
            brand.Children.Add(Label(Theme.SubBrand, 12, "#FF5A6E", true));
            DockPanel.SetDock(brand, Dock.Top);
            left.Children.Add(brand);
            var foot = Label(Theme.Footer, 10.5, "#85868F");
            foot.Margin = new Thickness(20, 6, 10, 14);
            DockPanel.SetDock(foot, Dock.Bottom);
            left.Children.Add(foot);
            side = new StackPanel { Margin = new Thickness(10, 0, 10, 0) };
            KeyboardNavigation.SetDirectionalNavigation(side, KeyboardNavigationMode.Contained);
            foreach (var x in Pages)
            {
                string id = x.Id, name = x.Title();
                var item = new Button
                {
                    Content = name, Tag = id, HorizontalContentAlignment = HorizontalAlignment.Left, Margin = new Thickness(0, 0, 0, 3), Padding = new Thickness(12, 7, 8, 7), MinHeight = 40, FontSize = 15.5,
                };
                AutomationProperties.SetName(item, name);
                item.Click += (s, e) => { Open(id); FocusFirst(); };
                side.Children.Add(item);
            }
            left.Children.Add(new ScrollViewer { Content = side, VerticalScrollBarVisibility = ScrollBarVisibility.Hidden, Focusable = false });
            root.Children.Add(left);
            var main = new DockPanel { Margin = new Thickness(24, 18, 18, 8) };
            Grid.SetColumn(main, 1);
            root.Children.Add(main);
            hints = Label("", 12, "#85868F");
            hints.TextWrapping = TextWrapping.NoWrap;
            hints.Margin = new Thickness(4, 6, 0, 0);
            DockPanel.SetDock(hints, Dock.Bottom);
            main.Children.Add(hints);
            body = new ContentControl { Focusable = false };
            KeyboardNavigation.SetDirectionalNavigation(body, KeyboardNavigationMode.Contained);
            main.Children.Add(body);
            layers.Children.Add(root);
            dialog = null;
            Window.Content = layers;
            Open(page);
        }

        public void Open(string id)
        {
            PageId = id;
            Rows.Clear();
            foreach (Button x in side.Children)
            {
                bool on = (string)x.Tag == id;
                x.Background = Color(on ? "#2A1A20" : "#121319");
                x.Foreground = Color(on ? "#FFFFFF" : "#B9BAC3");
                x.FontWeight = on ? FontWeights.SemiBold : FontWeights.Normal;
            }
            var p = new StackPanel { MaxWidth = 860, HorizontalAlignment = HorizontalAlignment.Stretch, Margin = new Thickness(0, 0, 8, 0) };
            Pages.First(x => x.Id == id).Build(p);
            body.Content = new ScrollViewer { Content = p, VerticalScrollBarVisibility = ScrollBarVisibility.Auto, HorizontalScrollBarVisibility = ScrollBarVisibility.Disabled, Focusable = false };
            Update();
            Hints();
        }

        // The page again, the focus and the scroll where they were: something outside its rows changed.
        public void Reopen()
        {
            var f = Keyboard.FocusedElement as Row;
            string id = f == null ? null : f.Id;
            bool inSide = InSide(), away = !Window.IsKeyboardFocusWithin;
            var old = body.Content as ScrollViewer;
            double at = old == null ? 0 : old.VerticalOffset;
            Open(PageId);
            Window.UpdateLayout();
            ((ScrollViewer)body.Content).ScrollToVerticalOffset(at);
            if (dialog != null || inSide || away) return;
            var r = id == null ? null : Rows.FirstOrDefault(x => x.Id == id);
            if (r != null) r.Focus();
            else FocusFirst();
        }

        void Hints() { hints.Text = Words(pads != null && pads.Count > 0 ? "pad_hint" : "keys_hint"); }

        // ---- Dialogs, inside the window: a controller reaches them -----------------------------------------------------

        public void Choose(string title, string text, params Pick[] picks)
        {
            if (dialog != null) CloseDialog();
            before = Keyboard.FocusedElement as UIElement;
            var p = new StackPanel { Width = 540 };
            p.Children.Add(Label(title, 20, TextMain, true));
            var t = Label(text, 14.5, "#C9CAD2");
            if (text.Length > 420)
            {
                t.Margin = new Thickness(0, 0, 12, 0);
                dialogText = new ScrollViewer { Content = t, MaxHeight = 260, VerticalScrollBarVisibility = ScrollBarVisibility.Auto, Focusable = false, Margin = new Thickness(0, 8, 0, 16) };
                p.Children.Add(dialogText);
            }
            else
            {
                t.Margin = new Thickness(0, 8, 0, 16);
                p.Children.Add(t);
            }
            Panel line = picks.Length > 4 ? (Panel)new StackPanel() : new WrapPanel();
            foreach (var x in picks)
            {
                var pick = x;
                var b = Command(x.Label, () => { CloseDialog(); if (pick.Run != null) pick.Run(); }, x == picks[0] && x.Run != null);
                b.Margin = new Thickness(0, 0, 8, 8);
                if (picks.Length > 4) b.HorizontalContentAlignment = HorizontalAlignment.Left;
                line.Children.Add(b);
            }
            p.Children.Add(picks.Length > 4 ? new ScrollViewer { Content = line, MaxHeight = 300, VerticalScrollBarVisibility = ScrollBarVisibility.Auto, Focusable = false } : (UIElement)line);
            dialog = new Border
            {
                Background = Color("#D00A0B0E"),
                Child = new Border
                {
                    Child = p, Background = Color("#1B1C23"), BorderBrush = Color("#3A3B46"), BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(10),
                    Padding = new Thickness(26, 22, 18, 14), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center, LayoutTransform = zoom,
                },
            };
            KeyboardNavigation.SetTabNavigation(dialog, KeyboardNavigationMode.Cycle);
            layers.Children.Add(dialog);
            root.IsEnabled = false;
            Window.UpdateLayout();
            ((UIElement)line.Children[0]).Focus();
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
        }

        // ---- Keyboard and controller: the same eight orders ------------------------------------------------------------

        static IEnumerable<X> Tree<X>(DependencyObject o) where X : DependencyObject
        {
            for (int i = 0; o != null && i < VisualTreeHelper.GetChildrenCount(o); ++i)
            {
                var c = VisualTreeHelper.GetChild(o, i);
                if (c is X) yield return (X)c;
                foreach (var y in Tree<X>(c)) yield return y;
            }
        }

        public void FocusSide() { foreach (Button x in side.Children) if ((string)x.Tag == PageId) x.Focus(); }

        public void FocusFirst()
        {
            Window.UpdateLayout();
            var b = Tree<Button>(body).FirstOrDefault(x => x.IsEnabled && x.IsVisible);
            if (b != null) b.Focus();
            else FocusSide();
        }

        bool InSide()
        {
            var f = Keyboard.FocusedElement as Button;
            return f != null && side.Children.Contains(f);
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
            }
            return false;
        }

        static FocusNavigationDirection Way(Nav n)
        {
            return n == Nav.Up ? FocusNavigationDirection.Up : n == Nav.Down ? FocusNavigationDirection.Down : n == Nav.Left ? FocusNavigationDirection.Left : FocusNavigationDirection.Right;
        }

        public bool Do(Nav n)
        {
            var f = Keyboard.FocusedElement as UIElement;
            if (dialog != null)
            {
                if (n == Nav.Back) CloseDialog();
                else if (n == Nav.Accept) Press(f);
                else if (dialogText != null && (n == Nav.Up || n == Nav.Down)) dialogText.ScrollToVerticalOffset(dialogText.VerticalOffset + (n == Nav.Up ? -50 : 50));
                else if (n <= Nav.Right && f != null) f.MoveFocus(new TraversalRequest(n == Nav.Up || n == Nav.Left ? FocusNavigationDirection.Previous : FocusNavigationDirection.Next));
                return true;
            }
            if (n == Nav.PrevPage || n == Nav.NextPage)
            {
                int i = Pages.FindIndex(x => x.Id == PageId) + (n == Nav.NextPage ? 1 : -1);
                Open(Pages[(i + Pages.Count) % Pages.Count].Id);
                FocusFirst();
                return true;
            }
            if (!(f is Button)) { FocusFirst(); return true; }
            if (InSide())
            {
                if (n == Nav.Right || n == Nav.Accept)
                {
                    string id = (string)((Button)f).Tag;
                    if (id != PageId) Open(id);
                    FocusFirst();
                }
                else if (n == Nav.Up || n == Nav.Down)
                {
                    int i = side.Children.IndexOf(f) + (n == Nav.Down ? 1 : -1);
                    if (i >= 0 && i < side.Children.Count)
                    {
                        Open((string)((Button)side.Children[i]).Tag);
                        side.Children[i].Focus();
                    }
                }
                return true;
            }
            if (n == Nav.Back) { FocusSide(); return true; }
            if (n == Nav.Accept) { Press(f); return true; }
            var row = f as Row;
            if (row != null && row.Adjust != null && (n == Nav.Left || n == Nav.Right)) { Guard(() => Change(row, n == Nav.Left ? -1 : 1)); return true; }
            bool moved = f.MoveFocus(new TraversalRequest(Way(n)));
            var now = Keyboard.FocusedElement as FrameworkElement;
            if (n == Nav.Left && (!moved || now == f)) FocusSide();
            else if (now != null) now.BringIntoView();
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
            for (int i = 0; i < 8; ++i)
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

        // The window as a picture, for the documentation and the tests.
        public void Save(string png)
        {
            Window.UpdateLayout();
            var target = new RenderTargetBitmap((int)layers.ActualWidth, (int)layers.ActualHeight, 96, 96, PixelFormats.Pbgra32);
            target.Render(layers);
            var e = new PngBitmapEncoder();
            e.Frames.Add(BitmapFrame.Create(target));
            using (var f = System.IO.File.Create(png)) e.Save(f);
        }
    }
}
