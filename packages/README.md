# Editable FastCon addresses

Include a package per RGBCW light or group. Use a unique target and label for each.
See tests/fastcon-qa.yaml for a compile-only example with a dummy mesh key.
Keep your own network credentials, mesh key and room mappings outside Git.

The config number restores its last saved value at boot. Its initial value is a
fallback, not an override. Changing it redirects subsequent light writes without
sending a test command. Already queued writes may still reach the old address.
Wait for the ESPHome preference flush before disconnecting power. To undo a
change enter the previous ID. Verify the physical light after every edit.
IDs are integers from 1 to 255. Check for collisions manually. There is no
physical state feedback. Do not rely on the displayed state after a power cut.

Run esphome compile tests/fastcon-qa.yaml with ESPHome 2026.12.2.
Only deploy to a test board with your own local configuration and OTA credentials.
