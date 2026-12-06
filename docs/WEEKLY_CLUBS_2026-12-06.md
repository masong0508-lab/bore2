# Weekly clubs — 0.30

Thursday now has 24 distinct local activities, two at each of the twelve existing venue groups. IDs 96–119 are appended after the existing 96. Monday and Friday retain original sessions; Tuesday, Wednesday and weekends retain their existing programs.

These are real sessions in the common outing engine, not standalone minigames. Fees, age limits, opening times, energy costs, skill rewards, completion feedback and community contact eligibility use existing systems. The PS1 and Dreamcast native engine, DS/DSi engine and Android native bridge read the shared table. Android's entry validator explicitly admits all 120 IDs. DS pending action IDs remain within the reserved byte range (128 + 119 = 247). No save fields, original activity IDs, generation data or music files have changed.

Regression changes: exhaustive native ID, age, venue, fee, opening, energy, busy and completion checks for all 120 sessions; all weekday/venue/slot mappings; Android bridge's free and paid Thursday cafe session plus unaffordable fee; Android Java boundary checks; Android emulator fixture for a paid Bread lab; and DS replay of the same session retaining both original entrance cases and Tuesday/Wednesday cases. SDK and device verification must be confirmed separately.
