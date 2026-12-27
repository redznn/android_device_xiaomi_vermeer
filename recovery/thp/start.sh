#!/system/bin/sh
set -eu
base=/system/etc/vermeer-thp
work=/tmp/vthp
mkdir -p "$work"
exec >>"$work/start.log" 2>&1
echo "Starting vermeer THP recovery host"
ready() {
    [ -c /dev/xiaomi-touch ] || return 1
    for f in /sys/class/input/event*/device/name; do
        [ -r "$f" ] || continue
        if [ "$(cat "$f")" = goodix_ts ]; then return 0; fi
    done
    return 1
}
n=0
while ! ready; do
    if [ "$n" -ge 30 ]; then
        echo "Goodix input or /dev/xiaomi-touch did not appear"
        exit 1
    fi
    n=$((n + 1))
    sleep 1
done
sleep 1
for f in libtouchreport.so libtouchsensor.so libtensorflowlite_touch_c.so vermeer_thp_config.ini; do
    cp "$base/$f" "$work/$f"
done
mkdir -p "$work/logs"
cd "$work"
export LD_LIBRARY_PATH="$work${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
echo "THP before launch:"
cat /sys/class/touch/touch_dev/enable_touch_raw 2>/dev/null || true
exec /system/bin/vermeer_thp_recovery
