// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The editions of the game this package plays, told by the player's own disc image. Each has its own program and its own
// folder for settings and saves; PAL's is the one every version before had, and nothing of it moves.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

namespace T5Launcher
{
    sealed class Edition
    {
        public string Id, Serial, Boot, Exe, Folder, Sha256, Video, DiscRecord;
        public long Size;
        public string[] Videos;

        public string Name { get { return Id == "us" ? "NTSC-U" : "PAL"; } }
        public string Label { get { return "Tekken 5 " + Name + " (" + Serial + ")"; } }

        public static readonly Edition Pal = new Edition
        {
            Id = "pal", Serial = "SCES-53202", Boot = "SCES_532.02", Exe = "tekken5.exe", Folder = "", Size = 4100685824, DiscRecord = "disc.ini",
            Sha256 = "aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce", Video = "pal50", Videos = new[] { "pal50", "pal60", "525p" },
        };
        public static readonly Edition Us = new Edition
        {
            Id = "us", Serial = "SLUS-21059", Boot = "SLUS_210.59", Exe = "tekken5us.exe", Folder = "ntsc-u", Size = 4483547136, DiscRecord = "disc-ntsc-u.ini",
            Sha256 = "a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc", Video = "ntsc", Videos = new[] { "ntsc", "525p" },
        };
        public static readonly Edition[] All = { Pal, Us };

        public static Edition ById(string id) { return All.FirstOrDefault(e => e.Id == id) ?? Pal; }

        // The serial of a PlayStation 2 disc image ("SLPS-25510"), from the names in its root directory; null when it is not one.
        public static string SerialOf(string file)
        {
            try
            {
                using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                {
                    // Volume descriptor, sector 16: the root directory's sector and length; its entries hold the names.
                    var s = new byte[2048];
                    f.Position = 16 * 2048;
                    if (f.Read(s, 0, 2048) != 2048 || s[1] != 'C' || s[2] != 'D') return null;
                    long at = BitConverter.ToUInt32(s, 158) * 2048L;
                    uint length = BitConverter.ToUInt32(s, 166);
                    if (length == 0 || length > 1 << 20 || at >= f.Length) return null;
                    var dir = new byte[Math.Min(65536, length)];
                    f.Position = at;
                    int n = f.Read(dir, 0, dir.Length);
                    var m = System.Text.RegularExpressions.Regex.Match(Encoding.ASCII.GetString(dir, 0, n), @"\b?(S[A-Z]{3})_(\d{3})\.(\d{2})");
                    return m.Success ? m.Groups[1].Value + "-" + m.Groups[2].Value + m.Groups[3].Value : null;
                }
            }
            catch (IOException) { return null; }
            catch (UnauthorizedAccessException) { return null; }
            catch (ArgumentException) { return null; }
        }

        // The edition of an image by its serial. Whether it is the exact dump is checked later, whole.
        public static Edition Of(string file)
        {
            string serial = SerialOf(file);
            return All.FirstOrDefault(e => e.Serial == serial);
        }

        // Quick look for the search through the drives: size first, so that other images are not even opened.
        public static bool Candidate(string file)
        {
            try { long n = new FileInfo(file).Length; return All.Any(e => e.Size == n) && Of(file) != null; }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }
    }
}
