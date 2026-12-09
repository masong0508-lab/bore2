# Android 0.40 CI evidence

All three workflows ran at commit `ff67ccceb963684005da2ac6c92ddd8a86fbf272` and tree `fdf1cf63158d6571e718f5f218025cf9cb39328d`.

| GitHub Actions run | Jobs passed | Steps skipped | Artifacts |
| --- | ---: | ---: | ---: |
| [Normal Android](https://github.com/masong0508-lab/bore2/actions/runs/48224574654) | 4/4 | 1 | 4 |
| [Normal PS1](https://github.com/masong0508-lab/bore2/actions/runs/48224574670) | 2/2 | 0 | 19 |
| [Full-content 127-track candidate](https://github.com/masong0508-lab/bore2/actions/runs/48224574671) | 9/9 | 0 | 10 |
| **Total** | **15/15** | **1** | **33** |

The Normal Android bootstrap job skipped `Run actions/download-artifact@v4`. The corresponding candidate step succeeded.

- [Terminal summary](ci-terminal-summary.json)
- [Full run, job, and artifact metadata](metadata/ci-full-current.json)
- [Artifact index](ci-artifact-index.json)
- [Log archive index with relative paths and SHA-256 values](ci-log-archives-portable.json)
- [Original archive index](ci-log-archives.json)
- [CI report](ci-report.md)
