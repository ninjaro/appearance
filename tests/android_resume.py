"""Check an unlocked Android test device with the target page already visible."""

import argparse
import os
import re
import subprocess
import time


def check_resume(serial, package):
    def device(*args):
        return subprocess.check_output(
            [os.environ.get('ADB', 'adb'), '-s', serial, *args], text=True
        ).strip()

    def focused():
        return any('mCurrentFocus=Window{' in line and f' {package}/' in line
                   for line in device('shell', 'dumpsys', 'window').splitlines())

    pid = device('shell', 'pidof', package)
    if not re.fullmatch('[0-9]+', pid):
        raise SystemExit('Expected one running process')
    since = device('shell', 'date', '+%s.%3N')
    for delay in (2, 0.4, 2, 0.4):
        if not focused():
            raise SystemExit('Test app lost focus before Home')
        device('shell', 'input', 'keyevent', 'KEYCODE_HOME')
        time.sleep(delay)
        if focused():
            raise SystemExit('Home did not background the test app')
        device('shell', 'am', 'start', '-W', '-n', f'{package}/org.qtproject.qt.android.bindings.QtActivity')
        time.sleep(2)
        if not focused() or device('shell', 'pidof', package) != pid:
            raise SystemExit('App restarted or failed to regain focus')

    # Do not clear the device log or include messages from other processes.
    messages = device('logcat', '-d', f'--pid={pid}', '-T', since)
    errors = ('eglSwapBuffers failed|no current context|no EGLSurface|'
              'QRhiGles2: Failed to make context current|EGL_BAD_SURFACE|Fatal signal')
    if re.search(errors, messages, re.IGNORECASE):
        raise SystemExit('EGL or process failure detected')
    print(f'{package} returned four times with the same process and no detected EGL failures.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('serial')
    parser.add_argument('package', choices=('org.ninjaro.chess_tales', 'org.ninjaro.kcuckoounter', 'org.ninjaro.yodau'))
    args = parser.parse_args()
    check_resume(args.serial, args.package)
