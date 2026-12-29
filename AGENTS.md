# RC car

Use `sh test.sh` for host checks. Inspect the serial and gamepad firmware
separately. Never exercise physical motors or flash a controller as part
of automated tests. Keep local network settings, hardware addresses,
binary images, release bundles and validation captures out of Git.
Run the design generator in a scratch directory because it overwrites files.

## Editor tasks

Open Zed’s task picker and run `Verify` for the standard check. The command source is [.zed/tasks.json](.zed/tasks.json). Agents should inspect the selected task and run its command from this directory. Keep command changes in that file. Do not start deployment or hardware tasks as part of verification.

See the [architecture and verification decision](WORKFLOW.md). Use the Workflow tasks in [.zed/tasks.json](.zed/tasks.json) to review context and changes.
