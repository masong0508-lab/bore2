package com.bore2.game;

import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/**
 * BDM2 note sequences and DS IMA instruments, with no Android dependencies.
 * Loaders leave streams open. Songs are immutable; one audio worker owns a Player.
 * Rendering only touches preallocated state and the caller's stereo PCM buffer.
 * Instruments are finite one-shots. The DS's six-second hardware watchdog is
 * unnecessary for these bounded arrays and does not truncate Android samples.
 */
public final class SequencedMusic {
    private static final int MAX_SONGS = 128;
    private static final int LEAD_COUNT = 96, LEAD_BYTES = 40960;
    private static final int LEAD_EXTRA = (LEAD_COUNT - 2) * LEAD_BYTES;
    private static final int ENTRY_BYTES = 96;
    private static final int MAX_BLOCK_BYTES = 0x4a000;
    private static final int MAX_BANK_BYTES = 12800 + MAX_SONGS * MAX_BLOCK_BYTES + LEAD_EXTRA;
    private static final long TIMER_NUMERATOR = 33513982L;
    private static final long TIMER_DENOMINATOR = 32768L;
    private static final int[] IMA_INDEX = {-1, -1, -1, -1, 2, 4, 6, 8};
    private static final int[] IMA_STEP = {
        7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,
        73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,
        449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,
        2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,
        7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,
        24623,27086,29794,32767
    };
    private SequencedMusic() { }

    /** Reads at most 12,304 bytes, without loading any instrument payloads. */
    public static Catalog readCatalog(InputStream input) throws IOException {
        if (input == null) throw new IllegalArgumentException("Missing bank input");
        byte[] header = new byte[16]; readFully(input, header, 0, header.length);
        require(header[0] == 'B' && header[1] == 'D' && header[2] == 'M' && header[3] == '2',
                "Not a BDM2 music bank");
        long countValue = u32(header, 4);
        require(countValue >= 1 && countValue <= MAX_SONGS && u32(header, 8) == ENTRY_BYTES
                && u32(header, 12) == 16, "Invalid BDM2 directory header");
        int count = (int) countValue;
        byte[] directory = new byte[16 + count * ENTRY_BYTES];
        System.arraycopy(header, 0, directory, 0, 16);
        readFully(input, directory, 16, directory.length - 16);
        Entry[] entries = new Entry[count];
        int directoryEnd = align512(directory.length);
        for (int i = 0; i < count; i++) {
            int at = 16 + i * ENTRY_BYTES;
            long position = u32(directory, at), size = u32(directory, at + 4);
            long table = u32(directory, at + 8), samples = u32(directory, at + 12);
            long sampleBytes = u32(directory, at + 16), loopOffset = u32(directory, at + 20);
            long sequenceBytes = u32(directory, at + 24);
            int instruments = u16(directory, at + 28);
            long loopTick = u32(directory, at + 32), totalTicks = u32(directory, at + 36);
            int pages = directory[at + 31] & 255;
            require(pages == 0 || (pages == LEAD_COUNT && i == count - 1 && instruments == 26
                    && (size & 511) == 0 && sampleBytes >= LEAD_BYTES * 2 && loopTick == 0
                    && totalTicks == 390534), "Invalid BDM2 lead page directory");
            int additional = pages == 0 ? 0 : LEAD_EXTRA;
            require(position >= directoryEnd && (position & 511) == 0 && size > 0
                    && size <= MAX_BLOCK_BYTES && position + align512((int) size) + additional <= MAX_BANK_BYTES,
                    "Invalid BDM2 song block bounds");
            require(sequenceBytes > 0 && sequenceBytes <= table && (table & 3) == 0
                    && table <= samples && (samples & 3) == 0 && samples <= size
                    && sampleBytes <= size - samples && loopOffset < sequenceBytes
                    && instruments >= 1 && instruments <= 32 && instruments * 8L <= samples - table,
                    "Invalid BDM2 sequence or instrument table");
            require(totalTicks > loopTick, "BDM2 loop must advance time");
            for (int previous = 0; previous < i; previous++) {
                Entry e = entries[previous];
                require(position + align512((int) size) + additional <= e.position
                        || e.position + align512(e.size) <= position, "Overlapping BDM2 song blocks");
            }
            String name = text(directory, at + 40, 32), artist = text(directory, at + 72, 24);
            require(!name.isEmpty(), "Missing BDM2 song name");
            entries[i] = new Entry((int) position, (int) size, (int) table, (int) samples,
                    (int) sampleBytes, (int) loopOffset, (int) sequenceBytes,
                    instruments, loopTick, totalTicks, name, artist, pages != 0);
        }
        return new Catalog(directory, entries);
    }

    /** Reads a fresh full-bank stream, and decodes only the selected bounded song. */
    public static Song readSong(InputStream input, Catalog catalog, int index) throws IOException {
        if (input == null || catalog == null) throw new IllegalArgumentException("Missing bank or catalog");
        Entry entry = catalog.entry(index);
        byte[] directory = new byte[catalog.directory.length];
        readFully(input, directory, 0, directory.length);
        require(Arrays.equals(directory, catalog.directory), "Catalog and bank differ");
        skipFully(input, entry.position - directory.length);
        byte[] block = new byte[entry.size]; readFully(input, block, 0, block.length);
        int[] offsets = new int[entry.instruments], lengths = new int[entry.instruments];
        short[][] decoded = new short[entry.instruments][];
        for (int i = 0; i < entry.instruments; i++) {
            long offset = u32(block, entry.table + i * 8), size = u32(block, entry.table + i * 8 + 4);
            require(offset <= entry.sampleBytes && size <= entry.sampleBytes - offset
                    && (offset & 3) == 0 && (size & 3) == 0 && (size == 0 || size >= 8),
                    "Invalid BDM2 instrument bounds");
            if (entry.paged && i >= 24)
                require(size == LEAD_BYTES && offset == entry.sampleBytes - (26 - i) * LEAD_BYTES,
                        "Bad lead instrument bounds");
            offsets[i] = (int) offset; lengths[i] = (int) size;
            if (size == 0) continue;
            // Producer samples never overlap. This also bounds the total decoded
            // memory by the selected block, even for a hostile instrument table.
            for (int j = 0; j < i; j++) if (lengths[j] > 0)
                require(offset + size <= offsets[j] || offsets[j] + lengths[j] <= offset,
                        "Overlapping BDM2 instrument samples");
            decoded[i] = decodeIma(block, entry.samples + (int) offset, (int) size);
        }
        byte[] sequence = Arrays.copyOf(block, entry.sequenceBytes);
        validateSequence(sequence, entry, decoded);
        // Keep the paged lead compressed. Decoding 96 full pages up front
        // would cost ~16 MiB per song. Each Player reuses two small buffers.
        byte[] lead = null;
        if (entry.paged) {
            lead = new byte[LEAD_EXTRA];
            readFully(input, lead, 0, lead.length);
            for (int at = 0; at < lead.length; at += LEAD_BYTES)
                require(u16(lead, at + 2) <= 88, "Invalid lead IMA predictor");
        }
        return new Song(index, entry, sequence, decoded, lead);
    }

    public static Player newPlayer(Song song, int sampleRate) {
        if (song == null || sampleRate < 8000 || sampleRate > 192000)
            throw new IllegalArgumentException("Expected a song and sample rate 8000..192000");
        return new Player(song, sampleRate);
    }

    /** Keep the score and clock with band-limited sample playback and studio instrument levels. */
    public static Player newStudioPlayer(Song song, int sampleRate) {
        Player player = newPlayer(song, sampleRate);
        player.setStudio(true);
        return player;
    }

    public static final class Catalog {
        private final byte[] directory;
        private final Entry[] entries;
        private Catalog(byte[] directory, Entry[] entries) { this.directory = directory; this.entries = entries; }
        public int count() { return entries.length; }
        public String name(int index) { return entry(index).name; }
        public String artist(int index) { return entry(index).artist; }
        private Entry entry(int index) {
            if (index < 0 || index >= entries.length) throw new IllegalArgumentException("Song index out of range");
            return entries[index];
        }
    }

    public static final class Song {
        private final int index;
        private final Entry entry;
        private final byte[] sequence;
        private final short[][] samples;
        private final byte[] lead;
        private Song(int index, Entry entry, byte[] sequence, short[][] samples, byte[] lead) {
            this.lead = lead;
            this.index = index; this.entry = entry; this.sequence = sequence; this.samples = samples;
        }
        public int index() { return index; }
        public long durationTicks() { return entry.totalTicks; }
        public long loopTick() { return entry.loopTick; }
    }

    // Instrument slots match the native score_mix_trim() tables. Applying them
    // to studio voices only keeps Classic and live mode changes independent.
    private static final int[][] BALANCE = {
        {131, 133, 126, 130, 127, 120, 137, 132, 125, 124, 129, 132, 128, 130, 122}, // 3
        {128, 143, 126, 135, 143, 126, 123, 133, 135, 116, 134, 129, 131, 132, 139, 130, 124}, // 19
        {131, 140, 141, 126, 134, 115, 129, 126, 137, 141, 129, 138, 139, 137, 122}, // 31
        {130, 136, 132, 134, 129, 128, 124, 131, 124, 128, 124, 122, 122, 128, 129, 127, 128, 128, 128, 138, 134, 125, 123, 135, 115, 134, 126, 124, 136}, // 32
        {130, 131, 134, 129, 123, 125, 124, 125, 121, 122, 125, 124, 131, 134, 133, 132, 135, 135, 136, 132}, // 35
        {128, 128, 125, 128, 128, 124, 125, 128, 136, 132, 129, 128, 128, 134, 125}, // 47
        {128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 135, 135}, // 127
    };

    private static int[] instrumentBalance(Song song) {
        switch (song.entry.paged ? 127 : song.index) {
            case 3: return BALANCE[0];
            case 19: return BALANCE[1];
            case 31: return BALANCE[2];
            case 32: return BALANCE[3];
            case 35: return BALANCE[4];
            case 47: return BALANCE[5];
            case 127: return BALANCE[6];
            default: return null;
        }
    }

    /** Always loops its validated sequence; discard it to stop or change songs. */
    public static final class Player {
        private final Song song;
        private final int sampleRate;
        private final long tickDenominator;
        private final short[][] voices = new short[10][];
        private final int[] positions = new int[10], fractions = new int[10];
        private final int[] wholeSteps = new int[10], fractionalSteps = new int[10];
        private final int[] balance;
        private final float[] trims = new float[10];
        private final int[] leftGains = new int[10], rightGains = new int[10];
        private int sequencePosition, leadPage;
        private final short[][] leadPcm;
        private Studio studio;
        private boolean useStudio;
        private long tick, tickRemainder, nextTick, framesRendered, loopsCompleted;

        private Player(Song song, int sampleRate) {
            this.song = song; this.sampleRate = sampleRate;
            balance = instrumentBalance(song);
            leadPcm = song.lead == null ? null : new short[2][(LEAD_BYTES - 4) * 2];
            tickDenominator = sampleRate * TIMER_DENOMINATOR;
            nextTick = delta();
        }

        /** Audio thread only, between blocks. Reuse the voices at their exact current phase. */
        public void setStudio(boolean enabled) {
            if (enabled == useStudio) return;
            if (enabled) {
                if (studio == null) studio = new Studio(sampleRate);
                studio.active = 0;
                Arrays.fill(studio.left, 0);
                Arrays.fill(studio.right, 0);
                for (int i = 0; i < voices.length; i++) if (voices[i] != null)
                    studio.change(i, wholeSteps[i] * sampleRate + fractionalSteps[i]);
            }
            useStudio = enabled;
        }

        /**
         * Fills dst[0..frames*2) with signed interleaved stereo. Classic uses linear
         * interpolation. Studio uses a windowed sinc and short voice transitions.
         * Fixed 1/4 mix headroom precedes the linear master 0..100 and saturation.
         * Muting still advances all voices and the exact rational sequence clock.
         */
        public void render(short[] destination, int frames, int volume) {
            if (destination == null || frames < 0 || frames > destination.length / 2
                    || volume < 0 || volume > 100) throw new IllegalArgumentException("Invalid PCM buffer, frames or volume");
            if (useStudio) {
                float scale = volume / (127f * 127f * 4f * 100f);
                for (int frame = 0; frame < frames; frame++) {
                    while (nextTick <= tick) event();
                    studio.mix(this, destination, frame * 2, scale);
                    advanceClock();
                }
                return;
            }
            for (int frame = 0, output = 0; frame < frames; frame++) {
                while (nextTick <= tick) event();
                long left = 0, right = 0;
                for (int voice = 0; voice < 10; voice++) {
                    short[] pcm = voices[voice];
                    if (pcm == null) continue;
                    int position = positions[voice];
                    if (position >= pcm.length) { voices[voice] = null; continue; }
                    if (volume != 0) {
                        int a = pcm[position], b = pcm[Math.min(position + 1, pcm.length - 1)];
                        int value = a + (int) ((long) (b - a) * fractions[voice] / sampleRate);
                        left += (long) value * leftGains[voice];
                        right += (long) value * rightGains[voice];
                    }
                    advanceVoice(voice, position);
                }
                destination[output++] = saturate(left * volume / (127L * 127L * 4L * 100L));
                destination[output++] = saturate(right * volume / (127L * 127L * 4L * 100L));
                advanceClock();
            }
        }

        private void advanceVoice(int voice, int position) {
            int fraction = fractions[voice] + fractionalSteps[voice];
            if (fraction >= sampleRate) { fraction -= sampleRate; position++; }
            fractions[voice] = fraction;
            positions[voice] = position + wholeSteps[voice];
        }

        private void advanceClock() {
            framesRendered++;
            tickRemainder += TIMER_NUMERATOR;
            if (tickRemainder >= tickDenominator) { tickRemainder -= tickDenominator; tick++; }
        }

        public long framesRendered() { return framesRendered; }
        public long loopsCompleted() { return loopsCompleted; }

        private void event() {
            byte[] sequence = song.sequence;
            int event = sequence[sequencePosition++] & 255;
            if (event == 0xff) {
                loopsCompleted++; sequencePosition = song.entry.loopOffset; leadPage = 0;
            } else if (event == 0xfe) {
                // The marker is retained for byte-exact loop offsets.
            } else if ((event & 0x80) != 0) {
                if (useStudio && voices[event & 15] != null) studio.change(event & 15, 0);
                voices[event & 15] = null;
            } else {
                int voice = event & 15, instrument = sequence[sequencePosition++] & 255;
                int hz = u16(sequence, sequencePosition); sequencePosition += 2;
                int volume = sequence[sequencePosition++] & 255, pan = sequence[sequencePosition++] & 255;
                voices[voice] = song.samples[instrument];
                if (song.lead != null && instrument >= 24) {
                    if (leadPage >= 2) {
                        short[] page = leadPcm[instrument - 24];
                        decodeInto(song.lead, (leadPage - 2) * LEAD_BYTES, page);
                        voices[voice] = page;
                    }
                    leadPage++;
                }
                positions[voice] = fractions[voice] = 0;
                wholeSteps[voice] = hz / sampleRate; fractionalSteps[voice] = hz % sampleRate;
                trims[voice] = balance != null && instrument < balance.length
                        ? balance[instrument] * (1f / 128f) : 1f;
                leftGains[voice] = volume * (127 - pan); rightGains[voice] = volume * pan;
                if (useStudio) studio.change(voice, hz);
            }
            nextTick += delta();
        }

        private long delta() {
            long value = 0; int part;
            while ((part = song.sequence[sequencePosition++] & 255) == 255) value += 254;
            return value + part;
        }
    }

    /** Shared Q14 polyphase filters. Only the coefficient index is quantized.
     * Playback positions retain their exact rational phase. */
    private static final class Kernel {
        static final int PHASES = 256, UNITY = 1 << 14, FULL = 16;
        private static final Kernel[] filters = new Kernel[FULL + 1];
        final int radius, taps;
        final short[] weights;

        // Construct only the possible rate bands, and only before playback.
        // At 48 kHz this needs six tables (16 to 24 taps), shared across songs.
        static synchronized Kernel[] prepare(int outputRate) {
            for (int i = band(outputRate, 65000); i <= FULL; i++)
                if (filters[i] == null) filters[i] = new Kernel(i);
            return filters;
        }
        static int band(int rate, int hz) {
            return hz <= rate ? FULL : Math.max(2, rate * FULL / hz);
        }
        Kernel(int band) {
            radius = (8 * FULL + band - 1) / band;
            taps = radius * 2;
            double cutoff = band == FULL ? 1 : .90 * band / FULL;
            weights = new short[(PHASES + 1) * taps];
            double[] row = new double[taps];
            for (int phase = 0; phase <= PHASES; phase++) {
                double total = 0;
                for (int j = 0; j < taps; j++) {
                    double x = Math.PI * (j + 1 - radius - phase / (double) PHASES);
                    double window = .42 + .5 * Math.cos(x / radius) + .08 * Math.cos(2 * x / radius);
                    row[j] = window * (x == 0 ? cutoff : Math.sin(cutoff * x) / x);
                    total += row[j];
                }
                // Force exactly unity DC gain at every fractional position.
                int start = phase * taps, remainder = UNITY;
                for (int j = 0; j < taps; j++) {
                    weights[start + j] = (short) Math.round(row[j] * UNITY / total);
                    remainder -= weights[start + j];
                }
                int center = start + radius - (phase < PHASES / 2 ? 1 : 0);
                weights[center] = (short) (weights[center] + remainder);
                int bound = 0;
                for (int j = 0; j < taps; j++) bound += Math.abs((int) weights[start + j]);
                if (bound >= 65536) throw new AssertionError("FIR accumulator overflow");
            }
        }
        float sample(short[] pcm, int position, int phase) {
            int first = position + 1 - radius, offset = phase * taps, sum = 0;
            if (first >= 0 && first + taps <= pcm.length) {
                for (int n = 0; n < taps; n++) sum += pcm[first + n] * weights[offset + n];
            } else {
                // Repeat the boundary sample. Never read into an adjacent note or lead page.
                for (int n = 0; n < taps; n++)
                    sum += pcm[Math.max(0, Math.min(first + n, pcm.length - 1))] * weights[offset + n];
            }
            return sum * (1f / UNITY);
        }
    }

    private static final class Studio {
        final int rate;
        final Kernel[] filters, voice = new Kernel[10];
        final float[] ramp;
        final int[] age = new int[10];
        final float[] left = new float[10], right = new float[10];
        final float[] fromLeft = new float[10], fromRight = new float[10];
        int active;

        Studio(int rate) {
            this.rate = rate;
            filters = Kernel.prepare(rate);
            // Half a millisecond. Start on the scheduled frame and retain the
            // outgoing stereo value even when a lead buffer is reused.
            ramp = new float[(rate + 1000) / 2000];
            for (int j = 0; j < ramp.length; j++)
                ramp[j] = (float) (.5 - .5 * Math.cos(Math.PI * (j + 1) / ramp.length));
        }
        void change(int i, int hz) {
            if (hz > 0) voice[i] = filters[Kernel.band(rate, hz)];
            fromLeft[i] = left[i]; fromRight[i] = right[i];
            age[i] = 0;
            active |= 1 << i;
        }
        void mix(Player player, short[] dst, int at, float scale) {
            float l = 0, r = 0;
            for (int mask = active; mask != 0; mask &= mask - 1) {
                int i = Integer.numberOfTrailingZeros(mask);
                short[] pcm = player.voices[i];
                int pos = player.positions[i];
                float a = 0, b = 0;
                if (pcm != null) {
                    if (pos < pcm.length) {
                        int phase = (player.fractions[i] * Kernel.PHASES + rate / 2) / rate;
                        float x = voice[i].sample(pcm, pos, phase) * player.trims[i];
                        a = x * player.leftGains[i]; b = x * player.rightGains[i];
                        player.advanceVoice(i, pos);
                    } else {
                        player.voices[i] = null;
                        change(i, 0);
                    }
                }
                if (age[i] < ramp.length) {
                    float t = ramp[age[i]++];
                    a = fromLeft[i] + (a - fromLeft[i]) * t;
                    b = fromRight[i] + (b - fromRight[i]) * t;
                    if (age[i] == ramp.length && player.voices[i] == null) active &= ~(1 << i);
                }
                left[i] = a; right[i] = b;
                l += a; r += b;
            }
            dst[at] = saturate(Math.round(l * scale));
            dst[at + 1] = saturate(Math.round(r * scale));
        }
    }

    private static final class Entry {
        final int position, size, table, samples, sampleBytes, loopOffset, sequenceBytes, instruments;
        final long loopTick, totalTicks;
        final String name, artist;
        final boolean paged;
        Entry(int position, int size, int table, int samples, int sampleBytes, int loopOffset,
              int sequenceBytes, int instruments, long loopTick, long totalTicks, String name, String artist, boolean paged) {
            this.paged = paged;
            this.position = position; this.size = size; this.table = table; this.samples = samples;
            this.sampleBytes = sampleBytes; this.loopOffset = loopOffset; this.sequenceBytes = sequenceBytes;
            this.instruments = instruments; this.loopTick = loopTick; this.totalTicks = totalTicks;
            this.name = name; this.artist = artist;
        }
    }

    private static void validateSequence(byte[] sequence, Entry entry, short[][] samples) throws IOException {
        int position = 0, markers = 0, sameTickEvents = 0, pages = 0;
        long tick = 0;
        boolean ended = false;
        while (position < sequence.length) {
            long delta = 0; int part;
            do {
                require(position < sequence.length, "Unterminated BDM2 delta");
                part = sequence[position++] & 255;
                delta += part == 255 ? 254 : part;
            } while (part == 255);
            tick += delta;
            sameTickEvents = delta == 0 ? sameTickEvents + 1 : 1;
            // Real banks peak below twenty simultaneous records. Bound adversarial
            // zero-delta bursts as well as rejecting loops that never advance time.
            require(sameTickEvents <= 1024 && tick <= entry.totalTicks, "Unbounded BDM2 event timing");
            require(position < sequence.length, "Missing BDM2 event");
            int event = sequence[position++] & 255;
            if (event == 0xfe) {
                require(++markers == 1 && position == entry.loopOffset && tick == entry.loopTick,
                        "Invalid BDM2 loop marker");
            } else if (event == 0xff) {
                require(markers == 1 && position == sequence.length && tick == entry.totalTicks
                        && tick > entry.loopTick, "Invalid BDM2 end marker");
                ended = true; break;
            } else if ((event & 0x80) != 0) {
                require(event >= 0x80 && event <= 0x89, "Invalid BDM2 note-off voice");
            } else {
                require((event & ~0x40) < 10 && position + 5 <= sequence.length, "Invalid BDM2 note");
                int instrument = sequence[position] & 255, hz = u16(sequence, position + 1);
                int volume = sequence[position + 3] & 255, pan = sequence[position + 4] & 255;
                require(instrument < samples.length && samples[instrument] != null
                        && hz >= 256 && hz <= 65000 && volume <= 127 && pan <= 127,
                        "Invalid BDM2 instrument, pitch, volume or pan");
                if (entry.paged && instrument >= 24) {
                    long expectedTick = (pages * 4L * TIMER_NUMERATOR + TIMER_DENOMINATOR / 2) / TIMER_DENOMINATOR;
                    require(markers == 1 && pages < LEAD_COUNT && tick == expectedTick
                            && instrument == 24 + (pages & 1) && (event & 15) == 8 + (pages & 1),
                            "Invalid lead page timing, order or voice");
                    pages++;
                }
                position += 5;
            }
        }
        require(!entry.paged || pages == LEAD_COUNT, "Incomplete lead performance");
        require(ended, "BDM2 sequence has no end marker");
    }

    private static short[] decodeIma(byte[] block, int at, int length) throws IOException {
        require(u16(block, at + 2) <= 88, "Invalid DS IMA predictor index or reserved bits");
        short[] pcm = new short[(length - 4) * 2];
        decodeInto(block, at, pcm);
        return pcm;
    }

    private static void decodeInto(byte[] block, int at, short[] pcm) {
        int predictor = (short) u16(block, at), index = u16(block, at + 2);
        // The header initializes the state. Each low/high nibble emits a sample,
        // matching ima_run in tools/dsmusic/adpcm.c (no duplicated header sample).
        for (int i = 0; i < pcm.length; i++) {
            int code = (block[at + 4 + i / 2] >>> ((i & 1) * 4)) & 15;
            int step = IMA_STEP[index], difference = step >> 3;
            if ((code & 1) != 0) difference += step >> 2;
            if ((code & 2) != 0) difference += step >> 1;
            if ((code & 4) != 0) difference += step;
            predictor += (code & 8) != 0 ? -difference : difference;
            predictor = Math.max(-32768, Math.min(32767, predictor));
            index = Math.max(0, Math.min(88, index + IMA_INDEX[code & 7]));
            pcm[i] = (short) predictor;
        }
    }

    private static short saturate(long sample) { return (short) Math.max(-32768L, Math.min(32767L, sample)); }
    private static int align512(int size) { return (size + 511) & ~511; }
    private static int u16(byte[] data, int at) { return (data[at] & 255) | (data[at + 1] & 255) << 8; }
    private static long u32(byte[] data, int at) { return u16(data, at) | (long) u16(data, at + 2) << 16; }
    private static void require(boolean ok, String message) throws IOException { if (!ok) throw new IOException(message); }
    private static String text(byte[] bytes, int at, int length) throws IOException {
        int end = at; while (end < at + length && bytes[end] != 0) end++;
        try {
            return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
                    .onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes, at, end - at)).toString();
        } catch (CharacterCodingException invalid) { throw new IOException("Invalid BDM2 UTF-8 metadata", invalid); }
    }
    private static void readFully(InputStream input, byte[] bytes, int at, int length) throws IOException {
        int end = at + length;
        while (at < end) {
            int count = input.read(bytes, at, end - at);
            if (count < 0) throw new IOException("Truncated BDM2 bank");
            if (count == 0) {
                int value = input.read();
                if (value < 0) throw new IOException("Truncated BDM2 bank");
                bytes[at++] = (byte) value;
            } else at += count;
        }
    }
    private static void skipFully(InputStream input, int bytes) throws IOException {
        while (bytes > 0) {
            long skipped = input.skip(bytes);
            if (skipped < 0 || skipped > bytes) throw new IOException("Invalid BDM2 input skip");
            if (skipped == 0) {
                if (input.read() < 0) throw new IOException("Truncated BDM2 bank before song");
                bytes--;
            } else bytes -= (int) skipped;
        }
    }
}
