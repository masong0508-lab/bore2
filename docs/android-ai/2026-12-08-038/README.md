# Android 0.38 verification records

The [main report](../../ANDROID_AI_2026-12-08_038.md) explains the implementation, verification and remaining scope. [Release provenance](release-provenance.json) identifies the exact normal APK and all three successful workflows.

- [Normal installed API 30 evidence](native/README.md)
- [API 24 / 4 KiB result](api24/compat-results.json) and [API 35 / 16 KiB result](api35/compat-results.json)
- [Separate 127-track candidate](candidate-127/README.md)
- [First failed validation](initial-ci-failure/README.md) and [second failed validation](second-ci-failure/README.md)
- [All fifteen final job conclusions](ci-terminal-summary.json)

The `log` filenames inside raw terminal JSON records are the names used by the temporary collector. Selected complete logs are retained as [ci-bootstrap.log](ci-bootstrap.log) and [ci-normal-render.log](ci-normal-render.log). Each workflow/run and job ID in the records also identifies the corresponding full GitHub Actions log. Initial failure excerpts are linked from their own reports.
