# BORE 2 in-game soundtrack • 0.47

All four builds apply the new mix to the existing score. The standard soundtrack includes 127 songs. The 128-song edition also includes Duck & Cover. Both retain the 74 archive entries, original Winner and Winner V9. The song numbers, playback clocks, loop offsets, samples and saves stay in place. No extra downloads are needed during play.

### What to listen for

| Song | Arrangement change |
| --- | --- |
| Aim and Shoot | Bring out the snare and upper percussion while leaving room for the lead over sustained bass |
| Cynicaller Madness | Keep the wide stereo parts, lift the middle line and soften the brightest hits |
| Mister Quickbullet | Separate the short kick from the sustained low part and bring the lead forward |
| Ohio Hoe | Keep the attack, ease the repeating high percussion and make space for the melody |
| The Ticking Bomb | Pull the bass line back under the short rhythmic accents and melody |
| Emergency on the Dance Floor | Separate the kick, low accompaniment and higher synth figures |
| You're a Winner V9 | Raise both alternating lead sample slots equally to keep the vocal level stable |

These changes belong to the specific instrument slots in each score. Alternate arrangements and demos have their own settings. Thirty corresponding studio references were used for tonal and stereo comparisons. The other arrangements use their own measured levels and stereo balance.

### Playback

The PlayStation and Dreamcast load each deck’s gain and seven pairs of left and right coefficients before playback. Per-instrument levels apply before the hardware clamp and DJ fader. Both decks use independent settings. The Nintendo DS and DSi apply gain and pan as ARM9 reads the note list in 8 KiB slices. Incomplete events wait for the next slice. ARM7 still owns the timebase and the Center stereo option.

On Android, open **Game → Music → Sound mode**. Choose **Device spatial** with the phone’s spatial audio enabled. The status line reports 5.1 when the game opens its six-channel output or stereo fallback when unavailable. This is a real-time upmix. Android handles headphone virtualization. It does not contain encoded Atmos metadata. For a separate stereo headphone presentation, disable phone effects and try **Headphones**. **Studio stereo** plays the balanced score directly. **Classic** keeps the old interpolation and levels.

The studio renderer uses band-limited sample conversion, short voice transitions, bass management, tone and width controls and linked peak protection at 48 kHz. Switching modes keeps the sequencer position. The game continues to synthesize its soundtrack locally.

### Checks

[Full first-loop measurements](GAME_SOUNDTRACK_047.csv) compare the 127-track bank on the Dreamcast software SPU at master and music 10. The host replay fed the production sequencer to the mixer with a memory-backed disc, counted each over-range channel sample before saturation, and measured the 44.1 kHz output with libebur128. All 127 note counts and loop durations stayed identical. The number of tracks exceeding the mixer range went from 43 to zero. Highest measured true peak in this pass was −1.70 dBTP. The old code was taken from 2c6a80d9. These measurements cover uninterrupted score playback without game effects, dialogue or overlapping DJ decks. They do not measure a physical PlayStation or analog output.

The native deck test checks SPU writes, level controls, mutes, crossfades and loop progression. The DS test compares the sliced transformation against complete note lists in each bank. Android host checks cover alias rejection on controlled signals, peak handling, channel order, silence, block continuity and switching modes. Device support and the sound of vendor headphone effects depend on the route.
