# Classic Overtime development

This repository preserves the single Highwater plugin. Use [development-8.2.6](https://github.com/darylbwickham-design/OvertimeClassic/tree/development-8.2.6) for Classic work. The [distribution repository](https://github.com/darylbwickham-design/Overtime) owns the installer and public releases. This repository does not deploy builds. Keep the modular port, its plugins and saves separate.

See the [source history](docs/classic-history.md), [candidate receipts](docs/classic-8.2.6-receipts.json), [changelog](CHANGELOG-826.md) and [test ledger](CLASSIC-TEST-LEDGER.md).

## Save each meaningful checkpoint

1. Review `git status --short --branch` and `git diff`. Include the relevant source, editable assets, build inputs, regression checks and documentation. Inspect new binary assets for embedded local paths and licensing. Keep SDKs, caches, generated game copies, raw captures, saves, logs, signing secrets and private work notes outside Git.
2. Stage explicit paths with `git add -- <paths>`. Check `git diff --cached --name-status` and `git diff --cached`. Verify the change and record the result or known test gap in the ledger when appropriate.
3. Commit the scoped change with a descriptive subject. Run `./BuildTools/Push-ClassicCheckpoint.ps1` immediately after each reviewed checkpoint. The helper sends the current development commit only to OvertimeClassic, checks for a fast-forward and reads back the GitHub branch tip. It stages nothing and sends no tags. For a fresh HTTPS clone, the helper accepts either the remote named `classic` or the clone's `origin` if it points to the exact Classic URL.
4. If the remote has advanced, fetch that Classic branch and reconcile the history before retrying. Never force-push or move an existing checkpoint tag. A local commit is backed up only once the remote SHA matches.
5. For a distinct candidate, tag its exact source revision with a new `classic/<version>-rc<number>` name. Push that tag explicitly to OvertimeClassic and compare its remote target with the source commit. Record the source tree ID and verified package checksums in a subsequent documentation commit. Keep signed packages and their detached signatures on the distribution channel.

The helper is manual so changes can be reviewed before leaving the machine. No background watcher stages files or publishes releases.
