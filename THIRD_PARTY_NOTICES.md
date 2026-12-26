# Third-party notices and provenance

## Fanctl — Soralith (MIT)

Source: https://github.com/Soralith/Fanctl ; original copyright (c) 2026 Soralith. The previously retained original MIT notice is included in [LICENSES/MIT-Fanctl.txt](LICENSES/MIT-Fanctl.txt). Fanctl was used as a reference for command `0x99`, channel selectors, AUTO selector, CPU registers and RPM conversion constant. No upstream source tree is bundled. Retain the MIT notice for derived material.

## clevofan — simopil (license/provenance unresolved)

Source: https://github.com/simopil/clevofan . Consulted for EC register mapping (especially GPU telemetry) and hwmon design. The previously inspected source declared `MODULE_LICENSE("GPL")`, but no exact GPL version or separate license was established. This is not a license grant. The prior review did not establish the provenance of every line and is not a complete audit. Before public distribution, confirm the applicable license with the upstream maintainer or verify independent origin of potentially protected implementation; replace or obtain permission for any such material. No upstream source tree is bundled.

## Linux and CoolerControl

Linux kernel ACPI/hwmon APIs are used; kernel source/headers are not bundled. See https://docs.kernel.org/hwmon/sysfs-interface.html and https://www.kernel.org/doc/html/latest/process/license-rules.html . CoolerControl (https://gitlab.com/coolercontrol/coolercontrol) is a separate application; no implementation or binaries are included. NVIDIA NVML may be used by that external application, not this module.

## Other materials

Related hardware manuals were consulted, but no proprietary manual, schematic or firmware is included. AI assistance is disclosed in AUTHORS.md. No claim is made that every generated line is free of third-party rights. This package preserves prior notices; upstream licenses have not been freshly audited for this packaging pass.
