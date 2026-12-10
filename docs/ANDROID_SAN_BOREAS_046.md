# Android 0.46 · San Boreas

The standard and full-content APKs use the same game code from `7e1e2bba16ccc13d836d3fb9b8777e52fed3f2ea`. The final packages were built at `2b0a9ba8a90617425098024552ba0c0c599a4939` after updating the Android test scripts. Both are signed test builds. The second music bank adds Duck & Cover.

## Before changing installations

Both APKs use the application ID `com.bore2.game`. Their signing certificates differ from one another and from the December 10 Android 0.43 full-content candidate. Android can refuse an in-place update even though the version number increased.

Leave the building and finish traveling. Choose **Life saves → Export life**, put the file in Downloads and verify the file is present before uninstalling. On a fresh installation tap **Life saves** at the harbor and select your file. If you started a life already, use **Game → Life saves → Restore life**. Check the name, time, funds and home in the preview before choosing **Replace life**. A life backup includes the household and its dog. Music preferences are local to the installation.

## Playing

- **Play now** opens the starter life. **Continue** opens your last save. **Create a Bore** lets you edit one resident and add one dog for free. The last screen shows your family and starting funds. Replacing an existing life requires a separate confirmation.
- **Live** keeps the time, household funds, needs and a suggested next action close to the world. The map stays visible as you switch groups. Tap a need for care options, the portrait for your journal, or **Menu** to pause.
- **Home** offers nearby rentals. Browse floor counts and real travel costs, preview your arrival, then decide whether to set off. Renting is a separate decision at the destination. Moving in costs $75 and rent is $12 per day.
- **People → Pet Center** offers six dogs for $150 each. You see the balance after adoption before confirming. **Create a dog** is free. Pick a breed, coat, collar, name and temperament. Earlier backups without a dog still load. Adopting and leasing leave $25 from the initial $250. A free dog and a lease leave $175.
- At home your dog follows you through the room. Tap it to play or feed it. It stays clear of decorating and does not reserve furniture or block routes. Outdoors use the portrait. Each game of fetch takes 15 minutes. Food costs $3 when your dog is hungry.
- **Game → Music → Toukebox → Choose track** ends with You’re a Winner V9 by Dippinn Corporations. The earlier recording stays in the catalog. The archive contains 74 tracks in either edition.

## Your first few days

- Choose **My day → Career → Find workplaces** and visit an open workplace. Use the work station for a casual shift or take a regular job. You can work once per day.
- Scroll down on **My day** to reach the calendar. Check an outing’s hours, price and skill gains. Choosing a venue marks the destination. Preview the trip before traveling.
- Open **People → Meet locals** and start a conversation. Check **Contacts** for your neighbors’ routines. The household journal is also on the People tab.
- Use **Places → My location** to return the camera to your resident. **Center lot** moves the camera back to the selected destination. **Map** switches to the overhead view.
- The menu offers **How to play**, a topic list and settings for hints and larger labels. **Save and title** takes you back to the harbor with a Continue card.

## Package checks

| Edition | SHA-256 of the APK |
| --- | --- |
| 127 tracks | `179d024850c6ec8e94dd6aae479e5cbe0d2b2240076a33505bdef2e57131a223` |
| 128 tracks | `6bd1260f283ec71090f6650c131b57e7fdcdd4a8c497914c60d3adfa74a3f4c0` |

Both APKs passed the package alignment check for arm64-v8a, armeabi-v7a and x86_64. The packaged music banks match their corresponding DS editions byte for byte.

The Android player rendered the final track from each installed-package asset on the host at 44,100 Hz. Both first passes yielded 16,839,196 stereo frames before the loop, with identical signed 16-bit little-endian PCM at volume 100. Its SHA-256 is `e7399e926c543e25622fa5bf153c7abc1d437d09c0aa6cbe4bca1cb42f07b808`. The arrangement uses the V9 band events, with timed intro, vocal and saxophone samples. Some note tails are shortened to fit the available voices.

The host suite covers 720 dog combinations, 4,096 combinations of life suggestions and 28,800 portrait frames. Movement tests exercise the dog following a resident across a room, stopping through focus loss, reopening care, yielding to decoration and leaving ordinary floor taps functional.

[Standard Android workflow](https://github.com/masong0508-lab/bore2/actions/runs/48614808290) · [Full-content workflow](https://github.com/masong0508-lab/bore2/actions/runs/48614808839)

Both packages passed the Android 7 compatibility checks. On Android 11, each passed creation, adoption, care, moving in, furnishing, travel, jobs, resident routines, the document picker and soundtrack playback. The file tests exported a life, checked cancellation and rejection of a damaged file, and verified the restored resident, funds, home and skills after a restart.

The original build runs above failed their Android 15 compatibility job. The emulator stopped responding around title launch with the indirect graphics backend. [Four independent Android 15 checks on the signed APKs](https://github.com/masong0508-lab/bore2/actions/runs/48619102867) passed with ANGLE. Each job verified the APK digest before installation, measured the page size, started a life through the title, rendered and orbited the world, verified sound playback, went to the background and resumed in the same process. Both APKs passed with 4,096 and 16,384 byte pages. Subsequent Android 15 builds use this graphics configuration for the emulator.

The device checks use x86-64 emulators. Physical phone performance and battery life have not been measured.
