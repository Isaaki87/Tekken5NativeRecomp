// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

import java.io.FileInputStream;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;

/**
 * Which Tekken 5 a disc image is, read through the storage access framework: the file is never copied.
 * The edition is the boot program named in the root directory of the ISO 9660 volume (SCES_532.02 or SLUS_210.59), as the
 * Windows launcher and the game itself decide it.
 */
final class Disc {
    static final int UNREADABLE = -1, UNKNOWN = 0;

    /** Store.PAL, Store.US, or null with *why set to UNREADABLE or UNKNOWN. */
    static String edition(Context c, Uri uri, int[] why) {
        why[0] = UNREADABLE;
        try (ParcelFileDescriptor pfd = c.getContentResolver().openFileDescriptor(uri, "r");
             FileInputStream in = new FileInputStream(pfd.getFileDescriptor());
             FileChannel ch = in.getChannel()) {
            ByteBuffer pvd = read(ch, 16L * 2048, 2048);
            if (pvd == null || pvd.get(0) != 1 || !"CD001".equals(new String(pvd.array(), 1, 5, StandardCharsets.US_ASCII))) return null;
            why[0] = UNKNOWN;
            long lba = pvd.getInt(156 + 2) & 0xffffffffL;
            int size = pvd.getInt(156 + 10);
            if (size <= 0 || size > 64 * 2048) return null;
            ByteBuffer dir = read(ch, lba * 2048, size);
            if (dir == null) return null;
            byte[] d = dir.array();
            for (int at = 0; at < size;) {
                int len = d[at] & 0xff;
                if (len == 0) {  // records never cross a sector: the rest of this one is empty
                    at = (at / 2048 + 1) * 2048;
                    continue;
                }
                if (at + 33 > size) break;
                int nameLen = d[at + 32] & 0xff;
                if (at + 33 + nameLen > size) break;
                String name = new String(d, at + 33, nameLen, StandardCharsets.US_ASCII);
                if (name.startsWith("SCES_532.02")) return Store.PAL;
                if (name.startsWith("SLUS_210.59")) return Store.US;
                at += len;
            }
            return null;
        } catch (Exception e) {
            return null;
        }
    }

    private static ByteBuffer read(FileChannel ch, long at, int n) throws java.io.IOException {
        ByteBuffer b = ByteBuffer.allocate(n).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        while (b.hasRemaining()) {
            if (ch.read(b, at + b.position()) <= 0) return null;
        }
        b.rewind();
        return b;
    }

    static String name(Context c, Uri uri) {
        try (Cursor k = c.getContentResolver().query(uri, new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (k != null && k.moveToFirst()) return k.getString(0);
        } catch (Exception ignored) {
        }
        String s = uri.getLastPathSegment();
        return s == null ? "?" : s;
    }
}
