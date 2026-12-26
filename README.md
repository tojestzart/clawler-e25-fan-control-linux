# MEDION EC HWMON — Lite

![Status](https://img.shields.io/badge/status-experimental-orange) ![Version](https://img.shields.io/badge/version-0.5.0--lite.2-blue) ![Interface](https://img.shields.io/badge/interface-Linux%20hwmon-green) ![License](https://img.shields.io/badge/license-GPL--2.0--only-blue) ![Risk](https://img.shields.io/badge/use-at%20your%20own%20risk-red) ![Development](https://img.shields.io/badge/development-AI%20assisted-purple)

Independent CPU and GPU fan control for the MEDION ERAZER Crawler E25 through the standard Linux hwmon interface. Designed for use with CoolerControl or other compatible hwmon tools. This is the minimal driver, **v0.5.0-lite.2**, without the supplementary watchdog from the earlier beta.

> [!CAUTION]
> **EXPERIMENTAL KERNEL DRIVER — USE ENTIRELY AT YOUR OWN RISK.**
>
> This unofficial module sends commands to the embedded controller (EC) and changes hardware fan behavior. **There is no independent CPU/GPU thermal watchdog, no application heartbeat and no guaranteed fallback if the controlling application crashes or freezes.** Firmware thermal override during manual control is unverified. A fan may remain at the last requested duty even when cooling requirements increase.
>
> Hardware sensors, firmware, kernel code and third-party applications may fail or report incorrect or stale information. Inadequate cooling can cause overheating, reduced component lifespan, unexpected shutdowns, data loss or permanent hardware damage. A successful command does not prove that a fan is rotating or that cooling is adequate.
>
> The default `control=0` is read-only. Enable manual control only for supervised evaluation on the exact tested configuration. Do not use unattended or under heavy load; monitor both CPU and GPU temperatures independently of the fan driver. If cooling becomes inadequate or telemetry fails, stop the workload, request firmware AUTO and shut down safely if adequate cooling cannot be confirmed.
>
> Provided **AS IS**, without warranty. Liability is disclaimed to the maximum extent permitted by applicable law. See the [disclaimer](#disclaimer-of-warranty-and-limitation-of-liability). Do not use this software if you do not understand and accept its risks.

> [!WARNING]
> **Review candidate, not a production release.** Tested on one laptop. Source matches the tested Lite.2 checksum. Third-party provenance review remains open (see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)); resolve it before public distribution. No binary, firmware, credentials, DKMS or service installer is included.

## Why this project exists

The tested laptop exposed temperature sensors but lacked writable fan PWM channels through Linux hwmon. This module exposes two independent EC fan channels through standard kernel APIs, without firmware flashing, soldering or direct userspace I/O-port access.

The Lite design deliberately leaves fan profiles and GPU temperature monitoring to the controlling application. There is no `nvidia-smi` polling, Python daemon, API token, custom heartbeat or thermal guard. It follows the hwmon interface discussed with the CoolerControl community; this is not an upstream approval or endorsement.

## Tested hardware

| Item | Observed value |
| --- | --- |
| Manufacturer | MEDION ERAZER |
| Product | Crawler E25 |
| DMI system vendor | `MEDION` |
| DMI product name | `Crawler E25` |
| DMI board name | `NHxxEx` |
| BIOS | `1.07.05RME1` (Insyde) |
| Barebone | Clevo NH55EJQ-M (inferred, not confirmed) |
| CPU | AMD Ryzen 5 5600H |
| GPU | NVIDIA GeForce RTX 3050 Laptop, 4 GB |
| OS | Ubuntu 26.10 |
| Kernel | `7.3.0-15-generic` |
| CoolerControl | 5.2.1 |

An ITE IT5570E-128/CX was suggested by related hardware documentation; the actual EC silicon is not physically confirmed. The module checks all four DMI strings, including BIOS version. A match does not prove identical EC firmware. Other laptops, revisions and kernels are unverified. **Do not bypass the DMI checks.**

## Features and architecture

- Independent CPU and GPU PWM and approximate RPM readout.
- Standard hwmon fan labels, PWM values and modes.
- Kernel `ec_read()` and `ec_transaction()` with serialized driver accesses.
- Read-only by default; manual control is opt-in.
- Attempts firmware AUTO on writable-mode initialization, removal, suspend preparation and reboot. These lifecycle requests are not a thermal watchdog; suspend/resume and reboot paths have not been comprehensively tested.

```mermaid
flowchart TD
    T[Existing CPU and GPU temperature sensors] --> C[CoolerControl profiles]
    C --> H[Linux hwmon: medion_ec]
    H --> K[Kernel module]
    K --> E[ACPI Embedded Controller]
    E --> F1[CPU fan]
    E --> F2[GPU fan]
```

The module itself does not expose a temperature sensor. CoolerControl obtains CPU temperature from the existing CPU sensor (e.g. `k10temp` Tctl) and GPU temperature through its own GPU monitoring (NVML on the tested NVIDIA system).

## hwmon interface

| Attribute | Meaning |
| --- | --- |
| `fan1_input`, `fan2_input` | CPU / GPU RPM (approximate) |
| `fan1_label`, `fan2_label` | CPU Fan / GPU Fan |
| `pwm1`, `pwm2` | EC PWM readout; writable only with `control=1` |
| `pwm1_enable`, `pwm2_enable` | Mode; present only with `control=1` |

| Mode | Meaning |
| --- | --- |
| `0` | Request full speed (PWM 255) |
| `1` | Manual PWM; entering manual from another mode initially requests PWM 255 |
| `2` | Request firmware automatic control |

Manual writes accept **77–255** (about 30.2–100%). They require mode 1; requests outside the range fail with `EINVAL`, and PWM writes outside manual mode fail with `EBUSY`. Zero duty is not supported. The reported mode is the last successfully requested mode, not a separate readback of EC ownership. Raw PWM percentage is `100 × raw / 255`; `sensors` displayed a different scaling during testing. RPM conversion has not been independently calibrated.

## Build and supervised evaluation

See [INSTALL.md](docs/INSTALL.md) for the read-only workflow, optional supervised control and returning to firmware AUTO. Matching kernel headers, a compiler and make are needed. Build from the repository root:

```sh
sha256sum -c SHA256SUMS
make
modinfo ./medion_ec.ko
```

Compilation does not load the module. The exact Lite.2 source was compiled on the tested laptop. No claims are made about other kernels, persistent installation or DKMS.

## CoolerControl configuration and troubleshooting

Use existing CPU Tctl and NVIDIA **GPU Temp** sources for separate CPU and GPU fan profiles. For the tested profiles, setting the minimum to 35% avoided requests below the driver's PWM floor. This is a compatibility setting, **not a universally safe cooling curve**. Actual safe fan duty depends on workload and hardware; no specific curve is certified safe.

| Message | Explanation |
| --- | --- |
| `Speed Profiles not enabled for this device` | Expected if a saved profile is applied while `control=0`; manual control is not exposed. Check module mode before diagnosing further. |
| `Invalid argument (os error 22)` | Observed at 28% (raw PWM 71), below the supported floor. A failed write can leave the preceding duty active. |
| `Device or resource busy (os error 16)` | A PWM write may be attempted outside manual mode, or access may be blocked during lifecycle transitions. Lite.2 has no thermal latch. Investigate persistent errors. |

If the module is changed between read-only and writable modes, restart CoolerControl so it rediscovers the interface. Keep temperature monitoring available and verify both fans respond.

## Hardware validation — 2026-12-26

| Test | Result |
| --- | --- |
| Build on kernel 7.3.0-15-generic | Passed |
| Five consecutive read-only load/unload cycles | Passed; no leftover platform device in these cycles |
| Independent mode 0 / full speed | CPU peak 6933 RPM; GPU peak 5719 RPM |
| Manual mode 1, PWM 255 | Both fans responded |
| Mode 2 / firmware AUTO | Both fans returned to variable firmware speeds |
| CoolerControl, corrected profiles | Both applied successfully; 60/60 samples completed |

Selected samples from the successful 60-second supervised test (PWM percentages truncated):

| Sample | CPU temperature | CPU RPM / duty | GPU RPM / duty |
| --- | ---: | ---: | ---: |
| 1 | 62°C | 6888 / 100% | 5674 / 100% |
| 3 | 60°C | 5061 / 54% | 3630 / 38% |
| 30 | 54°C | 4130 / 52% | 2886 / 38% |
| 60 | 53°C | 4122 / 52% | 2898 / 38% |

GPU accepted its profile but remained at 38% after the initial transition; this does not demonstrate a dynamic GPU-temperature response under load. GPU temperature was not recorded in this terminal trace. No independent protection, failure recovery or thermal safety is established by these results. See [TESTING.md](docs/TESTING.md).

## Source integrity

`medion_ec.c` is byte-for-byte identical to the Lite.2 source reported on the tested laptop:

```text
639fc6f9b6e0ea69033508840a743cfac406b37bdf0a2a84776514f46f8ebc86
```

This package preserves the existing cosmetic literal `\n` in the unload log rather than silently modifying the tested source. The Makefile and documentation are included separately; the original mock test harness is not bundled. See [CHANGELOG.md](CHANGELOG.md).

## Development and acknowledgements

Substantial AI assistance from ChatGPT (OpenAI) was used for implementation, debugging, EC analysis and documentation. The maintainer supplied requirements, hardware observations and physical test results. Human review is needed; AI output may contain errors and uncertain provenance.

Thanks to [Soralith / Fanctl](https://github.com/Soralith/Fanctl), [simopil / clevofan](https://github.com/simopil/clevofan), [CoolerControl contributors](https://gitlab.com/coolercontrol/coolercontrol) (including codifryed), Tsunami and pallaswept of the CoolerControl Discord community, and the [Linux kernel contributors](https://docs.kernel.org/hwmon/sysfs-interface.html).

See [AUTHORS.md](AUTHORS.md), [LICENSING.md](LICENSING.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). This is an independent, unofficial project; no affiliation, manufacturer support, co-authorship, certification or endorsement by these people, communities or vendors is claimed.

## License

GPL-2.0-only for original project contributions, to the extent the maintainer holds the relevant rights. See [LICENSE](LICENSE). The [original Fanctl MIT notice](LICENSES/MIT-Fanctl.txt) is retained. The precise upstream clevofan license/provenance remains unresolved; confirm the applicable rights before public distribution. No third-party source tree, proprietary firmware or binary is included. This license cannot grant rights in third-party material.

## Disclaimer of warranty and limitation of liability

This experimental software is provided **AS IS**, without express or implied warranty, including merchantability, fitness for a particular purpose, reliability, compatibility or non-infringement. To the maximum extent permitted by applicable law, the maintainer, developers and contributors disclaim liability for direct, indirect, incidental or consequential damage arising from installation, modification, distribution, malfunction or use, including overheating, permanent hardware damage, reduced component lifespan, system instability, data loss, repair expenses and financial losses. Nothing here excludes or limits liability where prohibited by applicable law.

**You are responsible for your hardware. Use entirely at your own risk.**
