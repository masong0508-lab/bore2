# Console CI evidence

The audit reports identify the exact published-source jobs and playable PS1/Dreamcast inputs. `records.json.gz` preserves original audit results, artifact API metadata and complete member receipts, final job/step records, raw verifier logs, and source/input/result records from the six native evidence sets. The JSON keys retain their original working-record paths. `job-logs.json.gz` separately preserves the ten full CI job logs. Full RAM dumps, screenshots, instrumented disc images and playable images remain in the identified GitHub artifacts.

Normal and candidate source/bank identities remain distinct. The candidate PS1 raw disc and production ELF are not exported; its successful exact-source packaged-bank and memory checks are stated explicitly in the audit. The final overall candidate workflow receipt is in the release record, because the console report owns only its console jobs.
