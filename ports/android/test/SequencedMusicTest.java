package com.bore2.game;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;

/** Hand-checked BDM2 fixtures plus optional checks against generated banks. */
public final class SequencedMusicTest {
    private static int checks;
    private static void check(boolean ok, String message) {
        checks++;
        if (!ok) throw new AssertionError(message);
    }
    private interface Operation { void run() throws Exception; }
    private static void rejects(Operation operation, String message) throws Exception {
        try { operation.run(); } catch (IOException expected) { checks++; return; }
        throw new AssertionError("Accepted malformed bank: " + message);
    }
    private static void rejectsArgument(Operation operation, String message) throws Exception {
        try { operation.run(); } catch (IllegalArgumentException expected) { checks++; return; }
        throw new AssertionError("Accepted bad argument: " + message);
    }
    private static void u32(byte[] out, int at, long value) {
        for (int i = 0; i < 4; i++) out[at + i] = (byte) (value >>> (8 * i));
    }
    private static byte[] sequence(int hz, int pan, int noteOff, int end) {
        return new byte[] {0, (byte) 0xfe, 0, 0, 0, (byte) hz, (byte) (hz >>> 8),
                127, (byte) pan, (byte) noteOff, (byte) 0x80,
                (byte) (end - noteOff), (byte) 0xff};
    }
    private static byte[] constantSample(int value, int encodedBytes) {
        byte[] sample = new byte[encodedBytes];
        sample[0] = (byte) value;
        sample[1] = (byte) (value >>> 8);
        return sample; // step index zero, zero nibbles: predictor stays constant.
    }
    private static byte[] bank(byte[] seq, int loopOffset, int loopTick, int endTick,
                               byte[] sample, int count) {
        int base = (16 + count * 96 + 511) & ~511;
        int table = (seq.length + 3) & ~3;
        int samples = table + 8;
        int length = samples + sample.length;
        int stride = (length + 511) & ~511;
        byte[] data = new byte[base + count * stride];
        byte[] magic = {'B', 'D', 'M', '2'};
        System.arraycopy(magic, 0, data, 0, 4);
        u32(data, 4, count); u32(data, 8, 96); u32(data, 12, 16);
        for (int i = 0; i < count; i++) {
            int e = 16 + i * 96, pos = base + i * stride;
            u32(data, e, pos); u32(data, e + 4, length);
            u32(data, e + 8, table); u32(data, e + 12, samples);
            u32(data, e + 16, sample.length); u32(data, e + 20, loopOffset);
            u32(data, e + 24, seq.length); data[e + 28] = 1;
            u32(data, e + 32, loopTick); u32(data, e + 36, endTick);
            byte[] name = ("Fixture " + i).getBytes(StandardCharsets.UTF_8);
            byte[] artist = "Independent test".getBytes(StandardCharsets.UTF_8);
            System.arraycopy(name, 0, data, e + 40, name.length);
            System.arraycopy(artist, 0, data, e + 72, artist.length);
            System.arraycopy(seq, 0, data, pos, seq.length);
            u32(data, pos + table, 0); u32(data, pos + table + 4, sample.length);
            System.arraycopy(sample, 0, data, pos + samples, sample.length);
        }
        return data;
    }
    private static byte[] fixture() {
        return bank(sequence(44100, 0, 1, 2), 2, 0, 2, constantSample(1000, 1028), 1);
    }
    private static SequencedMusic.Catalog catalog(byte[] data) throws IOException {
        return SequencedMusic.readCatalog(new ByteArrayInputStream(data));
    }
    private static SequencedMusic.Song song(byte[] data) throws IOException {
        return SequencedMusic.readSong(new ByteArrayInputStream(data), catalog(data), 0);
    }
    private static void catalogAndLoad() throws Exception {
        byte[] data = bank(sequence(44100, 0, 1, 2), 2, 0, 2,
                constantSample(1000, 12), 128);
        ByteArrayInputStream input = new ByteArrayInputStream(data);
        SequencedMusic.Catalog catalog = SequencedMusic.readCatalog(input);
        check(catalog.count() == 128, "catalog includes appended slot 127");
        check(catalog.name(127).equals("Fixture 127"), "last directory name");
        check(catalog.artist(127).equals("Independent test"), "artist metadata");
        check(data.length - input.available() <= 12304, "catalog reads at most 12,304 bytes");
        SequencedMusic.Song selected = SequencedMusic.readSong(new ByteArrayInputStream(data), catalog, 127);
        check(selected.index() == 127 && selected.durationTicks() == 2 && selected.loopTick() == 0,
                "selected song retains exact tick metadata");
        byte[] changed = data.clone(); changed[16 + 40] = 'X';
        rejects(() -> SequencedMusic.readSong(new ByteArrayInputStream(changed), catalog, 127),
                "catalog from another bank");
        rejectsArgument(() -> catalog.name(128), "out-of-range metadata");
        rejectsArgument(() -> SequencedMusic.readSong(new ByteArrayInputStream(data), catalog, -1),
                "negative song selection");
        // Short reads and a zero bulk-read must still make bounded forward progress.
        InputStream partial = new ByteArrayInputStream(fixture()) {
            private boolean zero = true;
            @Override public synchronized int read(byte[] b, int off, int len) {
                if (zero) { zero = false; return 0; }
                return super.read(b, off, Math.min(3, len));
            }
            @Override public synchronized long skip(long n) { return 0; }
        };
        SequencedMusic.Song shortReads = SequencedMusic.readSong(partial, catalog(fixture()), 0);
        check(shortReads.durationTicks() == 2, "partial reads and no-skip streams");
    }
    private static void decodePitchPanAndGain() throws Exception {
        // Header predictor 1000, index 0; nibbles 1,7,9,8,2,0,0,8 decode to
        // 1001,1012,1006,1005,1012,1013,1014,1013 (no extra header sample).
        byte[] ima = {(byte) 0xe8, 3, 0, 0, 0x71, (byte) 0x89, 0x02, (byte) 0x80};
        byte[] data = bank(sequence(44100, 0, 10, 20), 2, 0, 20, ima, 1);
        SequencedMusic.Player player = SequencedMusic.newPlayer(song(data), 44100);
        short[] pcm = new short[20]; player.render(pcm, 10, 100);
        int[] expected = {250, 253, 251, 251, 253, 253, 253, 253, 0, 0};
        for (int i = 0; i < expected.length; i++) {
            check(pcm[2 * i] == expected[i], "IMA nibble/header/one-shot frame " + i);
            check(pcm[2 * i + 1] == 0, "hard-left pan");
        }
        data = bank(sequence(22050, 127, 10, 20), 2, 0, 20, ima, 1);
        player = SequencedMusic.newPlayer(song(data), 44100);
        player.render(pcm, 10, 100);
        check(pcm[0] == 0 && pcm[1] == 250 && pcm[3] == 251 && pcm[5] == 253,
                "half-rate pitch linearly interpolates in right channel");
        player = SequencedMusic.newPlayer(song(fixture()), 44100);
        player.render(pcm, 2, 100); check(pcm[0] == 250, "fixed quarter-gain headroom");
        player.render(pcm, 2, 50); check(pcm[0] == 125, "master changes existing voices immediately");
        player.render(pcm, 2, 0); check(pcm[0] == 0 && pcm[1] == 0, "zero master mutes");
    }
    private static void timingOffAndLoop() throws Exception {
        SequencedMusic.Player player = SequencedMusic.newPlayer(song(fixture()), 44100);
        short[] pcm = new short[200]; player.render(pcm, 100, 100);
        check(pcm[86] == 250 && pcm[88] == 0, "tick-1 note-off is at frame 44");
        check(pcm[172] == 0 && pcm[174] == 250, "tick-2 loop restarts at frame 87");
        check(player.loopsCompleted() == 1 && player.framesRendered() == 100, "render counters");
        for (int[] rate : new int[][] {{8000, 8, 16}, {48000, 47, 94}, {192000, 188, 376}}) {
            player = SequencedMusic.newPlayer(song(fixture()), rate[0]);
            pcm = new short[(rate[2] + 1) * 2]; player.render(pcm, rate[2] + 1, 100);
            check(pcm[(rate[1] - 1) * 2] == 250 && pcm[rate[1] * 2] == 0,
                    "exact note-off at output rate " + rate[0]);
            check(pcm[(rate[2] - 1) * 2] == 0 && pcm[rate[2] * 2] == 250
                    && player.loopsCompleted() == 1, "exact loop at output rate " + rate[0]);
        }

        // 4 extended deltas (4*254) plus 7 ticks = 1023; never 1023 video frames.
        byte[] seq = {0, (byte) 0xfe, (byte) 255, (byte) 255, (byte) 255, (byte) 255, 7,
                0, 0, 0x44, (byte) 0xac, 127, 0, 1, (byte) 0x80, 1, (byte) 0xff};
        player = SequencedMusic.newPlayer(song(bank(seq, 2, 0, 1025, constantSample(1000, 1028), 1)), 44100);
        pcm = new short[44113 * 2]; player.render(pcm, 44113, 100);
        check(pcm[44110 * 2] == 0 && pcm[44111 * 2] == 250,
                "exact rational timer schedules tick 1023 at frame 44111");

        byte[] intro = {0, 0, 0, 0x44, (byte) 0xac, 127, 0, 1, (byte) 0x80,
                1, (byte) 0xfe, 1, 0, 0, 0x44, (byte) 0xac, 127, 0,
                1, (byte) 0x80, 1, (byte) 0xff};
        player = SequencedMusic.newPlayer(song(bank(intro, 11, 2, 5, constantSample(1000, 1028), 1)), 44100);
        pcm = new short[350 * 2]; player.render(pcm, 350, 100);
        check(player.loopsCompleted() == 2, "loop repeats body without intro duration");
        check(pcm[216 * 2] == 0 && pcm[259 * 2] == 250, "loop offset preserves first body delta");

        byte[] shortLoop = {0, (byte) 0xfe, 0, 0, 0, 0x44, (byte) 0xac, 127, 0, 1, (byte) 0xff};
        player = SequencedMusic.newPlayer(song(bank(shortLoop, 2, 0, 1, constantSample(1000, 12), 1)), 44100);
        short[] block = new short[2048];
        int left = 441000;
        while (left > 0) { int n = Math.min(left, 1024); player.render(block, n, 0); left -= n; }
        check(player.loopsCompleted() == 10227 && player.framesRendered() == 441000,
                "ten seconds of muted playback keeps exact sequence clock");
    }
    private static short[] render(SequencedMusic.Song song, int frames, int blockSize) {
        SequencedMusic.Player player = SequencedMusic.newPlayer(song, 44100);
        short[] result = new short[frames * 2], block = new short[Math.min(blockSize, frames) * 2];
        for (int p = 0; p < frames;) {
            int n = Math.min(blockSize, frames - p); player.render(block, n, 73);
            System.arraycopy(block, 0, result, p * 2, n * 2); p += n;
        }
        return result;
    }
    private static void blocksAndBounds() throws Exception {
        SequencedMusic.Song song = song(fixture());
        short[] expected = render(song, 100003, 100003);
        for (int size : new int[] {1, 7, 31, 1024, 4093})
            check(Arrays.equals(expected, render(song, 100003, size)), "block-size invariant: " + size);
        SequencedMusic.Player player = SequencedMusic.newPlayer(song, 44100);
        rejectsArgument(() -> player.render(new short[3], 2, 100), "stereo output bounds");
        rejectsArgument(() -> player.render(new short[2], -1, 100), "negative frames");
        rejectsArgument(() -> player.render(new short[2], 1, 101), "volume above 100");
        rejectsArgument(() -> player.render(new short[2], 1, -1), "negative volume");
        rejectsArgument(() -> SequencedMusic.newPlayer(song, 0), "zero output sample rate");
        short[] silent = {5, 6}; player.render(silent, 0, 100);
        check(silent[0] == 5 && player.framesRendered() == 0, "zero-frame render changes nothing");
    }
    private static void malformedBanks() throws Exception {
        int[][] fields = {{4, 0}, {4, 129}, {8, 95}, {12, 0}, {16, 0},
                {16, -512}, {20, 0}, {20, 0x4a001}, {24, 0}, {28, 0},
                {32, 0x4a000}, {36, 1}, {40, 0}, {40, 0x4a000}, {44, 0}, {44, 33},
                {48, 1}, {52, 0}, {52, 3}};
        for (int[] field : fields) {
            byte[] bad = fixture(); u32(bad, field[0], field[1]);
            rejects(() -> song(bad), "directory field " + field[0] + "=" + field[1]);
        }
        byte[] magic = fixture(); magic[3] = '1'; rejects(() -> song(magic), "BDM1 header");
        byte[] shortDirectory = Arrays.copyOf(fixture(), 100);
        rejects(() -> catalog(shortDirectory), "truncated directory");
        byte[] shortPayload = Arrays.copyOf(fixture(), 550);
        rejects(() -> song(shortPayload), "truncated selected payload");
        int[][] payload = {{512 + 3, 10}, {512 + 3, 0x90}, {512 + 4, 1},
                {512 + 5, 0}, {512 + 7, 128}, {512 + 8, 128},
                {512 + 1, 0xff}, {512 + 12, 0xfe}};
        for (int[] edit : payload) {
            byte[] bad = fixture(); bad[edit[0]] = (byte) edit[1];
            if (edit[0] == 517) bad[518] = 0;
            rejects(() -> song(bad), "invalid sequence byte at " + edit[0]);
        }
        byte[] unterminated = fixture(); Arrays.fill(unterminated, 512, 525, (byte) 255);
        rejects(() -> song(unterminated), "unterminated extended delta");
        byte[] zeroLoop = fixture(); zeroLoop[521] = 0; zeroLoop[523] = 0;
        u32(zeroLoop, 52, 0); rejects(() -> song(zeroLoop), "zero-duration loop");
        byte[] size = fixture(); u32(size, 532, 0x7fffffffL);
        rejects(() -> song(size), "sample points beyond block");
        byte[] index = fixture(); index[538] = 89;
        rejects(() -> song(index), "invalid IMA step index");
        byte[] reserved = fixture(); reserved[539] = 1;
        rejects(() -> song(reserved), "unsupported IMA header bits");
        byte[] unaligned = fixture(); u32(unaligned, 532, 7);
        rejects(() -> song(unaligned), "non-word-aligned IMA length");
        byte[] aliases = fixture();
        System.arraycopy(aliases, 536, aliases, 544, 1028);
        u32(aliases, 20, 1060); u32(aliases, 28, 32); u32(aliases, 44, 2);
        u32(aliases, 536, 0); u32(aliases, 540, 1028);
        rejects(() -> song(aliases), "aliased instrument table could multiply decoded allocation");
        byte[] overlapping = bank(sequence(44100, 0, 1, 2), 2, 0, 2,
                constantSample(1000, 12), 2);
        u32(overlapping, 112, 512);
        rejects(() -> catalog(overlapping), "overlapping catalog blocks");
        ByteArrayOutputStream flood = new ByteArrayOutputStream(); flood.write(0); flood.write(0xfe);
        for (int i = 0; i < 1024; i++) { flood.write(0); flood.write(0x80); }
        flood.write(1); flood.write(0xff);
        byte[] tooMany = bank(flood.toByteArray(), 2, 0, 1, constantSample(1000, 12), 1);
        rejects(() -> song(tooMany), "bounded simultaneous zero-delta work");
    }
    private static void voicesAndSaturation() throws Exception {
        ByteArrayOutputStream seq = new ByteArrayOutputStream(); seq.write(0); seq.write(0xfe);
        for (int voice = 0; voice < 10; voice++) {
            seq.write(0); seq.write(voice | 0x40); seq.write(0);
            seq.write(0x44); seq.write(0xac); seq.write(127); seq.write(0);
        }
        seq.write(1); seq.write(0xff);
        for (int value : new int[] {32760, -32768}) {
            SequencedMusic.Player player = SequencedMusic.newPlayer(song(bank(seq.toByteArray(), 2, 0, 1,
                    constantSample(value, 12), 1)), 44100);
            short[] pcm = new short[2]; player.render(pcm, 1, 100);
            check(pcm[0] == (value > 0 ? 32767 : -32768), "ten voices saturate without integer wrap");
        }
    }
    private static void generatedBank(Path path) throws Exception {
        SequencedMusic.Catalog catalog;
        try (InputStream input = Files.newInputStream(path)) { catalog = SequencedMusic.readCatalog(input); }
        int audible = 0, shortest = 0; long shortestTicks = Long.MAX_VALUE;
        short[] block = new short[2048];
        for (int i = 0; i < catalog.count(); i++) {
            SequencedMusic.Song song;
            try (InputStream input = Files.newInputStream(path)) { song = SequencedMusic.readSong(input, catalog, i); }
            if (song.durationTicks() < shortestTicks) { shortestTicks = song.durationTicks(); shortest = i; }
            SequencedMusic.Player player = SequencedMusic.newPlayer(song, 44100);
            boolean heard = false;
            for (int frames = 0; frames < 44100 * 12 && !heard; frames += 1024) {
                player.render(block, 1024, 100);
                for (short sample : block) if (sample != 0) { heard = true; break; }
            }
            check(heard, path + " silent first 12 seconds at " + i + " " + catalog.name(i));
            if (catalog.name(i).equals("YOU'RE A WINNER V9")) {
                check(i == catalog.count() - 1, "Winner is the final public track");
                check(catalog.artist(i).equals("DIPPINN CORPORATIONS"), "Winner artist");
                check(song.durationTicks() == 390534, "Winner duration");
                SequencedMusic.Player full = SequencedMusic.newPlayer(song, 11025);
                long budget = (song.durationTicks() * 11025L * 32768L + 33513981L) / 33513982L + 1024;
                long[] levels = new long[96];
                for (long f = 0; f < budget; f += 1024) {
                    full.render(block, 1024, 100);
                    int page = (int) (f / (4 * 11025));
                    for (short sample : block) levels[page] += Math.abs((int) sample);
                }
                check(full.loopsCompleted() == 1, "Winner reaches the loop point");
                for (int page = 0; page < levels.length; page++)
                    check(levels[page] > 0, "silent Winner section " + page);
                byte[] damaged = Files.readAllBytes(path);
                final int selected = i;
                damaged[damaged.length - 40960 + 2] = 89;
                rejects(() -> SequencedMusic.readSong(new ByteArrayInputStream(damaged), catalog, selected),
                        "last Winner page has a damaged predictor");
                rejects(() -> SequencedMusic.readSong(new ByteArrayInputStream(damaged, 0,
                        damaged.length - 40960), catalog, selected), "missing final Winner page");
            }
            audible++;
        }
        SequencedMusic.Song song;
        try (InputStream input = Files.newInputStream(path)) { song = SequencedMusic.readSong(input, catalog, shortest); }
        SequencedMusic.Player loop = SequencedMusic.newPlayer(song, 44100);
        long budget = (song.durationTicks() * 44100L * 32768L + 33513981L) / 33513982L + 1024;
        for (long frames = 0; frames < budget; frames += 1024) loop.render(block, 1024, 100);
        check(loop.loopsCompleted() > 0, "real generated sequence crosses its end marker");
        check(Arrays.equals(render(song, 44100, 44100), render(song, 44100, 997)),
                "generated sequence is independent of callback block size");
        System.out.println("BDM2 generated bank PASS: " + path + "; audible=" + audible
                + "/" + catalog.count() + "; loop track=" + shortest + "; loops=" + loop.loopsCompleted());
    }
    private static void noRenderAllocations() throws Exception {
        java.lang.management.ThreadMXBean ordinary = java.lang.management.ManagementFactory.getThreadMXBean();
        if (!(ordinary instanceof com.sun.management.ThreadMXBean)) return;
        com.sun.management.ThreadMXBean bean = (com.sun.management.ThreadMXBean) ordinary;
        if (!bean.isThreadAllocatedMemorySupported()) return;
        bean.setThreadAllocatedMemoryEnabled(true);
        SequencedMusic.Player player = SequencedMusic.newPlayer(song(fixture()), 44100);
        short[] pcm = new short[2048];
        for (int i = 0; i < 1000; i++) player.render(pcm, 1024, 70);
        long thread = Thread.currentThread().getId(), before = bean.getThreadAllocatedBytes(thread);
        for (int i = 0; i < 250; i++) player.render(pcm, 1024, 70);
        long allocated = bean.getThreadAllocatedBytes(thread) - before;
        check(allocated == 0, "render allocated " + allocated + " bytes after warmup");
        System.out.println("BDM2 render allocation PASS: 256000 frames, zero allocated bytes");
    }
    public static void main(String[] args) throws Exception {
        catalogAndLoad(); decodePitchPanAndGain(); timingOffAndLoop(); blocksAndBounds();
        malformedBanks(); voicesAndSaturation(); noRenderAllocations();
        for (String arg : args) generatedBank(Path.of(arg));
        System.out.println("Android sequenced music PASS (" + checks + " checks)");
    }
}
