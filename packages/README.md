# Editable FastCon addresses

Include a package per RGBCW light or group. Use a unique target and label for each.
See tests/fastcon-qa.yaml for a compile-only example with a dummy mesh key.
Keep your own network credentials, mesh key and room mappings outside Git.

To expose address editors and QA tools in Home Assistant, set `fastcon_hide_tools: "false"` under `substitutions` in the device YAML and rebuild.

The config number restores its last saved value at boot. Its initial value is a
fallback, not an override. Changing it redirects subsequent light writes without
sending a test command. Already queued writes may still reach the old address.
Wait for the ESPHome preference flush before disconnecting power. To undo a
change enter the previous ID. Verify the physical light after every edit.
IDs are integers from 1 to 255. Check for collisions manually. There is no
physical state feedback. Do not rely on the displayed state after a power cut.

Run esphome compile tests/fastcon-qa.yaml with ESPHome 2026.12.2.
Only deploy to a test board with your own local configuration and OTA credentials.

## Overlapping groups

The group package accepts an optional list of individual output IDs. For
example, after including the light package with targets a and b, add this
entry under packages (adjust the path to your configuration):

    row: !include
      file: packages/fastcon-group.yaml
      vars: {target: row, label: "Row", address: 210, members: [a_out, b_out]}

For a remote package supply the same vars on its file entry. Declare ALL
members. The list describes existing physical group membership, it does not
program the bulbs. If omitted the group remains independent. Editing an address
does not edit this list. Each output must represent a distinct physical target.

After a queued group command, project its on/off value onto the individual
members, then recompute every linked group using all members ON. A queued
individual write only triggers the recomputation. Indicator updates publish
directly, without another FastCon light call. They do not copy color or level.
Use zero transitions as in the packages. These states are inferred from local
commands, not acknowledgements. Other controllers and wall switches can leave
them stale. Recheck after address changes or power loss.

### QA diagnostics (ESPHome 2026.12.2)

The controller stores one bit per linked output, initially off. Each accepted
write updates these bits. The next controller loop mirrors the resulting
snapshot with LightState::set_external_state. A busy output is retried and
a newer accepted write wins. A rejected queue insertion does not update the
bits. On/off projections are independent of HA's last displayed values.
Only use this branch with ESPHome versions that provide set_external_state.

In debug logs filter for fastcon.sync. TX means a queue attempt, queued=1
means it was accepted, not that a bulb confirmed receipt. Mirror means an
indicator update. Snapshot lines list the IDs that the model considers on.
For an isolated test, turn the full group on, then off, then turn the centre
on. Check the physical lights, snapshot and HA separately. External automations
reacting to state changes may issue independent commands.
