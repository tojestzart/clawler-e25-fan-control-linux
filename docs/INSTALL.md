# Build and supervised evaluation

Read the README warning first. Only the exact recorded hardware/BIOS and kernel have been evaluated. Do not install persistently, enable at boot or run unattended. This driver has no independent temperature protection. Keep both CPU and GPU temperature monitoring available. Close games and benchmarks.

From the repository root, on a machine with matching kernel headers:

```sh
sha256sum -c SHA256SUMS
make
modinfo ./medion_ec.ko
```

Check for an existing `medion_ec` module and stop any previous watchdog before loading. Do not blindly replace another driver or force module removal. On a clean system with no conflicting module:

```sh
sudo insmod ./medion_ec.ko control=0
cat /sys/module/medion_ec/version
cat /sys/module/medion_ec/parameters/control
sensors 'medion_ec-*'
```

Expected version `0.5.0-lite.2`, parameter `N`. Read-only mode issues no fan-setting commands. Locate hwmon by name, never assume its index:

```sh
for h in /sys/class/hwmon/hwmon*; do
    [ "$(cat "$h/name")" = medion_ec ] && echo "$h"
done
```

For supervised writable evaluation only, with the read-only module loaded, old watchdog inactive, and no competing fan-control program:

```sh
sudo systemctl stop coolercontrold
sudo rmmod medion_ec && sudo insmod ./medion_ec.ko control=1
sudo systemctl start coolercontrold
```

Check every command succeeded, verify `control=Y`, confirm both profiles and observe real temperatures and fan RPM continuously. If loading fails, keep firmware control; do not force the module. Restart the application as appropriate. Do not assume manual control remains safe if an application freezes.

## End evaluation / request firmware AUTO

Stop CoolerControl before changing modes, then request AUTO on both fans. Run in bash:

```bash
sudo bash <<'EOF'
set -eu
systemctl stop coolercontrold
H=""
for h in /sys/class/hwmon/hwmon*; do
    if [ "$(cat "$h/name")" = medion_ec ]; then H="$h"; break; fi
done
: "${H:?Missing medion_ec}"
if [ -e "$H/pwm1_enable" ]; then
    echo 2 > "$H/pwm1_enable"
    echo 2 > "$H/pwm2_enable"
    cat "$H/pwm1_enable" "$H/pwm2_enable"
fi
rmmod medion_ec
EOF
```

If either AUTO request fails, do not assume recovery: stop workloads and shut down safely if normal cooling cannot be verified. The module also attempts AUTO during removal if loaded with writes enabled. Its tracked mode is not hardware ownership readback. Restart CoolerControl if desired for other sensors. For read-only monitoring, reload with `control=0` and restart CoolerControl; saved speed profiles can produce expected read-only errors. No persistent installation or DKMS is provided.
