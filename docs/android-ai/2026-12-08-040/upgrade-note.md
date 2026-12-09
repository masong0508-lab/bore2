# Installing the 0.40 CI APK

The normal 0.39 and 0.40 APKs have different Android Debug signing certificates. The previous archive and APK match the 0.39 release hashes. The new archive and APK match the 0.40 package hashes. The [signer comparison](upgrade-signers.json) records each public certificate fingerprint and the [read-only parser](read-apk-signers.py).

Before replacing an existing installation, open **Life saves → Export life** and keep the exported file. If Android rejects an in-place update, complete that export before removing the old app. Install 0.40 and use **Life saves → Restore life** to select the file. The life-save format is unchanged. Music settings are separate from the exported life.

Android's [app-signing documentation](https://developer.android.com/studio/publish/app-signing) explains the role of the signing key in app updates. This check reads public identity information from the [v2 signing block](https://source.android.com/docs/security/features/apksigning/v2); it does not replace the Android installer or claim full signature verification. The complete native checks install the actual hash-matched package separately.
