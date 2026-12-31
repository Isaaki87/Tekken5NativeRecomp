// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// How the launcher looks, in a folder that can be changed without building anything again (after the themes of Dragon
// Quest VIII Native Recomp's Adventure Launcher): theme.ini and the pictures it names. Every picture is optional: what is
// missing is drawn by the launcher itself. Pictures are read whole into memory, so the folder is never held open.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace IronLauncher
{
    public sealed class Theme
    {
        public string Title = "", Brand = "", Footer = "";
        public ImageSource Icon;
        public string Folder = "";                      // "" : only what the launcher draws
        readonly Dictionary<string, string> values = new Dictionary<string, string>();
        readonly List<string> places = new List<string>();  // folders where characters are looked for

        // The first of the folders that has a theme.ini gives the theme; characters may lie in any of them.
        public void Load(IEnumerable<string> folders)
        {
            values.Clear();
            places.Clear();
            Folder = "";
            foreach (var d in folders.Where(Directory.Exists))
            {
                places.Add(d);
                string ini = Path.Combine(d, "theme.ini");
                if (Folder != "" || !File.Exists(ini)) continue;
                Folder = d;
                foreach (var l in File.ReadAllLines(ini))
                {
                    int eq = l.IndexOf('=');
                    if (eq > 0 && !l.TrimStart().StartsWith("#", StringComparison.Ordinal)) values[l.Substring(0, eq).Trim()] = l.Substring(eq + 1).Trim();
                }
            }
        }

        public string Get(string key, string fallback) { string v; return values.TryGetValue(key, out v) && v != "" ? v : fallback; }

        public double Number(string key, double fallback)
        {
            double v;
            return double.TryParse(Get(key, ""), NumberStyles.Float, CultureInfo.InvariantCulture, out v) ? v : fallback;
        }

        public Color Colour(string key, string fallback)
        {
            try { return (Color)ColorConverter.ConvertFromString(Get(key, fallback)); }
            catch (FormatException) { return (Color)ColorConverter.ConvertFromString(fallback); }
        }

        public string Accent { get { return Colour("accent", "#E0350C").ToString(); } }
        public string AccentDark { get { return Colour("accent_dark", "#C8161A").ToString(); } }
        public string Gold { get { return Colour("gold", "#FFD27A").ToString(); } }

        // A picture the theme names, no taller than it is shown. Null: not there, or not a picture.
        // The project's own logo, for whoever has no theme folder: the program carries it.
        public BitmapSource SecondLogo;

        public BitmapSource Picture(string key, string fallback, int height)
        {
            string name = Get(key, fallback);
            if (Folder == "" || name == "" || name.IndexOfAny(new[] { ':', '\\', '/' }) >= 0) return null;
            return Read(Path.Combine(Folder, name), height);
        }

        public static BitmapSource Read(string file, int height)
        {
            try
            {
                if (!File.Exists(file)) return null;
                var bytes = new MemoryStream(File.ReadAllBytes(file));
                int own = BitmapDecoder.Create(bytes, BitmapCreateOptions.DelayCreation, BitmapCacheOption.None).Frames[0].PixelHeight;
                bytes.Position = 0;
                var b = new BitmapImage();
                b.BeginInit();
                b.CacheOption = BitmapCacheOption.OnLoad;
                if (height > 0 && height < own) b.DecodePixelHeight = height;
                b.StreamSource = bytes;
                b.EndInit();
                b.Freeze();
                return b;
            }
            catch (Exception e) when (e is IOException || e is NotSupportedException || e is FileFormatException || e is UnauthorizedAccessException || e is ArgumentException || e is System.Runtime.InteropServices.COMException) { return null; }
        }

        // Every character there is a picture of: characters/<name>.png in the theme folders.
        public List<string> Characters()
        {
            return places.Select(d => Path.Combine(d, "characters")).Where(Directory.Exists).SelectMany(d => Directory.GetFiles(d, "*.png"))
                .GroupBy(f => Path.GetFileName(f).ToLowerInvariant()).Select(g => g.First()).OrderBy(f => f, StringComparer.OrdinalIgnoreCase).ToList();
        }

        // Two different ones by chance, and not the two of last time ("a|b") when there is a choice.
        public static string[] Pair(IList<string> all, string last, Random chance)
        {
            if (all.Count < 2) return all.ToArray();
            var before = (last ?? "").Split('|');
            string a, b;
            int tries = 0;
            do
            {
                a = all[chance.Next(all.Count)];
                do b = all[chance.Next(all.Count)]; while (b == a);
            } while (all.Count > 2 && before.Contains(Path.GetFileNameWithoutExtension(a)) && before.Contains(Path.GetFileNameWithoutExtension(b)) && ++tries < 100);
            return new[] { a, b };
        }
    }
}
