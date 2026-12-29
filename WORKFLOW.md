# Controller and board design

## Architecture

The design generator consumes pin and component definitions to produce board artifacts. ESP32 firmware translates controller input into motor control.

- [firmware](firmware)
- [generate.py](generate.py)
- [architecture.py](architecture.py)
- [rc-car.kicad_pro](rc-car.kicad_pro)

## Decision 001 · Verification boundary

Treat pin assignments as a contract shared by the generated design and firmware. Review generated differences and run host checks before any separate physical test.

## Developer checks

Run **Verify** in [Zed tasks](.zed/tasks.json) from this directory. The catalog is the command source. Review the [project constraints](AGENTS.md) before edits. Review changes and context through the Workflow tasks.
