package com.bore2.game;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.StandardCharsets;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.zip.CRC32;

/** The portable world snapshot, independent of Android's preferences storage. */
final class LifeBackup {
    private static final long MAGIC = 0x424f5245324c4946L; // BORE2LIF
    private static final int ORIGINAL = 1, WITH_DOG = 2, OWNED_HOME = 3, WITH_PEERS = 4;
    static final String HOME_OWNERSHIP = "ownsHome";
    private static final int MAX_BYTES = 32768;
    private static final int CHECKSUM_BYTES = 4;
    private static final int BLOCK_TILES = 18;
    private static final int LAST_BLOCK = 1023;
    private static final int LAST_TILE = (LAST_BLOCK + 1) * BLOCK_TILES - 1;
    private static final int LIMIT = LifeRules.LIMIT;

    // Version 1 uses big-endian integers, then one byte per boolean, then
    // unsigned two-byte string lengths and UTF-8 bytes, in the order below.
    // The checksum covers the magic, version and fields. Keep this order for v1.
    private static final IntField[] INTS = {
        new IntField("avatarStyle", 0, Integer.MAX_VALUE),
        new IntField("careerShifts", 0, LIMIT),
        new IntField("day", 0, 6),
        new IntField("energy", 0, 100),
        new IntField("food", 0, 100),
        new IntField("fun", 0, 100),
        new IntField("funds", 0, LIMIT),
        new IntField("furnitureUpgrades", 0, 7),
        new IntField("homeDirt", 0, 100),
        new IntField("homeNights", 0, LIMIT),
        new IntField("homeX", -1, LAST_BLOCK),
        new IntField("homeY", -1, LAST_BLOCK),
        new IntField("insideLot", -1, 34),
        new IntField("insideX", -1, LAST_BLOCK),
        new IntField("insideY", -1, LAST_BLOCK),
        new IntField("jobKey", -1, Integer.MAX_VALUE),
        new IntField("jobLot", -1, 34),
        new IntField("jobShifts", 0, LIMIT),
        new IntField("lastShiftDay", -1, LIMIT),
        new IntField("lifeDay", 0, LIMIT),
        new IntField("lifeX", 0, LAST_BLOCK),
        new IntField("lifeY", 0, LAST_BLOCK),
        new IntField("meetupsDone", 0, LIMIT),
        new IntField("minute", 0, 1439),
        new IntField("radius", 4, 16),
        new IntField("rentDebt", 0, LIMIT),
        new IntField("roomCell", -1, 323),
        new IntField("roomFloor", -1, 5),
        new IntField("roommate", -1, Integer.MAX_VALUE),
        new IntField("seed", Integer.MIN_VALUE, Integer.MAX_VALUE),
        // The current loader preserves legacy session counts above LIMIT.
        new IntField("sessions", 0, Integer.MAX_VALUE),
        new IntField("skill0", 0, 4400),
        new IntField("skill1", 0, 4400),
        new IntField("skill2", 0, 4400),
        new IntField("skill3", 0, 4400),
        new IntField("skill4", 0, 4400),
        new IntField("skill5", 0, 4400),
        new IntField("skill6", 0, 4400),
        new IntField("social", 0, 100),
        new IntField("supplyStock", 0, 24),
        new IntField("tileX", 0, LAST_TILE),
        new IntField("tileY", 0, LAST_TILE),
        new IntField("trips", 0, LIMIT),
        new IntField("upgradeHome", -1, Integer.MAX_VALUE),
        new IntField("walkRemainder", 0, LifeRules.WALK_CLOCK_MS - 1),
        new IntField("worldGeneration", 8, 9),
        new IntField("x", 0, LAST_BLOCK),
        new IntField("y", 0, LAST_BLOCK)
    };
    private static final String[] BOOLEANS = {"crowdMotion", "insideHome", "insideVenue", "view3d", "weekend"};
    private static final TextField[] STRINGS = {
        new TextField("avatarName", 40),
        new TextField("career", 100),
        new TextField("contacts", 8192),
        new TextField("homeCare", 128),
        new TextField("homeDecor", 2048),
        new TextField("household", 80),
        new TextField("meetup", 128)
    };
    // Dog-free lives remain byte-for-byte v1. A v2 life appends one validated
    // UTF-8 dog record before the checksum. It never changes the v1 field offsets.
    private static final TextField[] DOG_STRINGS = java.util.Arrays.copyOf(STRINGS, STRINGS.length + 1);
    static { DOG_STRINGS[STRINGS.length] = new TextField(FamilyDog.KEY, 96); }
    private static final TextField[] PEER_STRINGS = java.util.Arrays.copyOf(DOG_STRINGS, DOG_STRINGS.length + 1);
    static { PEER_STRINGS[DOG_STRINGS.length] = new TextField(LocalResidents.PeerHistory.KEY, 640); }
    private static TextField[] stringsFor(int version){
        return version==ORIGINAL?STRINGS:version==WITH_PEERS?PEER_STRINGS:DOG_STRINGS;
    }
    private static final String[] PACKED_KEYS = {"jobKey", "roommate", "upgradeHome"};
    private static final String[] KEYS = buildKeys();

    private LifeBackup() {}

    static String[] keys() {
        return KEYS.clone();
    }

    // Restoring an older backup clears optional fields absent from that file.
    static String[] restoreKeys() {
        String[] keys = java.util.Arrays.copyOf(KEYS, KEYS.length + 3);
        keys[KEYS.length] = FamilyDog.KEY;
        keys[KEYS.length + 1] = HOME_OWNERSHIP;
        keys[KEYS.length + 2] = LocalResidents.PeerHistory.KEY;
        return keys;
    }

    private static String[] buildKeys() {
        String[] keys = new String[INTS.length + BOOLEANS.length + STRINGS.length];
        int i = 0;
        for (IntField field : INTS) keys[i++] = field.key;
        for (String key : BOOLEANS) keys[i++] = key;
        for (TextField field : STRINGS) keys[i++] = field.key;
        return keys;
    }

    static byte[] encode(Map<String, ?> values) throws IOException {
        validate(values);
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        DataOutputStream output = new DataOutputStream(bytes);
        output.writeLong(MAGIC);
        int version = values.containsKey(LocalResidents.PeerHistory.KEY) ? WITH_PEERS :
                Boolean.TRUE.equals(values.get(HOME_OWNERSHIP)) ? OWNED_HOME :
                values.containsKey(FamilyDog.KEY) ? WITH_DOG : ORIGINAL;
        output.writeInt(version);
        for (IntField field : INTS) output.writeInt((Integer) values.get(field.key));
        for (String key : BOOLEANS) output.writeBoolean((Boolean) values.get(key));
        for (TextField field : stringsFor(version)) {
            String text = (String) values.get(field.key);
            if (text == null && (version == OWNED_HOME || version == WITH_PEERS) && field.key.equals(FamilyDog.KEY)) text = "";
            ByteBuffer utf8 = StandardCharsets.UTF_8.newEncoder().encode(CharBuffer.wrap(text));
            byte[] value = new byte[utf8.remaining()];
            utf8.get(value);
            output.writeShort(value.length);
            output.write(value);
        }
        if(version==WITH_PEERS)output.writeBoolean(Boolean.TRUE.equals(values.get(HOME_OWNERSHIP)));
        byte[] payload = bytes.toByteArray();
        if (payload.length > MAX_BYTES - CHECKSUM_BYTES) throw new IOException("Life backup is too large");
        output.writeInt(checksum(payload, payload.length));
        return bytes.toByteArray();
    }

    static Map<String, Object> decode(byte[] bytes) throws IOException {
        if (bytes == null || bytes.length < 12 + CHECKSUM_BYTES || bytes.length > MAX_BYTES) {
            throw new IOException("Invalid life backup size");
        }
        int payloadSize = bytes.length - CHECKSUM_BYTES;
        if (ByteBuffer.wrap(bytes).getInt(payloadSize) != checksum(bytes, payloadSize)) {
            throw new IOException("Life backup checksum mismatch");
        }
        DataInputStream input = new DataInputStream(new ByteArrayInputStream(bytes, 0, payloadSize));
        if (input.readLong() != MAGIC) throw new IOException("Invalid life backup signature");
        int version = input.readInt();
        if (version < ORIGINAL || version > WITH_PEERS) throw new IOException("Unsupported life backup version");
        Map<String, Object> values = new LinkedHashMap<>();
        for (IntField field : INTS) values.put(field.key, input.readInt());
        for (String key : BOOLEANS) {
            int value = input.readUnsignedByte();
            if (value > 1) throw invalid(key);
            values.put(key, value == 1);
        }
        for (TextField field : stringsFor(version)) {
            int size = input.readUnsignedShort();
            // A UTF-16 code unit needs at most three bytes in well-formed UTF-8.
            if (size > field.maxLength * 3 || size > input.available()) throw invalid(field.key);
            byte[] value = new byte[size];
            input.readFully(value);
            values.put(field.key, StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(value)).toString());
        }
        if (version == OWNED_HOME) values.put(HOME_OWNERSHIP, true);
        if (version == WITH_PEERS) {
            int owned=input.readUnsignedByte();
            if(owned>1)throw invalid(HOME_OWNERSHIP);
            if(owned==1)values.put(HOME_OWNERSHIP,true);
        }
        if ((version==OWNED_HOME||version==WITH_PEERS)&&"".equals(values.get(FamilyDog.KEY))) values.remove(FamilyDog.KEY);
        if (input.read() != -1) throw new IOException("Trailing data in life backup");
        validate(values);
        return Collections.unmodifiableMap(values);
    }

    static byte[] readBounded(InputStream input) throws IOException {
        if (input == null) throw new IOException("Life backup could not be opened");
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        byte[] buffer = new byte[4096];
        while (bytes.size() < MAX_BYTES) {
            int count = input.read(buffer, 0, Math.min(buffer.length, MAX_BYTES - bytes.size()));
            if (count < 0) return bytes.toByteArray();
            if (count == 0) {
                int next = input.read();
                if (next < 0) return bytes.toByteArray();
                bytes.write(next);
            } else {
                bytes.write(buffer, 0, count);
            }
        }
        if (input.read() != -1) throw new IOException("Life backup is too large");
        return bytes.toByteArray();
    }

    private static void validate(Map<String, ?> values) throws IOException {
        if (values == null) throw new IOException("Missing life backup values");
        for (IntField field : INTS) {
            Object value = values.get(field.key);
            if (!(value instanceof Integer number) || number < field.min || number > field.max) {
                throw invalid(field.key);
            }
        }
        for (String key : BOOLEANS) {
            if (!(values.get(key) instanceof Boolean)) throw invalid(key);
        }
        for (TextField field : STRINGS) {
            Object value = values.get(field.key);
            if (!(value instanceof String text) || text.length() > field.maxLength) throw invalid(field.key);
        }

        for (String key : PACKED_KEYS) {
            int value = integer(values, key);
            if (value != -1 && !Career.validKey(value)) throw invalid(key);
        }
        int jobLot = integer(values, "jobLot");
        if (jobLot != -1 && !Career.workLot(jobLot)) throw invalid("jobLot");
        if (integer(values, "lastShiftDay") > integer(values, "lifeDay")) throw invalid("lastShiftDay");
        int avatarStyle = integer(values, "avatarStyle");
        if (AvatarStyle.decode(avatarStyle).encode() != avatarStyle) throw invalid("avatarStyle");
        String name = (String) values.get("avatarName");
        if (!AvatarStyle.cleanName(name).equals(name)) throw invalid("avatarName");
        if (values.containsKey(FamilyDog.KEY) && (!(values.get(FamilyDog.KEY) instanceof String pet)
                || FamilyDog.load(pet, integer(values, "seed")) == null)) throw invalid(FamilyDog.KEY);
        if(values.containsKey(LocalResidents.PeerHistory.KEY)){
            Object value=values.get(LocalResidents.PeerHistory.KEY);
            if(!(value instanceof String record)||record.isEmpty()||
                !new LocalResidents.PeerHistory().load(record,integer(values,"seed"),integer(values,"lifeDay")))
                throw invalid(LocalResidents.PeerHistory.KEY);
        }
        validateLocation(values);
    }

    private static void validateLocation(Map<String, ?> values) throws IOException {
        int lifeX = integer(values, "lifeX"), lifeY = integer(values, "lifeY");
        if (integer(values, "tileX") / BLOCK_TILES != lifeX) throw invalid("tileX");
        if (integer(values, "tileY") / BLOCK_TILES != lifeY) throw invalid("tileY");
        int homeX = integer(values, "homeX"), homeY = integer(values, "homeY");
        if ((homeX == -1) != (homeY == -1)) throw invalid("home coordinates");
        if (Boolean.TRUE.equals(values.get(HOME_OWNERSHIP)) && (homeX < 0 || integer(values, "rentDebt") != 0)) throw invalid(HOME_OWNERSHIP);

        boolean home = (Boolean) values.get("insideHome"), venue = (Boolean) values.get("insideVenue");
        if (home && venue) throw invalid("interior flags");
        int insideX = integer(values, "insideX"), insideY = integer(values, "insideY");
        int lot = integer(values, "insideLot");
        int cell = integer(values, "roomCell"), floor = integer(values, "roomFloor");
        if (home || venue) {
            if (insideX != lifeX || insideY != lifeY || cell < 0 || floor < 0) {
                throw invalid("interior location");
            }
            boolean atHome = homeX == lifeX && homeY == lifeY;
            if (home && (!atHome || !LifeRules.isHome(lot))) throw invalid("home interior location");
            if (venue && (atHome || !VenueRules.supported(lot))) throw invalid("venue interior location");
        } else if (insideX != -1 || insideY != -1 || lot != -1 || cell != -1 || floor != -1) {
            throw invalid("outdoor location");
        }
    }

    private static int integer(Map<String, ?> values, String key) {
        return (Integer) values.get(key);
    }

    private static int checksum(byte[] bytes, int length) {
        CRC32 checksum = new CRC32();
        checksum.update(bytes, 0, length);
        return (int) checksum.getValue();
    }

    private static IOException invalid(String field) {
        return new IOException("Invalid life backup field: " + field);
    }

    private static final class IntField {
        final String key;
        final int min, max;

        IntField(String key, int min, int max) {
            this.key = key;
            this.min = min;
            this.max = max;
        }
    }

    private static final class TextField {
        final String key;
        final int maxLength;

        TextField(String key, int maxLength) {
            this.key = key;
            this.maxLength = maxLength;
        }
    }
}
