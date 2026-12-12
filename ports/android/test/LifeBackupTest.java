package com.bore2.game;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.util.Arrays;
import java.util.Base64;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.zip.CRC32;

public final class LifeBackupTest {
    // Built independently with Python struct.pack and zlib.crc32. A v1 file
    // must remain readable after a new version of the app is installed.
    private static final byte[] V1_FILE = Base64.getDecoder().decode(
            "Qk9SRTJMSUYAAAABABAAigAAAA0AAAAEAAAARAAAAEgAAAA/AAADBQAAAAUAAAASAAAABgAAAfQA"
            + "AAGSAAAAAQAAAfQAAAGSAZIB+QAAAAYAAAAIAAAAJwAAACgAAAH0AAABkgAAAAMAAAJnAAAADAAA"
            + "AAsAAABnAAAAAQGSAfX///6nAAAACQAAAAoAAAAUAAAAHgAAACgAAAAyAAAAPAAAAEYAAAA5AAAA"
            + "BwAAIyoAABxGAAAADAGSAfQAAALuAAAACQAAAfYAAAGUAQEAAQAACVpvw6sg8J+MvwATMSwtMzQ1"
            + "LDI2MzQ1OTc3LDYsOAAtMjYzNDU5NzMsNTcsMzgsMyw2MTUsNDsyNjM0NTk3NCw2MCw0MCwxLDUw"
            + "MCwyACgxLC0zNDUsMjYzNDU5NzIsMjYzNDU5NzMsMTgsNzQsNjgsNCwxMiwxADkxLC0zNDUsMjYz"
            + "NDU5NzIsMjsyLDEwMSw3NiwxMjAsODgsMTA0OzAsNzcsMTIwLDU0LDEyMywyMDQAGDEsLTM0NSwy"
            + "NjM0NTk3MiwyNjM0NTk3MwAfMSwtMzQ1LDI2MzQ1OTc0LDI2MzQ1OTc3LDQxLDU0MAfgd4E=");

    private static final Map<String, Object> LIFE = Map.ofEntries(
            Map.entry("seed", -345), Map.entry("worldGeneration", 9),
            Map.entry("x", 502), Map.entry("y", 404), Map.entry("day", 4),
            Map.entry("radius", 12), Map.entry("view3d", true), Map.entry("weekend", false),
            Map.entry("crowdMotion", true), Map.entry("avatarStyle", 1048714),
            Map.entry("avatarName", "Zoë 🌿"), Map.entry("lifeX", 500), Map.entry("lifeY", 402),
            Map.entry("tileX", 9002), Map.entry("tileY", 7238), Map.entry("minute", 615),
            Map.entry("walkRemainder", 750), Map.entry("funds", 773), Map.entry("energy", 68),
            Map.entry("fun", 63), Map.entry("social", 57), Map.entry("food", 72),
            Map.entry("sessions", 9), Map.entry("lifeDay", 40), Map.entry("lastShiftDay", 39),
            Map.entry("career", "1,-345,26345977,6,8"), Map.entry("jobKey", 26345977),
            Map.entry("jobLot", 6), Map.entry("jobShifts", 8), Map.entry("careerShifts", 13),
            Map.entry("homeX", 500), Map.entry("homeY", 402), Map.entry("rentDebt", 11),
            Map.entry("trips", 12), Map.entry("homeNights", 6), Map.entry("insideHome", true),
            Map.entry("insideVenue", false), Map.entry("insideLot", 1), Map.entry("insideX", 500),
            Map.entry("insideY", 402), Map.entry("roomCell", 103), Map.entry("roomFloor", 1),
            Map.entry("skill0", 10), Map.entry("skill1", 20), Map.entry("skill2", 30),
            Map.entry("skill3", 40), Map.entry("skill4", 50), Map.entry("skill5", 60),
            Map.entry("skill6", 70), Map.entry("contacts", "26345973,57,38,3,615,4;26345974,60,40,1,500,2"),
            Map.entry("meetup", "1,-345,26345974,26345977,41,540"), Map.entry("meetupsDone", 3),
            Map.entry("homeDecor", "1,-345,26345972,2;2,101,76,120,88,104;0,77,120,54,123,204"),
            Map.entry("household", "1,-345,26345972,26345973"), Map.entry("roommate", 26345973),
            Map.entry("supplyStock", 7), Map.entry("furnitureUpgrades", 5),
            Map.entry("upgradeHome", 26345972), Map.entry("homeDirt", 18),
            Map.entry("homeCare", "1,-345,26345972,26345973,18,74,68,4,12,1"));

    public static void main(String[] args) throws IOException {
        portableFilePreservesAllWorldKeys();
        familyDogRoundTrip();
        ownedHomeRoundTrip();
        peerHistoryRoundTrip();
        legacyWorldAndBoundariesRoundTrip();
        rejectsIncompleteOrInvalidSnapshots();
        rejectsMalformedFilesEvenWithValidChecksums();
        rejectsImpossibleVenueInteriors();
        stopsReadingAtFileLimit();
        System.out.println("LifeBackupTest passed");
    }

    private static void peerHistoryRoundTrip() throws IOException {
        LocalResidents.PeerHistory peers=new LocalResidents.PeerHistory();
        peers.met(-345,26345973,26345974,38);
        peers.met(-345,26345973,26345974,40);
        String key=LocalResidents.PeerHistory.KEY,saved=peers.save(-345);
        Map<String,Object> life=new HashMap<>(LIFE);
        life.put(key,saved);
        byte[] bytes=LifeBackup.encode(life);
        check(ByteBuffer.wrap(bytes).getInt(8)==4&&LifeBackup.decode(bytes).equals(life),"v4 history with no dog or owned home");
        LocalResidents.PeerHistory loaded=new LocalResidents.PeerHistory();
        check(loaded.load((String)LifeBackup.decode(bytes).get(key),-345,40)
            &&loaded.strengthBefore(-345,26345974,26345973,40)==1
            &&loaded.strengthBefore(-345,26345973,26345974,41)==2,"history and previous-day plan survive export");
        life.put(FamilyDog.KEY,FamilyDog.adoptable(4).save(-345));life.put("rentDebt",0);
        life.put(LifeBackup.HOME_OWNERSHIP,true);
        check(LifeBackup.decode(LifeBackup.encode(life)).equals(life),"v4 dog, owned home and peer history coexist");
        check(Arrays.asList(LifeBackup.restoreKeys()).contains(key)&&!LifeBackup.decode(V1_FILE).containsKey(key),"restoring v1 clears history");
        for(String bad:new String[]{"","1,123;1,2,1,1,0","1,-345;1,2,41,1,0","1,-345;1,1,40,1,0",
                "1,-345;1,2,40,3,0","1,-345;1,2,40,1,0;1,2,39,1,0"})rejectValue(key,bad);
        bytes[bytes.length-5]=2;rejectBytes(rechecksum(bytes),"invalid v4 ownership flag");
    }

    private static void ownedHomeRoundTrip() throws IOException {
        Map<String, Object> owned = new HashMap<>(LIFE);
        owned.put("rentDebt", 0);
        owned.put(LifeBackup.HOME_OWNERSHIP, true);
        byte[] bytes = LifeBackup.encode(owned);
        check(ByteBuffer.wrap(bytes).getInt(8) == 3 && LifeBackup.decode(bytes).equals(owned),
                "an owned home must survive export with no synthetic dog");
        owned.put(FamilyDog.KEY, FamilyDog.adoptable(4).save((Integer)owned.get("seed")));
        check(LifeBackup.decode(LifeBackup.encode(owned)).equals(owned), "ownership and pet can coexist");
        check(Arrays.asList(LifeBackup.restoreKeys()).contains(LifeBackup.HOME_OWNERSHIP)
                && !LifeBackup.decode(V1_FILE).containsKey(LifeBackup.HOME_OWNERSHIP), "legacy leases stay leases");
    }

    private static void portableFilePreservesAllWorldKeys() throws IOException {
        Map<String, Object> decoded = LifeBackup.decode(V1_FILE);
        check(decoded.equals(LIFE), "independent v1 file does not preserve the complete life");
        Map<String, Object> extras = new HashMap<>(LIFE);
        extras.put("volume", 92);
        extras.put("track", 126);
        check(Arrays.equals(V1_FILE, LifeBackup.encode(extras)), "v1 encoding changed or included music");
        try {
            decoded.put("funds", 0);
            throw new AssertionError("decoded snapshot is mutable");
        } catch (UnsupportedOperationException expected) {
            check(decoded.get("funds").equals(773), "mutation changed funds");
        }
        String[] keys = LifeBackup.keys();
        check(keys.length == 60 && LIFE.keySet().equals(new HashSet<>(Arrays.asList(keys))),
                "restore would write the wrong preferences");
        String first = keys[0];
        keys[0] = "track";
        check(LifeBackup.keys()[0].equals(first), "caller mutated the codec's world keys");
    }

    private static void familyDogRoundTrip() throws IOException {
        Map<String,Object> life = new HashMap<>(LIFE);
        FamilyDog dog = FamilyDog.adoptable(4).customize("Nori, 🐶", 4, 5, 3, 2).elapsed(31, 180);
        String saved = dog.save((Integer)life.get("seed"));
        life.put(FamilyDog.KEY, saved);
        byte[] bytes = LifeBackup.encode(life);
        check(ByteBuffer.wrap(bytes).getInt(8) == 2, "pet lives must carry a v2 record");
        check(LifeBackup.decode(bytes).equals(life), "lost family dog or changed life fields");
        check(Arrays.equals(bytes, LifeBackup.encode(LifeBackup.decode(bytes))), "v2 re-encode");
        check(Arrays.asList(LifeBackup.restoreKeys()).contains(FamilyDog.KEY)
                && !LifeBackup.decode(V1_FILE).containsKey(FamilyDog.KEY), "legacy restore must clear a previous dog");
        rejectValue(FamilyDog.KEY, dog.save(123));
        rejectValue(FamilyDog.KEY, "");
        rejectValue(FamilyDog.KEY, 7);
        byte[] bad = bytes.clone();
        bad[bad.length - 4 - saved.getBytes(java.nio.charset.StandardCharsets.UTF_8).length] = '9';
        rejectBytes(rechecksum(bad), "malformed v2 dog with valid checksum");
        bytes[11] = 1;
        rejectBytes(rechecksum(bytes), "v1 may not hide v2 trailing pet fields");
    }

    private static void legacyWorldAndBoundariesRoundTrip() throws IOException {
        Map<String, Object> legacy = new HashMap<>(LIFE);
        legacy.putAll(Map.ofEntries(Map.entry("worldGeneration", 8), Map.entry("seed", Integer.MIN_VALUE),
                Map.entry("insideHome", false), Map.entry("insideLot", -1), Map.entry("insideX", -1),
                Map.entry("insideY", -1), Map.entry("roomCell", -1), Map.entry("roomFloor", -1),
                Map.entry("homeX", -1), Map.entry("homeY", -1), Map.entry("upgradeHome", -1),
                Map.entry("roommate", -1), Map.entry("lifeX", 1023), Map.entry("lifeY", 0),
                Map.entry("tileX", 18431), Map.entry("tileY", 0), Map.entry("lastShiftDay", -1),
                Map.entry("walkRemainder", 1199), Map.entry("minute", 1439), Map.entry("skill6", 4400),
                Map.entry("funds", 1_000_000), Map.entry("lifeDay", 1_000_000),
                Map.entry("jobKey", 67_044_351), Map.entry("sessions", Integer.MAX_VALUE),
                Map.entry("avatarName", "🌿".repeat(20)), Map.entry("career", "€".repeat(100)),
                Map.entry("homeCare", "€".repeat(128)), Map.entry("contacts", "€".repeat(8192)),
                Map.entry("homeDecor", "€".repeat(2048)), Map.entry("household", "€".repeat(80)),
                Map.entry("meetup", "€".repeat(128))));
        byte[] bytes = LifeBackup.encode(legacy);
        check(bytes.length <= 32768, "maximum size encoded above the import cap");
        check(LifeBackup.decode(bytes).equals(legacy), "generation 8 or string/range boundaries were lost");
    }

    private static void rejectsIncompleteOrInvalidSnapshots() throws IOException {
        Map<String, Object> missing = new HashMap<>(LIFE);
        missing.remove("funds");
        expectInvalid(() -> LifeBackup.encode(missing), "missing required field");
        rejectValue("seed", 1L);
        rejectValue("crowdMotion", 1);
        rejectValue("avatarName", new StringBuilder("Bore"));
        rejectValue("avatarName", "🌿".repeat(21));
        rejectValue("avatarName", "Bore\ud800");
        rejectValue("contacts", "x".repeat(8193));
        rejectValue("funds", -1);
        rejectValue("worldGeneration", 7);
        rejectValue("jobKey", 1 << 10);
        rejectValue("jobLot", 2);
        rejectValue("avatarStyle", 0x100007);
        rejectValue("homeX", -1);
        rejectValue("insideVenue", true);
        rejectValue("insideX", 501);
        rejectValue("roomFloor", 6);
        rejectValue("tileY", 0);
        rejectValue("lastShiftDay", 41);
    }

    private static void rejectsMalformedFilesEvenWithValidChecksums() throws IOException {
        rejectBytes(null, "null backup");
        rejectBytes(new byte[0], "empty backup");
        rejectBytes(new byte[32769], "oversized byte array");
        byte[] magic = V1_FILE.clone();
        magic[0] = 'A';
        rejectBytes(rechecksum(magic), "unknown file magic");
        byte[] version = V1_FILE.clone();
        version[11] = 2;
        rejectBytes(rechecksum(version), "v2 without a dog");
        version[11] = 4;
        rejectBytes(rechecksum(version), "v4 without peer fields");
        version[11] = 5;
        rejectBytes(rechecksum(version), "unsupported version");
        byte[] bool = V1_FILE.clone();
        bool[204] = 2;
        rejectBytes(rechecksum(bool), "boolean encoded as 2");
        byte[] funds = V1_FILE.clone();
        ByteBuffer.wrap(funds).putInt(36, -1);
        rejectBytes(rechecksum(funds), "negative funds in a CRC-valid file");
        byte[] badName = V1_FILE.clone();
        badName[211] = (byte) 0xc0;
        rejectBytes(rechecksum(badName), "malformed UTF-8 at the start of the name");
        byte[] overlongName = V1_FILE.clone();
        ByteBuffer.wrap(overlongName).putShort(209, (short) 65535);
        rejectBytes(rechecksum(overlongName), "impossible claimed string length");
        byte[] corrupt = V1_FILE.clone();
        corrupt[39] = 0;
        rejectBytes(corrupt, "checksum mismatch on otherwise valid funds");
        rejectBytes(rechecksum(Arrays.copyOf(V1_FILE, V1_FILE.length - 1)), "truncated record");
        rejectBytes(rechecksum(Arrays.copyOf(V1_FILE, V1_FILE.length + 1)), "trailing data");
    }

    private static void rejectsImpossibleVenueInteriors() throws IOException {
        byte[] cafe = venueBackup(21, 501);
        Map<String, Object> valid = LifeBackup.decode(cafe);
        check(valid.get("insideVenue").equals(true) && valid.get("insideLot").equals(21),
                "a supported café away from home was not decoded as a venue");
        check(Arrays.equals(cafe, LifeBackup.encode(valid)), "a supported venue did not round-trip");

        StringBuilder accepted = new StringBuilder();
        int[] lots = {1, 11, 21};
        int[] locations = {501, 501, 500};
        for (int i = 0; i < lots.length; i++) {
            try {
                LifeBackup.decode(venueBackup(lots[i], locations[i]));
                accepted.append(" lot ").append(lots[i]).append(" at x=").append(locations[i]);
            } catch (IOException expected) {
                // Residential lot, unsupported pool, or café at the rented home's coordinates.
            }
        }
        check(accepted.length() == 0, "Accepted impossible indoor venues:" + accepted);
    }

    private static byte[] venueBackup(int lot, int x) {
        byte[] bytes = V1_FILE.clone();
        ByteBuffer fields = ByteBuffer.wrap(bytes);
        fields.put(205, (byte) 0); // insideHome
        fields.put(206, (byte) 1); // insideVenue
        fields.putInt(60, lot);   // insideLot
        fields.putInt(64, x);     // insideX
        fields.putInt(92, x);     // lifeX
        fields.putInt(120, 0);    // roomFloor
        fields.putInt(172, x * 18 + 2); // tileX
        return rechecksum(bytes);
    }

    private static void stopsReadingAtFileLimit() throws IOException {
        try (ByteArrayInputStream source = new ByteArrayInputStream(V1_FILE) {
            @Override public synchronized int read(byte[] bytes, int offset, int length) {
                return super.read(bytes, offset, Math.min(length, 7));
            }
        }) {
            check(Arrays.equals(LifeBackup.readBounded(source), V1_FILE), "short reads dropped bytes");
        }
        byte[] limit = new byte[32768];
        Arrays.fill(limit, (byte) 57);
        check(Arrays.equals(LifeBackup.readBounded(new ByteArrayInputStream(limit)), limit),
                "full size stream changed or was rejected");
        ByteArrayInputStream oversized = new ByteArrayInputStream(new byte[32780]);
        expectInvalid(() -> LifeBackup.readBounded(oversized), "oversized stream");
        check(oversized.available() == 11, "stream was read beyond the byte proving it oversized");
    }

    private static byte[] rechecksum(byte[] bytes) {
        CRC32 crc = new CRC32();
        crc.update(bytes, 0, bytes.length - 4);
        ByteBuffer.wrap(bytes).putInt(bytes.length - 4, (int) crc.getValue());
        return bytes;
    }

    private static void rejectValue(String key, Object value) throws IOException {
        Map<String, Object> changed = new HashMap<>(LIFE);
        changed.put(key, value);
        expectInvalid(() -> LifeBackup.encode(changed), "invalid " + key);
    }

    private static void rejectBytes(byte[] bytes, String description) throws IOException {
        expectInvalid(() -> LifeBackup.decode(bytes), description);
    }

    private static void expectInvalid(IoAction action, String description) throws IOException {
        try {
            action.run();
        } catch (IOException expected) {
            return;
        }
        throw new AssertionError("Accepted " + description);
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    @FunctionalInterface
    private interface IoAction {
        void run() throws IOException;
    }
}
