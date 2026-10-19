package org.monolith;

import android.content.Context;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.system.Os;
import android.system.StructStat;

import java.io.Closeable;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.zip.Inflater;
import java.util.zip.InflaterInputStream;

/**
 * ZIP reader that goes through the central directory and reads each entry from
 * its own recorded offset.
 *
 * <p>{@code java.util.zip.ZipInputStream} walks an archive as a single stream.
 * That has two consequences that hurt exactly here, on multi-gigabyte game
 * archives picked through the document picker:
 *
 * <ul>
 *   <li>it has to inflate every entry just to learn its name and to find where
 *       the next one begins, so listing a 3.5 GB archive costs half a minute of
 *       decompression before a single file is written;
 *   <li>if one compressed sequence is unreadable, the whole import dies. There
 *       is no way to continue, because the position of every following entry is
 *       known only by having walked past the one that broke.
 * </ul>
 *
 * <p>The central directory already lists every entry with its size and its
 * offset, so nothing has to be decompressed to be listed, and a damaged entry
 * costs that one file. Sizes also come from the directory instead of being
 * inferred, which is the second thing a streaming reader gets wrong on archives
 * written by Info-ZIP, where the local header carries zeroes and the real
 * figures arrive after the data in a descriptor.
 */
final class CentralDirZip implements Closeable {

    private static final int EOCD_SIG = 0x06054b50;
    private static final int EOCD64_LOCATOR_SIG = 0x07064b50;
    private static final int EOCD64_SIG = 0x06064b50;
    private static final int CD_SIG = 0x02014b50;
    private static final int LOC_SIG = 0x04034b50;

    private static final int METHOD_STORE = 0;
    private static final int METHOD_DEFLATE = 8;

    /** Enough to hold the end-of-directory record plus the longest comment. */
    private static final int MAX_EOCD_SEARCH = 0xFFFF + 22;

    private static final int CHUNK = 256 * 1024;

    /** One central-directory record. */
    static final class Entry {
        final String name;
        final int method;
        final long crc;
        final long compressedSize;
        final long size;
        final long headerOffset;

        Entry(String name, int method, long crc, long compressedSize, long size, long headerOffset) {
            this.name = name;
            this.method = method;
            this.crc = crc;
            this.compressedSize = compressedSize;
            this.size = size;
            this.headerOffset = headerOffset;
        }
    }

    private final ParcelFileDescriptor mPfd;
    private final long mFileSize;

    private CentralDirZip(ParcelFileDescriptor pfd, long fileSize) {
        mPfd = pfd;
        mFileSize = fileSize;
    }

    /**
     * @throws IOException when the archive has no readable central directory.
     *         Callers that can fall back to a streaming import should catch it.
     */
    static CentralDirZip open(Context ctx, Uri uri) throws IOException {
        final ParcelFileDescriptor pfd = ctx.getContentResolver().openFileDescriptor(uri, "r");
        if (pfd == null) {
            throw new IOException("Cannot open " + uri);
        }
        try {
            final StructStat st;
            try {
                st = Os.fstat(pfd.getFileDescriptor());
            } catch (android.system.ErrnoException e) {
                throw new IOException("Cannot stat " + uri + ": " + e.getMessage(), e);
            }
            if (st.st_size < 22) {
                throw new IOException("Not a ZIP archive (too small: " + st.st_size + " bytes)");
            }
            return new CentralDirZip(pfd, st.st_size);
        } catch (IOException | RuntimeException e) {
            closeQuietly(pfd);
            throw e;
        }
    }

    // ---------------------------------------------------------------- reading

    private int read(long offset, byte[] buf, int len) throws IOException {
        if (offset < 0 || offset >= mFileSize) {
            throw new EOFException("Read past end of archive at " + offset);
        }
        int total = 0;
        while (total < len) {
            final int want = Math.min(len - total, CHUNK);
            final int got;
            try {
                got = Os.pread(mPfd.getFileDescriptor(), buf, total, want, offset + total);
            } catch (android.system.ErrnoException e) {
                throw new IOException("Read failed at " + (offset + total) + ": " + e.getMessage(), e);
            }
            if (got <= 0) {
                throw new EOFException("Unexpected end of archive at " + (offset + total));
            }
            total += got;
        }
        return total;
    }

    private static int u16(byte[] b, int o) {
        return (b[o] & 0xFF) | ((b[o + 1] & 0xFF) << 8);
    }

    private static long u32(byte[] b, int o) {
        return (b[o] & 0xFFL) | ((b[o + 1] & 0xFFL) << 8)
                | ((b[o + 2] & 0xFFL) << 16) | ((b[o + 3] & 0xFFL) << 24);
    }

    private static long u64(byte[] b, int o) {
        long v = 0;
        for (int i = 7; i >= 0; --i) {
            v = (v << 8) | (b[o + i] & 0xFFL);
        }
        return v;
    }

    /**
     * Reads every record of the central directory.
     *
     * @throws IOException when the directory is missing or malformed, which is
     *         the one case a streaming reader would still have handled.
     */
    List<Entry> entries() throws IOException {
        long cdOffset;
        long cdSize;
        long count;

        final int tailLen = (int) Math.min(mFileSize, MAX_EOCD_SEARCH);
        final byte[] tail = new byte[tailLen];
        read(mFileSize - tailLen, tail, tailLen);

        int eocd = -1;
        for (int i = tailLen - 22; i >= 0; --i) {
            if (u32(tail, i) == (EOCD_SIG & 0xFFFFFFFFL)) {
                eocd = i;
                break;
            }
        }
        if (eocd < 0) {
            throw new IOException("No ZIP end-of-directory record found");
        }

        count = u16(tail, eocd + 10);
        cdSize = u32(tail, eocd + 12);
        cdOffset = u32(tail, eocd + 16);

        final boolean need64 = count == 0xFFFF || cdSize == 0xFFFFFFFFL || cdOffset == 0xFFFFFFFFL;
        if (need64) {
            // The locator sits immediately before the classic record and points
            // at the 64-bit one, which carries the real figures.
            if (eocd < 20 || u32(tail, eocd - 20) != (EOCD64_LOCATOR_SIG & 0xFFFFFFFFL)) {
                throw new IOException("Archive needs ZIP64 but has no ZIP64 locator");
            }
            final long eocd64 = u64(tail, eocd - 20 + 8);
            final byte[] rec = new byte[56];
            read(eocd64, rec, 56);
            if (u32(rec, 0) != (EOCD64_SIG & 0xFFFFFFFFL)) {
                throw new IOException("ZIP64 end-of-directory record not found at " + eocd64);
            }
            count = u64(rec, 32);
            cdSize = u64(rec, 40);
            cdOffset = u64(rec, 48);
        }

        if (cdOffset < 0 || cdOffset >= mFileSize) {
            throw new IOException("Central directory offset " + cdOffset + " is outside the archive");
        }
        if (cdSize < 0 || cdOffset + cdSize > mFileSize) {
            // Trust the record over a count that does not fit: reading what is
            // actually there beats refusing to open the archive at all.
            cdSize = mFileSize - cdOffset;
        }

        final byte[] cd = new byte[(int) cdSize];
        read(cdOffset, cd, (int) cdSize);

        final List<Entry> out = new ArrayList<>((int) Math.min(count, 1 << 20));
        int p = 0;
        while (p + 46 <= cd.length && u32(cd, p) == (CD_SIG & 0xFFFFFFFFL)) {
            final int method = u16(cd, p + 10);
            long crc = u32(cd, p + 16);
            long csize = u32(cd, p + 20);
            long usize = u32(cd, p + 24);
            final int nlen = u16(cd, p + 28);
            final int elen = u16(cd, p + 30);
            final int clen = u16(cd, p + 32);
            long lho = u32(cd, p + 42);

            if (p + 46 + nlen > cd.length) {
                throw new IOException("Central directory is truncated at entry " + out.size());
            }
            final String name = decodeName(cd, p + 46, nlen, (u16(cd, p + 8) & 0x0800) != 0);

            // ZIP64 parks the values that did not fit in the record in an extra
            // field, in a fixed order and only for the ones that overflowed.
            if (csize == 0xFFFFFFFFL || usize == 0xFFFFFFFFL || lho == 0xFFFFFFFFL) {
                int q = p + 46 + nlen;
                final int extraEnd = q + elen;
                while (q + 4 <= extraEnd) {
                    final int id = u16(cd, q);
                    final int size = u16(cd, q + 2);
                    if (id == 0x0001) {
                        int r = q + 4;
                        if (usize == 0xFFFFFFFFL && r + 8 <= extraEnd) { usize = u64(cd, r); r += 8; }
                        if (csize == 0xFFFFFFFFL && r + 8 <= extraEnd) { csize = u64(cd, r); r += 8; }
                        if (lho == 0xFFFFFFFFL && r + 8 <= extraEnd) { lho = u64(cd, r); }
                        break;
                    }
                    q += 4 + size;
                }
            }

            out.add(new Entry(name, method, crc, csize, usize, lho));
            p += 46 + nlen + elen + clen;
        }

        if (out.isEmpty()) {
            throw new IOException("Central directory contains no entries");
        }
        return out;
    }

    /**
     * Bit 11 of the flags says the name is UTF-8. Without it the spec says
     * CP437, but archives assembled on Unix overwhelmingly store UTF-8 anyway,
     * so names are decoded as UTF-8 first and only fall back when that produces
     * a replacement character.
     */
    private static String decodeName(byte[] b, int off, int len, boolean utf8) {
        if (utf8) {
            return new String(b, off, len, java.nio.charset.StandardCharsets.UTF_8);
        }
        final String asUtf8 = new String(b, off, len, java.nio.charset.StandardCharsets.UTF_8);
        if (!asUtf8.contains("�")) {
            return asUtf8;
        }
        return new String(b, off, len, java.nio.charset.StandardCharsets.ISO_8859_1);
    }

    /**
     * Opens an entry for reading.
     *
     * <p>The stream stops after exactly the number of compressed bytes the
     * directory records, so it never runs into the next entry and never has to
     * hunt for a data descriptor.
     */
    InputStream open(Entry e) throws IOException {
        final byte[] loc = new byte[30];
        read(e.headerOffset, loc, 30);
        if (u32(loc, 0) != (LOC_SIG & 0xFFFFFFFFL)) {
            throw new IOException("Bad local header for " + e.name + " at offset " + e.headerOffset);
        }
        final int nlen = u16(loc, 26);
        final int elen = u16(loc, 28);

        // The local header may repeat the name and the extra field with
        // different lengths than the directory does, so the data offset has to
        // come from the local header rather than from the sizes we already have.
        final long dataOffset = e.headerOffset + 30 + nlen + elen;

        final InputStream raw = new BoundedInputStream(dataOffset, e.compressedSize);
        if (e.method == METHOD_STORE) {
            return raw;
        }
        if (e.method == METHOD_DEFLATE) {
            return new InflaterInputStream(raw, new Inflater(true), CHUNK);
        }
        raw.close();
        throw new IOException(e.name + ": unsupported compression method " + e.method);
    }

    /** Exactly N bytes of the archive, read straight from the descriptor. */
    private final class BoundedInputStream extends InputStream {
        private long mPos;
        private long mLeft;
        private final byte[] mOne = new byte[1];

        BoundedInputStream(long start, long length) {
            mPos = start;
            mLeft = length;
        }

        @Override
        public int read() throws IOException {
            int n = read(mOne, 0, 1);
            return n < 0 ? -1 : (mOne[0] & 0xFF);
        }

        @Override
        public int read(byte[] b, int off, int len) throws IOException {
            if (len == 0) {
                return 0;
            }
            if (mLeft <= 0) {
                return -1;
            }
            final int want = (int) Math.min(len, mLeft);
            // Qualified because InputStream.read(byte[],int,int) is inherited
            // into this class and would otherwise shadow the outer reader.
            CentralDirZip.this.read(mPos, b, want);
            mPos += want;
            mLeft -= want;
            return want;
        }

        @Override
        public int available() {
            return (int) Math.min(mLeft, Integer.MAX_VALUE);
        }
    }

    @Override
    public void close() {
        closeQuietly(mPfd);
    }

    private static void closeQuietly(Closeable c) {
        try {
            c.close();
        } catch (IOException ignored) {
            // Nothing useful to do about a failed close on a read-only handle.
        }
    }
}