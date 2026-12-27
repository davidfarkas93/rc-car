# RC car

Use `sh test.sh` for host checks. Inspect the serial and gamepad firmware
separately. Never exercise physical motors or flash a controller as part
of automated tests. Keep local network settings, hardware addresses,
binary images, release bundles and validation captures out of Git.
Run the design generator in a scratch directory because it overwrites files.
