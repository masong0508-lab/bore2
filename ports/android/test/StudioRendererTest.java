package com.bore2.game;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;

/** Standalone BDM2 fixtures plus optional full-bank, 48 kHz studio playback tests. */
public final class StudioRendererTest {
    private static final int RATE = 48000;
    private static int checks;
    private static void check(boolean ok, String message) {
        checks++;
        if (!ok) throw new AssertionError(message);
    }

    // A single finite DS IMA instrument and a 200-tick loop. A second event can
    // retrigger on the other side of the stereo field after exactly one tick.
    private static SequencedMusic.Song fixture(int hz, int pattern, int bytes,
                                               boolean retrigger) throws IOException {
        int base = 512, table = 24, samples = table + 8;
        ByteBuffer b = ByteBuffer.allocate(base + samples + bytes).order(ByteOrder.LITTLE_ENDIAN);
        b.putInt(0x324d4442).putInt(1).putInt(96).putInt(16);
        b.putInt(base).putInt(samples + bytes).putInt(table).putInt(samples).putInt(bytes);
        b.putInt(2).putInt(retrigger ? 20 : 13).putInt(1).putInt(0).putInt(200).put((byte) 'X');
        b.position(base);
        b.put((byte) 0).put((byte) 0xfe);
        b.put(new byte[]{0, 0, 0, (byte) hz, (byte) (hz >> 8), 127, 0});
        if (retrigger) b.put(new byte[]{1, 0, 0, (byte) hz, (byte) (hz >> 8), 127, 127});
        b.put(new byte[]{(byte) (retrigger ? 1 : 199), (byte) 0x80,
                (byte) (retrigger ? 198 : 1), (byte) 0xff});
        b.position(base + table);
        b.putInt(0).putInt(bytes);
        // Zero nibbles hold a constant predictor at index zero. At the highest
        // IMA index the repeating 7/F pattern generates a strong HF test signal.
        b.putShort((short) (pattern == 0 ? 20480 : 0)).putShort((short) (pattern == 0 ? 0 : 88));
        while (b.hasRemaining()) b.putShort((short) pattern);
        SequencedMusic.Catalog catalog = SequencedMusic.readCatalog(new ByteArrayInputStream(b.array()));
        return SequencedMusic.readSong(new ByteArrayInputStream(b.array()), catalog, 0);
    }
    private static short[] render(SequencedMusic.Player player, int frames, int block, int volume) {
        short[] out = new short[frames * 2], temp = new short[block * 2];
        for (int at = 0; at < frames; at += block) {
            int n = Math.min(frames - at, block);
            player.render(temp, n, volume);
            System.arraycopy(temp, 0, out, 2 * at, 2 * n);
        }
        return out;
    }
    private static double tone(short[] data, int hz) {
        double a = 0, b = 0;
        for (int i = 1024; i < 5120; i++) {
            double phase = i * 2 * Math.PI * hz / RATE;
            a += data[2 * i] * Math.cos(phase);
            b += data[2 * i] * Math.sin(phase);
        }
        return Math.hypot(a, b) / 2048;
    }
    private static void filter() throws IOException {
        // 6 kHz sampled at 24 kHz. Its first interpolation image is at 18 kHz.
        SequencedMusic.Song low = fixture(24000, 0xff77, 8196, false);
        short[] raw = render(SequencedMusic.newPlayer(low, RATE), 5120, 512, 100);
        short[] smooth = render(SequencedMusic.newStudioPlayer(low, RATE), 5120, 127, 100);
        check(tone(smooth, 6000) > .98 * tone(raw, 6000), "lost passband");
        double image = tone(smooth, 18000) / tone(raw, 18000);
        check(image < .03, "weak interpolation image rejection " + image);
        // A 32 kHz input component sampled at 64 kHz would fold onto 16 kHz.
        SequencedMusic.Song high = fixture(64000, 0xf7f7, 8196, false);
        raw = render(SequencedMusic.newPlayer(high, RATE), 5120, 512, 100);
        smooth = render(SequencedMusic.newStudioPlayer(high, RATE), 5120, 313, 100);
        double fold = tone(smooth, 16000) / tone(raw, 16000);
        check(tone(raw, 16000) > 1000 && fold < .03, "weak downsampling rejection " + fold);
        System.out.printf(java.util.Locale.ROOT, "Test tones vs linear: 18 kHz image %.1f dB, 16 kHz alias %.1f dB%n",
                20 * Math.log10(image), 20 * Math.log10(fold));
    }
    private static void transitions() throws IOException {
        SequencedMusic.Song song = fixture(RATE, 0, 1028, true);
        short[] pcm = render(SequencedMusic.newStudioPlayer(song, RATE), 200, 11, 100);
        check(pcm[46 * 2] == 5120 && pcm[46 * 2 + 1] == 0, "left level before retrigger");
        check(pcm[47 * 2] < 5120 && pcm[47 * 2 + 1] > 0, "pan transition starts at tick 1");
        check(pcm[93 * 2] == 0 && pcm[93 * 2 + 1] == 5120, "right level after retrigger");
        check(pcm[94 * 2 + 1] < 5120 && pcm[94 * 2 + 1] > 0, "release starts at tick 2");
        check(pcm[117 * 2 + 1] == 0, "note-off fade terminates");
        int jump = 0;
        for (int i = 2; i < pcm.length; i++) jump = Math.max(jump, Math.abs(pcm[i] - pcm[i - 2]));
        check(jump < 350, "unexpected stereo step " + jump);
        song = fixture(RATE, 0, 20, false);
        pcm = render(SequencedMusic.newStudioPlayer(song, RATE), 100, 7, 50);
        check(pcm[62] == 2560 && pcm[64] > 0 && pcm[110] == 0, "finite instrument release");
    }
    private static void transport() throws IOException {
        SequencedMusic.Song song = fixture(59281, 0xff77, 8196, false);
        for (int rate : new int[]{8000, 44100, RATE, 192000}) {
            int n = rate * 2;
            SequencedMusic.Player studio = SequencedMusic.newStudioPlayer(song, rate);
            short[] all = render(studio, n, n, 73);
            check(studio.framesRendered() == n && studio.loopsCompleted() == 10, "rational clock " + rate);
            check(Arrays.equals(all, render(SequencedMusic.newStudioPlayer(song, rate), n, 23, 73)),
                    "callback boundary changed output " + rate);
            SequencedMusic.Player player = SequencedMusic.newStudioPlayer(song, rate);
            short[] silence = render(player, n - 131, 997, 0);
            check(Arrays.equals(silence, new short[silence.length]), "zero volume " + rate);
            check(Arrays.equals(Arrays.copyOfRange(all, silence.length, all.length), render(player, 131, 1, 73)),
                    "mute lost phase " + rate);
        }
        SequencedMusic.Player raw = SequencedMusic.newPlayer(song, RATE);
        SequencedMusic.Player toggle = SequencedMusic.newStudioPlayer(song, RATE);
        render(raw, 333, 31, 100); render(toggle, 333, 23, 100);
        toggle.setStudio(false);
        check(Arrays.equals(render(raw, 211, 91, 100), render(toggle, 211, 79, 100)), "classic lost note phase");
        toggle.setStudio(true);
        SequencedMusic.Player reference = SequencedMusic.newStudioPlayer(song, RATE);
        render(reference, 568, 19, 100); render(toggle, 24, 7, 100);
        check(Arrays.equals(render(reference, 16000, 512, 100), render(toggle, 16000, 53, 100)),
                "studio switch changed playback position");
    }
    private static void bank(Path path) throws IOException {
        SequencedMusic.Catalog c;
        try (InputStream in = Files.newInputStream(path)) { c = SequencedMusic.readCatalog(in); }
        short[] pcm = new short[2048];
        long frames = 0;
        for (int id = 0; id < c.count(); id++) {
            SequencedMusic.Song s;
            try (InputStream in = Files.newInputStream(path)) { s = SequencedMusic.readSong(in, c, id); }
            SequencedMusic.Player p = SequencedMusic.newStudioPlayer(s, RATE);
            boolean winner = "YOU'RE A WINNER V9".equals(c.name(id));
            long length = (s.durationTicks() * RATE * 32768L + 33513981L) / 33513982L;
            long stop = winner ? length : Math.min(length, RATE * 12);
            long[] energy = new long[winner ? 96 : 1];
            while (p.framesRendered() < stop) {
                int section = winner ? (int) (p.framesRendered() / (4 * RATE)) : 0;
                int n = (int) Math.min(1024, stop - p.framesRendered());
                if (winner) n = (int) Math.min(n, (section + 1) * 4L * RATE - p.framesRendered());
                p.render(pcm, n, 100);
                frames += n;
                for (int i = 0; i < 2 * n; i++) energy[section] += Math.abs((int) pcm[i]);
                if (!winner && energy[0] > 0 && p.framesRendered() >= RATE) break;
            }
            // V9 has 95 complete four-second sections followed by a short
            // silent rest. Check it before crossing into the next repetition.
            for (int i = 0; i < (winner ? 95 : 1); i++) check(energy[i] > 0, "silent section at " + id);
            if (winner) {
                check(energy[95] == 0, "tail leaked into the closing rest");
                check(p.loopsCompleted() == 0, "early lead loop");
                p.render(pcm, 1, 100);
                check(p.loopsCompleted() == 1, "late lead loop");
                p.render(pcm, 1024, 100);
                check(!Arrays.equals(pcm, new short[2048]), "no sound after lead loop");
            }
        }
        System.out.println("Studio bank PASS: " + c.count() + " songs, " + frames + " frames at " + RATE + " Hz");
    }
    private static void allocations() throws IOException {
        java.lang.management.ThreadMXBean ordinary = java.lang.management.ManagementFactory.getThreadMXBean();
        if (!(ordinary instanceof com.sun.management.ThreadMXBean)) return;
        com.sun.management.ThreadMXBean bean = (com.sun.management.ThreadMXBean) ordinary;
        if (!bean.isThreadAllocatedMemorySupported()) return;
        bean.setThreadAllocatedMemoryEnabled(true);
        SequencedMusic.Player player = SequencedMusic.newStudioPlayer(fixture(65000, 0xff77, 8196, false), RATE);
        short[] pcm = new short[2048];
        for (int i = 0; i < 1000; i++) player.render(pcm, 1024, 100);
        long before = bean.getCurrentThreadAllocatedBytes();
        for (int i = 0; i < 250; i++) player.render(pcm, 1024, 100);
        long allocated = bean.getCurrentThreadAllocatedBytes() - before;
        check(allocated == 0, "studio allocated " + allocated + " bytes while rendering");
    }
    public static void main(String[] args) throws IOException {
        filter();
        transitions();
        transport();
        allocations();
        for (String arg : args) bank(Path.of(arg));
        System.out.println("Studio renderer PASS (" + checks + " checks)");
    }
}
