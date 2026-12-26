# EC protocol notes

These are reverse-engineered observations on one system, not manufacturer specifications. Do not apply to other ECs. The driver uses kernel ACPI EC calls, not raw userspace port access.

| Item | Value |
| --- | --- |
| EC fan command | `0x99` |
| CPU / GPU channel IDs | `0x01` / `0x02` |
| Manual request payload | `[channel_id, duty]` |
| Firmware AUTO payload | `[0xff, channel_id]` |
| CPU PWM read register | `0xce` |
| GPU PWM read register | `0xcf` |
| CPU tachometer high/low | `0xd0`, `0xd1` |
| GPU tachometer high/low | `0xd2`, `0xd3` |
| RPM estimate | `2156220 / ticks` |

The GPU mapping was inferred and observed on the tested hardware; RPM is uncalibrated. High-low-high tach reads are retried up to three times when high bytes disagree. Zero or `0xffff` ticks are returned as unavailable. The driver does not implement temperature registers or additional EC write commands. See third-party notices for reference origins.
