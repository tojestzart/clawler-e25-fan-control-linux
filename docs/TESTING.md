# Validation record

Hardware tests were performed by the maintainer on 2026-12-26 on the MEDION Crawler E25 with BIOS 1.07.05RME1 and kernel 7.3.0-15-generic. Source SHA-256 is listed in README. This archive was assembled from the matching source transcript; the packaged source was not independently hardware-tested again.

- Lite.1 initially left a platform device registered after unloading, causing duplicate sysfs registration and EEXIST. Lite.2 explicitly unregisters the platform device. Five consecutive read-only load/unload cycles subsequently passed.
- Independent mode 0 reached CPU 6933 RPM and GPU 5719 RPM. Mode 1 with PWM 255 reached about 6910/5689 RPM. Mode 2 returned both fans to variable firmware speeds. Observed mode values are driver-tracked.
- A first CoolerControl run rejected GPU duty 28% / raw 71 with EINVAL; GPU stayed at PWM 255. After correcting the minimum profile setting to 35%, both profiles applied successfully and all 60 samples completed without reported EINVAL/EBUSY. CPU temperature went from 62°C to 53°C; final CPU/GPU PWM percentages were 52/38 and RPM 4122/2898. GPU duty remained steady after the initial change, so dynamic response to GPU temperature was not established.
- After test cleanup, the module returned to read-only mode. CoolerControl's saved speed profiles produced expected "Speed Profiles not enabled for this device" errors on subsequent discovery.
- The maintainer subsequently loaded Lite.2 with `control=1` and both channels reported manual control.

Not established: safe heavy-load curves; independent GPU temperature protection; firmware override of manual PWM; application crash/freeze recovery; sensor and EC failure behavior; comprehensive suspend/resume and reboot tests; other hardware or kernels. No thermal safety claim or certification.

The historical mock EC tests are not included in this archive. Tests of Lite.3 and the earlier watchdog beta are deliberately excluded as evidence for Lite.2.
