// SPDX-License-Identifier: GPL-2.0-only
// Experimental MEDION Crawler E25. See LICENSES/MIT-Fanctl.txt and AUTHORS.md.
#include <linux/module.h>
#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/hwmon.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/reboot.h>
#include <linux/suspend.h>

static bool control;
module_param(control, bool, 0444);
MODULE_PARM_DESC(control, "Enable experimental fan writes without thermal watchdog");

static struct platform_device *pdev;
static struct device *hwmon_dev;
static DEFINE_MUTEX(medion_lock);

/* Protocol and control logic. Tests exercise this block with a fake EC. */
enum fan_mode {
	FAN_FULL = 0,
	FAN_MANUAL = 1,
	FAN_AUTO = 2,
};

enum ec_protocol {
	EC_SET_FAN = 0x99,
	EC_AUTO = 0xff,
	EC_CPU = 0x01,
	EC_GPU = 0x02,
	PWM_MIN = 77,
	PWM_MAX = 255,
	TACH_RETRIES = 3,
	RPM_FACTOR = 2156220,
};

struct fan_desc {
	const char *label;
	u8 id, pwm, tach_hi, tach_lo;
};

static const struct fan_desc fans[] = {
	{ "CPU Fan", EC_CPU, 0xce, 0xd0, 0xd1 },
	/* GPU telemetry inferred on this board, see docs/EC-PROTOCOL.md */
	{ "GPU Fan", EC_GPU, 0xcf, 0xd2, 0xd3 },
};

static enum fan_mode modes[ARRAY_SIZE(fans)];
static bool blocked;

static bool valid_channel(int ch)
{
	return ch >= 0 && ch < (int)ARRAY_SIZE(fans);
}

/* Caller holds medion_lock. Mode tracks the last successful request. */
static int send_fan(int ch, enum fan_mode mode, u8 duty)
{
	u8 id = fans[ch].id;
	u8 data[] = { id, duty };
	int ret;

	if (mode == FAN_AUTO) {
		data[0] = EC_AUTO;
		data[1] = id;
	}
	ret = ec_transaction(EC_SET_FAN, data, sizeof(data), NULL, 0);
	if (!ret)
		modes[ch] = mode;
	return ret;
}

static int auto_all(void)
{
	int ch, ret, first = 0;

	for (ch = 0; ch < (int)ARRAY_SIZE(fans); ch++) {
		ret = send_fan(ch, FAN_AUTO, 0);
		if (ret && !first)
			first = ret;
	}
	return first;
}

static int set_fan(int ch, u32 attr, long val)
{
	if (!valid_channel(ch))
		return -EINVAL;
	if (!control)
		return -EROFS;
	if (blocked)
		return -EBUSY;
	if (attr == hwmon_pwm_input) {
		if (val < PWM_MIN || val > PWM_MAX)
			return -EINVAL;
		if (modes[ch] != FAN_MANUAL)
			return -EBUSY;
		return send_fan(ch, FAN_MANUAL, val);
	}
	if (attr != hwmon_pwm_enable)
		return -EOPNOTSUPP;

	switch (val) {
	case FAN_FULL:
		return send_fan(ch, FAN_FULL, PWM_MAX);
	case FAN_MANUAL:
		if (modes[ch] == FAN_MANUAL)
			return 0;
		return send_fan(ch, FAN_MANUAL, PWM_MAX);
	case FAN_AUTO:
		return send_fan(ch, FAN_AUTO, 0);
	default:
		return -EINVAL;
	}
}

static int read_rpm(const struct fan_desc *fan, long *val)
{
	u8 hi, lo, check;
	unsigned int ticks;
	int i, ret;

	for (i = 0; i < TACH_RETRIES; i++) {
		ret = ec_read(fan->tach_hi, &hi);
		if (ret)
			return ret;
		ret = ec_read(fan->tach_lo, &lo);
		if (ret)
			return ret;
		ret = ec_read(fan->tach_hi, &check);
		if (ret)
			return ret;
		if (hi != check)
			continue;
		ticks = (hi << 8) | lo;
		if (!ticks || ticks == 0xffff)
			return -ENODATA;
		*val = RPM_FACTOR / ticks;
		return 0;
	}
	return -EAGAIN;
}
/* End of testable protocol block. */

static umode_t medion_visible(const void *data, enum hwmon_sensor_types type,
			      u32 attr, int ch)
{
	if (!valid_channel(ch))
		return 0;
	if (type == hwmon_fan &&
	    (attr == hwmon_fan_input || attr == hwmon_fan_label))
		return 0444;
	if (type != hwmon_pwm)
		return 0;
	if (attr == hwmon_pwm_input)
		return control ? 0644 : 0444;
	if (attr == hwmon_pwm_enable && control)
		return 0644;
	return 0;
}

static int medion_read(struct device *dev, enum hwmon_sensor_types type,
		       u32 attr, int ch, long *val)
{
	u8 duty;
	int ret = -EOPNOTSUPP;

	if (!valid_channel(ch))
		return -EINVAL;
	mutex_lock(&medion_lock);
	if (blocked) {
		ret = -EBUSY;
	} else if (type == hwmon_fan && attr == hwmon_fan_input) {
		ret = read_rpm(&fans[ch], val);
	} else if (type == hwmon_pwm && attr == hwmon_pwm_input) {
		ret = ec_read(fans[ch].pwm, &duty);
		if (!ret)
			*val = duty;
	} else if (control && type == hwmon_pwm && attr == hwmon_pwm_enable) {
		*val = modes[ch];
		ret = 0;
	}
	mutex_unlock(&medion_lock);
	return ret;
}

static int medion_write(struct device *dev, enum hwmon_sensor_types type,
			u32 attr, int ch, long val)
{
	int ret;

	if (type != hwmon_pwm)
		return -EOPNOTSUPP;
	mutex_lock(&medion_lock);
	ret = set_fan(ch, attr, val);
	mutex_unlock(&medion_lock);
	return ret;
}

static int medion_read_string(struct device *dev, enum hwmon_sensor_types type,
			      u32 attr, int ch, const char **str)
{
	if (!valid_channel(ch) || type != hwmon_fan || attr != hwmon_fan_label)
		return -EOPNOTSUPP;
	*str = fans[ch].label;
	return 0;
}
static const struct hwmon_ops medion_ops = {
	.is_visible = medion_visible,
	.read = medion_read,
	.write = medion_write,
	.read_string = medion_read_string,
};

static const struct hwmon_channel_info *medion_info[] = {
	HWMON_CHANNEL_INFO(fan,
		HWMON_F_INPUT | HWMON_F_LABEL,
		HWMON_F_INPUT | HWMON_F_LABEL),
	HWMON_CHANNEL_INFO(pwm,
		HWMON_PWM_INPUT | HWMON_PWM_ENABLE,
		HWMON_PWM_INPUT | HWMON_PWM_ENABLE),
	NULL
};

static const struct hwmon_chip_info medion_chip = {
	.ops = &medion_ops,
	.info = medion_info,
};

static int quiesce(void)
{
	int ret = 0;

	mutex_lock(&medion_lock);
	blocked = true;
	if (control)
		ret = auto_all();
	mutex_unlock(&medion_lock);
	if (ret)
		pr_err("medion_ec: firmware AUTO request failed (%d)\n", ret);
	return ret;
}

static int medion_pm_event(struct notifier_block *nb, unsigned long event, void *p)
{
	int ret;

	switch (event) {
	case PM_SUSPEND_PREPARE:
	case PM_HIBERNATION_PREPARE:
	case PM_RESTORE_PREPARE:
		ret = quiesce();
		if (!ret)
			return NOTIFY_OK;
		break;
	case PM_POST_SUSPEND:
	case PM_POST_HIBERNATION:
	case PM_POST_RESTORE:
		ret = 0;
		break;
	default:
		return NOTIFY_DONE;
	}
	mutex_lock(&medion_lock);
	blocked = false;
	mutex_unlock(&medion_lock);
	return notifier_from_errno(ret);
}

static int medion_reboot(struct notifier_block *nb, unsigned long event, void *p)
{
	quiesce();
	return NOTIFY_DONE;
}

static struct notifier_block pm_nb = { .notifier_call = medion_pm_event };
static struct notifier_block reboot_nb = { .notifier_call = medion_reboot };

static int __init medion_init(void)
{
	int ret;

	if (!dmi_match(DMI_SYS_VENDOR, "MEDION") ||
	    !dmi_match(DMI_PRODUCT_NAME, "Crawler E25") ||
	    !dmi_match(DMI_BOARD_NAME, "NHxxEx") ||
	    !dmi_match(DMI_BIOS_VERSION, "1.07.05RME1"))
		return -ENODEV;

	pdev = platform_device_register_simple("medion_ec", -1, NULL, 0);
	if (IS_ERR(pdev))
		return PTR_ERR(pdev);

	if (control) {
		pr_warn("medion_ec: experimental control without thermal watchdog\n");
		mutex_lock(&medion_lock);
		ret = auto_all();
		mutex_unlock(&medion_lock);
		if (ret)
			goto unregister_device;
	}
	ret = register_pm_notifier(&pm_nb);
	if (ret)
		goto unregister_device;
	ret = register_reboot_notifier(&reboot_nb);
	if (ret)
		goto unregister_pm;
	hwmon_dev = hwmon_device_register_with_info(&pdev->dev, "medion_ec",
						    NULL, &medion_chip, NULL);
	if (!IS_ERR(hwmon_dev))
		return 0;

	ret = PTR_ERR(hwmon_dev);
	unregister_reboot_notifier(&reboot_nb);
unregister_pm:
	unregister_pm_notifier(&pm_nb);
unregister_device:
	platform_device_unregister(pdev);
	return ret;
}

static void __exit medion_exit(void)
{
    hwmon_device_unregister(hwmon_dev);
    unregister_reboot_notifier(&reboot_nb);
    unregister_pm_notifier(&pm_nb);
    quiesce();
    platform_device_unregister(pdev);
    pr_info("medion_ec: successfully unloaded\\n");
}

module_init(medion_init);
module_exit(medion_exit);
MODULE_LICENSE("GPL");
MODULE_VERSION("0.5.0-lite.2");
MODULE_DESCRIPTION("Experimental MEDION Crawler E25 EC hwmon");
