// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The picture behind the pages: the theme's background or a fire drawn here, lightning, two characters and embers. It moves
// only while it is being looked at, twelve times a second and in small pictures; stopped, it costs nothing, and Release gives
// back all it holds.
using System;
using System.Collections.Generic;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

namespace IronLauncher
{
    public sealed class Scene : Grid
    {
        const int FireW = 240, FireH = 135;
        readonly Theme theme;
        readonly DispatcherTimer timer;
        readonly Image fire = new Image { Stretch = Stretch.Fill }, left = new Image(), right = new Image();
        readonly Canvas people = new Canvas();
        readonly Drawn sparks = new Drawn(), bolts = new Drawn();
        readonly Random chance = new Random(7);
        readonly double[] ember = new double[4 * 60];
        WriteableBitmap flames;
        byte[] pixels;
        static float[] table;
        double time;
        int bolt = -1;
        bool own;
        public bool Moving { get { return timer.IsEnabled; } }

        // A drawing kept as it is until it is drawn again.
        sealed class Drawn : FrameworkElement
        {
            readonly DrawingVisual visual = new DrawingVisual();
            public Drawn() { AddVisualChild(visual); IsHitTestVisible = false; }
            protected override int VisualChildrenCount { get { return 1; } }
            protected override Visual GetVisualChild(int i) { return visual; }
            public DrawingContext Open() { return visual.RenderOpen(); }
        }

        public Scene(Theme t, string[] characters, int height)
        {
            theme = t;
            IsHitTestVisible = false;
            ClipToBounds = true;
            RenderOptions.SetBitmapScalingMode(fire, BitmapScalingMode.Linear);
            var picture = theme.Picture("background", "background.png", height) ?? theme.Picture("background", "background.jpg", height);
            own = picture == null;
            if (own) { flames = new WriteableBitmap(FireW, FireH, 96, 96, PixelFormats.Bgr32, null); pixels = new byte[FireW * FireH * 4]; fire.Source = flames; }
            else { fire.Source = picture; fire.Stretch = Stretch.UniformToFill; }
            Children.Add(fire);
            if (theme.Get("lightning", own ? "1" : "0") != "0") Children.Add(bolts);
            foreach (var i in new[] { right, left }) { RenderOptions.SetBitmapScalingMode(i, BitmapScalingMode.HighQuality); people.Children.Add(i); }
            Children.Add(people);
            if (theme.Get("characters", "1") != "0")
            {
                if (characters.Length > 0) left.Source = Theme.Read(characters[0], height);
                if (characters.Length > 1) right.Source = Theme.Read(characters[1], height);
                if (characters.Length == 1) { right.Source = left.Source; left.Source = null; }
            }
            Children.Add(Shade(new Point(0, 0), new Point(1, 0), new[] { 0, 0.345, 0.56 }, new byte[] { 0xF4, 0xF0, 0 }));
            Children.Add(Shade(new Point(0, 1), new Point(0, 0), new[] { 0, 0.08, 0.24 }, new byte[] { 0xFF, 0xD0, 0 }));
            Children.Add(sparks);
            for (int i = 0; i < ember.Length; ++i) ember[i] = chance.NextDouble();
            timer = new DispatcherTimer(DispatcherPriority.Background) { Interval = TimeSpan.FromMilliseconds(80) };
            timer.Tick += (s, e) => { time += 0.08; Draw(); };
            SizeChanged += (s, e) => { Place(); bolt = -1; Draw(); };
        }

        FrameworkElement Shade(Point from, Point to, double[] at, byte[] alpha)
        {
            var c = theme.Colour("shade", "#050304");
            var g = new LinearGradientBrush { StartPoint = from, EndPoint = to };
            for (int i = 0; i < at.Length; ++i) g.GradientStops.Add(new GradientStop(Color.FromArgb(alpha[i], c.R, c.G, c.B), at[i]));
            g.Freeze();
            return new System.Windows.Shapes.Rectangle { Fill = g };
        }

        public void Move(bool on)
        {
            if (on == timer.IsEnabled) return;
            if (on) timer.Start(); else timer.Stop();
        }

        public void Release()
        {
            timer.Stop();
            Children.Clear();
            people.Children.Clear();
            fire.Source = left.Source = right.Source = null;
            flames = null;
            pixels = null;
        }

        // Both stand on the lower edge; the theme can move and size them (fractions of the picture).
        void Place()
        {
            double w = ActualWidth, h = ActualHeight, size = h * theme.Number("character_height", 0.94);
            foreach (var x in new[] { new { I = left, C = theme.Number("left_x", 0.525) }, new { I = right, C = theme.Number("right_x", 0.84) } })
            {
                var b = x.I.Source as BitmapSource;
                if (b == null) continue;
                x.I.Height = size;
                x.I.Width = size * b.PixelWidth / b.PixelHeight;
                Canvas.SetLeft(x.I, w * x.C - x.I.Width / 2);
                Canvas.SetTop(x.I, h - size);
            }
        }

        static double Noise(double x, double y)
        {
            const int N = 128;
            if (table == null)
            {
                var r = new Random(5);
                var t = new float[N * N];
                for (int k = 0; k < t.Length; ++k) t[k] = (float)r.NextDouble();
                table = t;
            }
            int i = (int)Math.Floor(x), j = (int)Math.Floor(y);
            double f = x - i, g = y - j, u = f * f * (3 - 2 * f), v = g * g * (3 - 2 * g);
            int a = i & 127, b = (a + 1) & 127, c = (j & 127) * N, d = ((j + 1) & 127) * N;
            return (table[c + a] * (1 - u) + table[c + b] * u) * (1 - v) + (table[d + a] * (1 - u) + table[d + b] * u) * v;
        }

        static byte Level(double v) { return (byte)(255 * Math.Max(0, Math.Min(1, v))); }

        void Fire(double t)
        {
            const double S = 320.0 / FireW;
            for (int y = 0; y < FireH; ++y)
                for (int x = 0; x < FireW; ++x)
                {
                    double k = (double)x / FireW, m = Math.Min(1, Math.Max(0, (k - 0.30) / 0.3)), v = 0, X = x * S, Y = y * S;
                    if (m > 0)
                    {
                        double q = Noise(X * .024, Y * .02 + t * .8) * 3.2, e = 1 - Math.Abs(Noise(X * .05 + q, Y * .022 + t * 1.4) * 2 - 1);
                        double n = e * .42 + Noise(X * .1 + q * 1.6, Y * .045 + t * 2.4) * .3 + (1 - Math.Abs(Noise(X * .21 + q * 2, Y * .09 + t * 4) * 2 - 1)) * .18 + Noise(X * .45, Y * .2 + t * 6) * .1;
                        v = Math.Max(0, Math.Min(1, (n * 2.1 - .72 - (1 - (double)y / FireH) * .62 + .2 * (1 - Math.Abs(k - .7) * 2)) * m * 1.25));
                    }
                    double g = Math.Max(0, .10 * m * (1 - Math.Abs(k - .68) * 1.6));
                    int o = (y * FireW + x) * 4;
                    pixels[o] = Level(Math.Max(0, v * 1.5 - 1.1) + g * .18);
                    pixels[o + 1] = Level(Math.Max(0, v * 1.25 - .3) + g * .32);
                    pixels[o + 2] = Level(v * 2.3 + g * 1.8);
                }
            flames.WritePixels(new Int32Rect(0, 0, FireW, FireH), pixels, FireW * 4, 0);
        }

        static void Bolt(DrawingContext d, Random r, Point from, Point to, double swing, double width)
        {
            var p = new List<Point> { from, to };
            for (double a = swing; a > swing / 40; a /= 2)
            {
                var q = new List<Point> { p[0] };
                for (int i = 1; i < p.Count; ++i)
                {
                    q.Add(new Point((p[i - 1].X + p[i].X) / 2 + (r.NextDouble() - .5) * a, (p[i - 1].Y + p[i].Y) / 2 + (r.NextDouble() - .5) * a));
                    q.Add(p[i]);
                }
                p = q;
            }
            var g = new StreamGeometry();
            using (var c = g.Open()) { c.BeginFigure(p[0], false, false); c.PolyLineTo(p.GetRange(1, p.Count - 1), true, true); }
            g.Freeze();
            foreach (var x in new[] { new { W = 9.0, C = Color.FromArgb(0x26, 0x2F, 0x7D, 0xFF) }, new { W = 4.0, C = Color.FromArgb(0x66, 0x6D, 0xB8, 0xFF) }, new { W = 1.3, C = Color.FromRgb(0xF1, 0xF9, 0xFF) } })
            {
                var pen = new Pen(new SolidColorBrush(x.C), x.W * width);
                pen.Freeze();
                d.DrawGeometry(null, pen, g);
            }
        }

        public void Draw()
        {
            double w = ActualWidth, h = ActualHeight, u = Math.Min(w / 1280, h / 720);
            if (w < 1 || h < 1) return;
            if (own && flames != null) Fire(time);
            int now = (int)(time / 1.4);
            if (now != bolt)
            {
                bolt = now;
                var r = new Random(now * 97 + 7);
                using (var d = bolts.Open())
                {
                    Bolt(d, r, new Point(w - 120 * u, -10), new Point(w - 330 * u, h * .62), 170 * u, 2 * u);
                    Bolt(d, r, new Point(w - 30 * u, -10), new Point(w - 60 * u, h * .55), 110 * u, 1.1 * u);
                }
            }
            bolts.Opacity = timer.IsEnabled ? Math.Max(.18, 1 - (time / 1.4 % 1) * 1.5) : 1;
            using (var d = sparks.Open())
                for (int i = 0; i < ember.Length; i += 4)
                {
                    double z = ember[i + 2], v = ((ember[i + 1] - time * (.05 + z * .09)) % 1 + 1) % 1, r = (.7 + z * 2) * u;
                    var b = new SolidColorBrush(z > .6 ? Color.FromRgb(0xFF, 0xD9, 0x8A) : Color.FromRgb(0xFF, 0x7A, 0x2A)) { Opacity = Math.Min(1, v * 2) * (.4 + .6 * ember[i + 3]) };
                    b.Freeze();
                    d.DrawEllipse(b, null, new Point(w * (.34 + ember[i] * .66) + Math.Sin(time * (.6 + ember[i + 3]) + ember[i] * 9) * 18 * u, v * h), r, r * 1.7);
                }
        }
    }
}
