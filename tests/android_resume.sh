#!/usr/bin/env bash
# Run with an unlocked test device and the page under test already visible.
set -euo pipefail
serial=${1:?supply an adb serial}
package=${2:?supply the foreground app package}
case "$package" in
    org.ninjaro.chess_tales|org.ninjaro.kcuckoounter|org.ninjaro.yodau) ;;
    *) echo "Unexpected package" >&2; exit 2 ;;
esac

device() { "${ADB:-adb}" -s "$serial" "$@"; }
focused() {
    device shell dumpsys window | grep -F 'mCurrentFocus=Window{' | grep -F " $package/" >/dev/null
}

pid=$(device shell pidof "$package")
[[ $pid =~ ^[0-9]+$ ]]
since=$(device shell date '+%s.%3N')
for delay in 2 0.4 2 0.4; do
    focused || { echo "Test app lost focus before Home" >&2; exit 1; }
    device shell input keyevent KEYCODE_HOME
    sleep "$delay"
    if focused; then
        echo "Home did not background the test app" >&2
        exit 1
    fi
    device shell am start -W -n "$package/org.qtproject.qt.android.bindings.QtActivity" >/dev/null
    sleep 2
    focused && [[ $(device shell pidof "$package") == "$pid" ]] || {
        echo "App restarted or failed to regain focus" >&2
        exit 1
    }
done

# Do not clear the device log or include messages from other processes.
messages=$(device logcat -d --pid="$pid" -T "$since")
errors='eglSwapBuffers failed|no current context|no EGLSurface|QRhiGles2: Failed to make context current|EGL_BAD_SURFACE|Fatal signal'
if grep -Ei "$errors" <<<"$messages"; then
    exit 1
fi
echo "$package returned four times with the same process and no detected EGL failures."
