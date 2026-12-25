// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronAdvisor: what this machine is. Windows is asked for the processor, the memory and the screen; the graphics cards
// come from IronCaps, which the game's own program prints (each API asked as the renderer will use it).
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;
using Microsoft.Win32;

namespace IronLauncher
{
    // One graphics API of this machine, with the card the renderer would use.
    public sealed class ApiInfo
    {
        public string Api, Adapter = "", Driver = "", Problem = "";
        public bool Usable, Software, Integrated, OrderedPixels;
        public long LocalMemory;
    }

    public sealed class Machine
    {
        public string Cpu = "", Simd = "SSE2";
        public int Cores, Threads, Width, Height, Refresh;
        public long Memory;
        public List<ApiInfo> Apis = new List<ApiInfo>();

        [StructLayout(LayoutKind.Sequential)]
        struct MemoryStatus { public uint Length, Load; public ulong Total, Free, TotalPage, FreePage, TotalVirtual, FreeVirtual, Extended; }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct DevMode
        {
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Device;
            public short SpecVersion, DriverVersion, Size, DriverExtra;
            public int Fields, X, Y, Orientation, FixedOutput;
            public short Color, Duplex, YResolution, TTOption, Collate;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Form;
            public short LogPixels;
            public int BitsPerPel, Width, Height, Flags, Frequency, IcmMethod, IcmIntent, MediaType, DitherType, Reserved1, Reserved2, PanningWidth, PanningHeight;
        }

        [DllImport("kernel32.dll")] static extern bool GlobalMemoryStatusEx(ref MemoryStatus m);
        [DllImport("kernel32.dll")] static extern bool IsProcessorFeaturePresent(int feature);
        [DllImport("kernel32.dll", SetLastError = true)] static extern bool GetLogicalProcessorInformation(IntPtr buffer, ref int length);
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool EnumDisplaySettingsW(string device, int mode, ref DevMode m);

        public static Machine Read(string capsJson)
        {
            var m = new Machine { Threads = Environment.ProcessorCount };
            m.Cores = CountCores(m.Threads);
            using (var k = Registry.LocalMachine.OpenSubKey(@"HARDWARE\DESCRIPTION\System\CentralProcessor\0"))
                if (k != null) m.Cpu = ((k.GetValue("ProcessorNameString") as string) ?? "").Trim();
            m.Simd = IsProcessorFeaturePresent(40) ? "AVX2" : IsProcessorFeaturePresent(37) ? "SSE4.1" : "SSE2";
            var ram = new MemoryStatus { Length = (uint)Marshal.SizeOf(typeof(MemoryStatus)) };
            if (GlobalMemoryStatusEx(ref ram)) m.Memory = (long)ram.Total;
            var d = new DevMode { Size = (short)Marshal.SizeOf(typeof(DevMode)) };
            if (EnumDisplaySettingsW(null, -1, ref d)) { m.Width = d.Width; m.Height = d.Height; m.Refresh = d.Frequency; }
            m.Apis = ParseCaps(capsJson);
            return m;
        }

        static int CountCores(int fallback)
        {
            int length = 0;
            GetLogicalProcessorInformation(IntPtr.Zero, ref length);
            if (length <= 0) return fallback;
            IntPtr b = Marshal.AllocHGlobal(length);
            try
            {
                if (!GetLogicalProcessorInformation(b, ref length)) return fallback;
                int size = IntPtr.Size == 8 ? 32 : 24, cores = 0;  // SYSTEM_LOGICAL_PROCESSOR_INFORMATION
                for (int at = 0; at + size <= length; at += size)
                    if (Marshal.ReadInt32(b, at + IntPtr.Size) == 0) ++cores;  // RelationProcessorCore
                return cores > 0 ? cores : fallback;
            }
            finally { Marshal.FreeHGlobal(b); }
        }

        static object At(object o, string key)
        {
            var d = o as Dictionary<string, object>;
            object v;
            return d != null && d.TryGetValue(key, out v) ? v : null;
        }

        static bool Is(object o, string key) { var v = At(o, key); return v is bool && (bool)v; }

        // IronCaps' JSON (coregs::caps::json). Nothing readable: no API, and the advisor says so.
        public static List<ApiInfo> ParseCaps(string json)
        {
            var list = new List<ApiInfo>();
            object top;
            try { top = new JavaScriptSerializer().DeserializeObject(json ?? ""); }
            catch (ArgumentException) { return list; }
            catch (InvalidOperationException) { return list; }
            foreach (var r in (At(top, "apis") as object[]) ?? new object[0])
            {
                var a = new ApiInfo { Api = Convert.ToString(At(r, "api"), CultureInfo.InvariantCulture), Problem = Convert.ToString(At(r, "problem"), CultureInfo.InvariantCulture) ?? "" };
                var cards = (At(r, "adapters") as object[]) ?? new object[0];
                var best = cards.FirstOrDefault(c => Is(c, "compatible") && !Is(c, "software")) ?? cards.FirstOrDefault(c => Is(c, "compatible"));
                if (best != null)
                {
                    a.Usable = true;
                    a.Adapter = Convert.ToString(At(best, "name"), CultureInfo.InvariantCulture);
                    a.Driver = Convert.ToString(At(best, "driver"), CultureInfo.InvariantCulture);
                    a.Software = Is(best, "software");
                    a.Integrated = Is(best, "integrated");
                    a.OrderedPixels = Is(best, "ordered_pixels");
                    a.LocalMemory = Convert.ToInt64(At(best, "local_mib") ?? 0, CultureInfo.InvariantCulture) << 20;
                }
                else if (a.Problem == "" && cards.Length > 0) a.Problem = Convert.ToString(At(cards[0], "missing"), CultureInfo.InvariantCulture) ?? "";
                list.Add(a);
            }
            return list;
        }

        // The card and its driver: a recommendation is about them, and is asked for again when they change.
        public string Fingerprint
        {
            get { return string.Join(" | ", Apis.Where(a => a.Usable).Select(a => a.Adapter + " " + a.Driver).Distinct()); }
        }
    }
}
