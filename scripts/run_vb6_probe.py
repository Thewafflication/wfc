"""Runs a Visual Basic 6 project in the VB6 IDE and waits for its output file.

With --make the project is compiled with `VB6.EXE /make` into the folder
`vb6probe/<project>` of the temporary folder instead, and the executable runs
there (no IDE window, no keyboard; the compile needs elevation only when the
project references an OCX); the file it writes next to itself is copied to the
output path. The folder is the same for every run, so that Windows asks about
its firewall only once for a probe that listens. A folder `clips` next to the
project goes along with the executable.

The probes of evidence/reference write a text file next to the project. This
script opens the project in Visual Basic 6, presses Start With Full Compile
(Ctrl+F5), waits until the program has ended and the file is complete, closes
the IDE without saving, and records the output and its provenance next to each
other. It uses
only the Python standard library (ctypes) and the Windows API.

The IDE needs the desktop: it must be unlocked, and the script takes the
foreground for the minute or so that a probe runs. Do not type meanwhile.

Usage:
    python scripts/run_vb6_probe.py <project.vbp> <output-file> [--timeout 300]
                                    [--vb6 <path to VB6.EXE>]
                                    [--runtime <path to msvbvm60.dll>]
                                    [--component <path to x86 DLL/OCX> ...]
                                    [--make]

Example (generate the project first with scripts/New-SelectCaseProbe.ps1):
    python scripts/run_vb6_probe.py
        evidence/reference/select-case-probe/SelectCaseProbe.vbp
        evidence/reference/select-case-probe/select-case-probe.txt
"""

import argparse
import contextlib
import ctypes
import os
import shutil
import subprocess
import sys
import tempfile
import time
from ctypes import wintypes
from pathlib import Path

from vb6_probe_record import inputs, record_path, write_record

if sys.platform == "win32":
    user32 = ctypes.WinDLL("user32", use_last_error=True)
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)

DEFAULT_VB6 = r"C:\Program Files (x86)\Microsoft Visual Studio\VB98\VB6.EXE"

WM_CLOSE = 0x0010
BM_CLICK = 0x00F5
KEYEVENTF_KEYUP = 0x0002
VK_CONTROL = 0x11
VK_F5 = 0x74
VK_MENU = 0x12
SW_RESTORE = 9

if sys.platform == "win32":
    EnumWindowsProc = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND,
                                        wintypes.LPARAM)


def window_text(hwnd):
    length = user32.GetWindowTextLengthW(hwnd)
    buffer = ctypes.create_unicode_buffer(length + 1)
    user32.GetWindowTextW(hwnd, buffer, length + 1)
    return buffer.value


def class_name(hwnd):
    buffer = ctypes.create_unicode_buffer(256)
    user32.GetClassNameW(hwnd, buffer, 256)
    return buffer.value


def windows_of(pid):
    """The top-level windows of a process: (handle, title, class)."""
    found = []

    def visit(hwnd, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            found.append((hwnd, window_text(hwnd), class_name(hwnd)))
        return True

    user32.EnumWindows(EnumWindowsProc(visit), 0)
    return found


def children_of(hwnd):
    found = []

    def visit(child, _):
        found.append((child, window_text(child), class_name(child)))
        return True

    user32.EnumChildWindows(hwnd, EnumWindowsProc(visit), 0)
    return found


def main_window(pid, project_name):
    """The IDE window: `<project> - Microsoft Visual Basic [mode]`."""
    for hwnd, title, _ in windows_of(pid):
        if (project_name.lower() in title.lower()
                and "Microsoft Visual Basic" in title):
            return hwnd, title
    return None, ""


def to_foreground(hwnd):
    """Brings a window to the front (Windows refuses unless the caller holds
    the foreground: a tap of Alt and a thread attach get round that)."""
    user32.ShowWindow(hwnd, SW_RESTORE)
    user32.keybd_event(VK_MENU, 0, 0, 0)
    user32.keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0)
    foreground = user32.GetForegroundWindow()
    this_thread = kernel32.GetCurrentThreadId()
    other_thread = user32.GetWindowThreadProcessId(foreground, None)
    user32.AttachThreadInput(this_thread, other_thread, True)
    user32.SetForegroundWindow(hwnd)
    user32.BringWindowToTop(hwnd)
    user32.AttachThreadInput(this_thread, other_thread, False)


def press_ctrl_f5():
    user32.keybd_event(VK_CONTROL, 0, 0, 0)
    user32.keybd_event(VK_F5, 0, 0, 0)
    user32.keybd_event(VK_F5, 0, KEYEVENTF_KEYUP, 0)
    user32.keybd_event(VK_CONTROL, 0, KEYEVENTF_KEYUP, 0)


def answer_dialogs(pid, main):
    """Dismisses a dialog of the IDE: `No` to a question about saving, the
    default button otherwise. Returns what it saw."""
    seen = []
    for hwnd, title, cls in windows_of(pid):
        if hwnd == main or cls != "#32770":
            continue
        buttons = [(c, t) for c, t, k in children_of(hwnd) if k == "Button"]
        text = " / ".join(t for _, t, k in children_of(hwnd) if k == "Static")
        seen.append(f"{title}: {text}")
        chosen = None
        for button, label in buttons:
            if label.replace("&", "").lower() in ("no", "don't save"):
                chosen = button
        if chosen is None and buttons:
            chosen = buttons[0][0]
        if chosen is not None:
            user32.SendMessageW(chosen, BM_CLICK, 0, 0)
    return seen


def file_state(path):
    try:
        stat = os.stat(path)
        return stat.st_size, stat.st_mtime
    except OSError:
        return None


def run(project, output, timeout, vb6):
    project = os.path.abspath(project)
    output = os.path.abspath(output)
    if os.path.exists(output):
        os.remove(output)
    name = os.path.splitext(os.path.basename(project))[0]
    process = subprocess.Popen([vb6, project])
    deadline = time.time() + timeout
    main = None
    title = ""
    # Wait for the IDE to load the project.
    while time.time() < deadline:
        main, title = main_window(process.pid, name)
        if main and "[design]" in title:
            break
        answer_dialogs(process.pid, main)
        time.sleep(0.5)
    else:
        process.kill()
        raise SystemExit("the IDE did not open the project in time")
    time.sleep(1.0)
    to_foreground(main)
    time.sleep(0.5)
    press_ctrl_f5()
    # Wait for the program to run and end: the title says [run] and then
    # [design] again, and the output file stops growing.
    saw_run = False
    problems = []
    last = None
    stable_since = None
    while time.time() < deadline:
        main, title = main_window(process.pid, name)
        problems += answer_dialogs(process.pid, main)
        if "[run]" in title:
            saw_run = True
        state = file_state(output)
        if state != last:
            last = state
            stable_since = time.time()
        elif (state is not None and stable_since is not None
              and time.time() - stable_since > 3.0
              and "[design]" in title and (saw_run or state[0] > 0)):
            break
        time.sleep(0.5)
    else:
        process.kill()
        raise SystemExit("the program did not finish in time; seen: "
                         + "; ".join(problems))
    # Close the IDE without saving.
    if main:
        user32.PostMessageW(main, WM_CLOSE, 0, 0)
    for _ in range(40):
        if process.poll() is not None:
            break
        main, _ = main_window(process.pid, name)
        answer_dialogs(process.pid, main)
        time.sleep(0.25)
    if process.poll() is None:
        process.kill()
    if not os.path.exists(output):
        raise SystemExit("the project wrote no output file; seen: "
                         + "; ".join(problems))
    size = os.path.getsize(output)
    print(f"{output}: {size} bytes")
    for line in problems:
        print("dialog:", line)


@contextlib.contextmanager
def probe_folder(name):
    """An empty folder with the same path for every run of the project."""
    folder = os.path.join(tempfile.gettempdir(), "vb6probe", name)
    if os.path.isdir(folder):
        shutil.rmtree(folder)  # fails while another run of the probe is on
    os.makedirs(folder)
    try:
        yield folder
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def run_make(project, output, timeout, vb6):
    """Compiles the project with /make, runs the executable and copies the
    file it wrote (the name of `output`) to `output`."""
    project = os.path.abspath(project)
    output = os.path.abspath(output)
    if os.path.exists(output):
        os.remove(output)
    name = os.path.splitext(os.path.basename(project))[0]
    with probe_folder(name) as folder:
        log = os.path.join(folder, "make.log")
        try:
            subprocess.run([vb6, "/make", project, "/outdir", folder,
                            "/out", log], timeout=timeout, check=False)
        except subprocess.TimeoutExpired:
            raise SystemExit("the compile did not end in time")
        programs = [name for name in os.listdir(folder)
                    if name.lower().endswith(".exe")]
        if len(programs) != 1:
            text = ""
            if os.path.exists(log):
                with open(log, encoding="mbcs", errors="replace") as stream:
                    text = stream.read().strip()
            raise SystemExit("the compile made no program: " + text)
        clips = os.path.join(os.path.dirname(project), "clips")
        if os.path.isdir(clips):
            shutil.copytree(clips, os.path.join(folder, "clips"))
        try:
            subprocess.run([os.path.join(folder, programs[0])], cwd=folder,
                           timeout=timeout, check=False)
        except subprocess.TimeoutExpired:
            raise SystemExit("the program did not finish in time")
        written = os.path.join(folder, os.path.basename(output))
        if not os.path.exists(written):
            raise SystemExit("the program wrote no " +
                             os.path.basename(output))
        shutil.copyfile(written, output)
    print(f"{output}: {os.path.getsize(output)} bytes")


def capture(project, output, timeout, vb6, runtime, components, make=False):
    project, vb6, runtime, *components = (
        path.resolve(strict=True)
        for path in (project, vb6, runtime, *components)
    )
    protected = [project, vb6, runtime, *components]
    sidecar = record_path(output)
    for destination in (output, sidecar):
        if any(destination.resolve() == path.resolve() for path in protected):
            raise ValueError("an output path would overwrite a probe input")
        if destination.exists() and any(
            destination.samefile(path) for path in protected
        ):
            raise ValueError("an output file aliases a probe input")
    environment = inputs(project, vb6, runtime, components)
    # A failed rerun must not leave a previous capture's provenance in place.
    sidecar.unlink(missing_ok=True)
    (run_make if make else run)(str(project), str(output), timeout, str(vb6))
    if environment != inputs(project, vb6, runtime, components):
        raise ValueError("probe inputs or settings changed during the run")
    mode = "vb6-make-compile" if make else "vb6-ide-full-compile"
    print(f"provenance: {write_record(output, environment, mode)}")


def default_runtime():
    windows = Path(os.environ["SystemRoot"])
    wow64 = windows / "SysWOW64"
    return (wow64 if wow64.is_dir() else windows / "System32") / "msvbvm60.dll"


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("project", help="the .vbp to run")
    parser.add_argument("output", help="the file the project writes")
    parser.add_argument("--timeout", type=int, default=300)
    parser.add_argument("--vb6", default=DEFAULT_VB6)
    parser.add_argument(
        "--runtime", type=Path, help="the reference x86 msvbvm60.dll"
    )
    parser.add_argument("--component", type=Path, action="append", default=[],
                        help="another x86 reference binary; may be repeated")
    parser.add_argument("--make", action="store_true",
                        help="compile with /make and run the program")
    arguments = parser.parse_args()
    if sys.platform != "win32":
        raise SystemExit("Windows only")
    try:
        capture(Path(arguments.project), Path(arguments.output),
                arguments.timeout,
                Path(arguments.vb6), arguments.runtime or default_runtime(),
                arguments.component, arguments.make)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"probe provenance: {exc}\n")


if __name__ == "__main__":
    main()
