// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The controllers that move through the launcher, read with Windows' own XInput. The game reads its own with SDL, which
// knows many more; one that XInput does not list still plays, and the launcher is used with keyboard or mouse.
using System;
using System.Runtime.InteropServices;

namespace IronLauncher
{
    public sealed class Pads
    {
        [StructLayout(LayoutKind.Sequential)]
        struct State { public uint Packet; public ushort Buttons; public byte Left, Right; public short X, Y, X2, Y2; }

        [DllImport("xinput1_4.dll")]
        static extern uint XInputGetState(uint index, out State state);

        static readonly ushort[] Masks = { 0x0001, 0x0002, 0x0004, 0x0008, 0x1000, 0x2000, 0x0100, 0x0200, 0x8000 };  // in the order of Nav
        readonly bool[] present = new bool[4];
        int turn;
        bool missing;

        public int Count { get; private set; }

        // Which of the nine orders is held on any controller.
        public bool[] Read()
        {
            var now = new bool[Masks.Length];
            Count = 0;
            if (missing) return now;
            ++turn;
            for (uint i = 0; i < 4; ++i)
            {
                if (!present[i] && turn % 30 != 1) continue;  // asking for a controller that is not there is slow: once a second
                State s;
                try { present[i] = XInputGetState(i, out s) == 0; }
                catch (DllNotFoundException) { missing = true; return now; }
                if (!present[i]) continue;
                ++Count;
                for (int b = 0; b < Masks.Length; ++b) now[b] |= (s.Buttons & Masks[b]) != 0;
                now[0] |= s.Y > 18000;
                now[1] |= s.Y < -18000;
                now[2] |= s.X < -18000;
                now[3] |= s.X > 18000;
            }
            return now;
        }
    }
}
