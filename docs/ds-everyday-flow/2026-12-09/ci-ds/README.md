# DS CI evidence

The human and machine audit reports identify the two published-source jobs, exact ROMs and all collected artifacts. `records.json.gz` is a gzip-compressed JSON mapping from original working-record paths to their preserved contents: audit reports, invocation receipts, complete artifact API metadata/member receipts, final job steps/logs, and native manifests/results/RAM receipts. Original absolute paths are provenance and are not dereferenced when auditing relocated archives.

Full screenshots, RAM captures, input saves, routes and retained ELFs remain in the identified GitHub artifacts. The normal and candidate ROM files were verified byte-for-byte against local native acceptance. The read-only modal auditor is copied here; the catalog/services/household auditor and its independent corruption probes are in the adjacent source-review record.
