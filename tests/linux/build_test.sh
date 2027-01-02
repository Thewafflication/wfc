#!/bin/sh
# Programs `wfc build` makes for Linux (ADR-0016): they run on their own, from
# another folder and without the sources; what Linux cannot have is refused or
# warned of. Usage: build_test.sh <wfc> <scratch folder> <linux-x64|linux-arm64>
set -u
wfc=$1
work=$2
target=$3
failed=0
fail() {
    echo "FAIL: $*"
    failed=1
}
# expect <what> <text> <file>
expect() {
    grep -qF -- "$2" "$3" || {
        fail "$1: no '$2' in:"
        cat "$3"
    }
}

rm -rf "$work"
mkdir -p "$work/source/Data" "$work/elsewhere"
cd "$work/source" || exit 1
cat >main.bas <<'VB'
Attribute VB_Name = "Program"
Option Explicit
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Private Declare Function CreateCompatibleDC _
    Lib "gdi32" (ByVal hdc As Long) As Long
Sub Main()
    Dim text As String, item As Object
    Sleep 1
    Open App.Path & "\OUT.txt" For Output As #1
    Print #1, "written"
    Close #1
    Open App.Path & "\out.TXT" For Input As #1
    Line Input #1, text
    Close #1
    Print "file "; text; " "; Dir(App.Path & "\*.txt")
    Print "args "; Command$
    On Error Resume Next
    Set item = CreateObject("Excel.Application")
    Print "object"; Err.Number
    Err.Clear
    CreateCompatibleDC 0
    Print "routine"; Err.Number
    Err.Clear
    Open "C:\none\x.txt" For Output As #1
    Print "drive"; Err.Number
End Sub
VB
# The project spells the file another way than the disk does.
printf 'Type=Exe\r\nModule=Program; MAIN.BAS\r\nStartup="Sub Main"\r\n' >p.vbp

check_program() {
    cp "$work/$1" "$work/elsewhere/$1" || return
    mv "$work/source" "$work/hidden"
    (cd / && "$work/elsewhere/$1" one 'two words') >"$work/$1.txt" 2>&1 ||
        fail "$1 ended with $?"
    mv "$work/hidden" "$work/source"
    expect "$1" 'file written OUT.txt' "$work/$1.txt"
    expect "$1" 'args one "two words"' "$work/$1.txt"
    expect "$1" 'object 429' "$work/$1.txt"
    expect "$1" 'routine 53' "$work/$1.txt"
    expect "$1" 'drive 76' "$work/$1.txt"
    rm -f "$work/elsewhere/OUT.txt"
}

"$wfc" build p.vbp -o "$work/compiled" >"$work/log" 2>&1 || {
    fail "build ended with $?"
    cat "$work/log"
}
expect warning 'main.bas:4: CreateCompatibleDC of gdi32' "$work/log"
expect warning 'CreateObject("Excel.Application")' "$work/log"
check_program compiled
"$wfc" build p.vbp -o "$work/named" --target "$target" --interpret \
    >"$work/log" 2>&1 || {
    fail "build --target $target ended with $?"
    cat "$work/log"
}
check_program named

# refused <text> <arguments of wfc...>: exit status 3 and the reason.
refused() {
    text=$1
    shift
    "$wfc" "$@" >"$work/log" 2>&1
    code=$?
    [ "$code" = 3 ] || fail "wfc $* ended with $code, not 3"
    expect "wfc $*" "$text" "$work/log"
}
printf 'Type=OleDll\r\nModule=Program; main.bas\r\n' >dll.vbp
refused 'Windows COM server' build dll.vbp -o "$work/dll"
printf 'Type=Exe\r\nObject={0}#1.0#0; Other.OCX\r\n' >ocx.vbp
printf 'Module=Program; main.bas\r\n' >>ocx.vbp
refused 'other.ocx, which exists for Windows only' build ocx.vbp -o "$work/ocx"
refused '--link static' build p.vbp -o "$work/x" --link dynamic
saved_display=${DISPLAY-}
DISPLAY=
export DISPLAY
printf 'Type=Exe\r\nForm=f.frm\r\nStartup="F"\r\n' >f.vbp
printf 'VERSION 5.00\r\nBegin VB.Form F\r\nEnd\r\n' >f.frm
printf 'Attribute VB_Name = "F"\r\n' >>f.frm
refused 'the forms need a display' f.vbp --gui
# Without forms the program runs; only a dialog of it needs the display.
printf 'Sub Main()\r\nDebug.Print "no forms"\r\nEnd Sub\r\n' >n.bas
"$wfc" --interpret n.bas --gui >"$work/log" 2>&1 || fail 'no forms, no display'
expect 'no forms' 'no forms' "$work/log"
printf 'Sub Main()\r\nMsgBox "x"\r\nEnd Sub\r\n' >m.bas
refused 'a window cannot be shown' --interpret m.bas --gui
DISPLAY=$saved_display
printf 'Type=Exe\r\nForm=ole.frm\r\nStartup="Form1"\r\n' >ole.vbp
printf 'VERSION 5.00\r\nBegin VB.Form Form1\r\n' >ole.frm
printf '   Begin VB.OLE Ole1\r\n' >>ole.frm
printf '   End\r\nEnd\r\nAttribute VB_Name = "Form1"\r\n' >>ole.frm
refused 'does not draw VB.OLE on Linux yet' \
    build ole.vbp -o "$work/ole"
# The debugger of machine code (ADR-0013); tests/debugger has its cases.
printf 'Sub Main()\r\nPrint "one"\r\nPrint "two"\r\nEnd Sub\r\n' \
    >d.bas
printf 'break 3\nrun\nbt\nquit\n' | "$wfc" debug --native d.bas \
    >"$work/log" 2>&1 || fail "debug --native ended with $?"
expect 'debug --native' 'Breakpoint 1, d.Main () at d.bas:3' "$work/log"
expect 'debug --native' '#0  d.Main () at d.bas:3' "$work/log"
# An AppImage: any ELF program can stand for its runtime here, with a warning.
printf 'Type=Exe\r\nModule=Program; main.bas\r\nTitle="My \\ App"\r\n' >app.vbp
mkdir "$work/runtime"
cp "$wfc" "$work/runtime/wfc"
refused_code=0
"$wfc" build app.vbp -o "$work/app" --target "$target" --appimage \
    --runtime "$work/runtime" >"$work/log" 2>&1 || refused_code=$?
[ "$refused_code" = 1 ] || fail "no runtime: ended with $refused_code"
expect 'no runtime' 'SHA-256' "$work/log"
[ ! -e "$work/app" ] || fail 'no runtime, and yet a program'
"$wfc" build app.vbp -o "$work/app" --target x64 --appimage \
    >"$work/log" 2>&1 && fail '--appimage for Windows'
cp "$(command -v sh)" "$work/runtime/appimage-runtime"
"$wfc" build app.vbp -o "$work/My App.AppImage" --target "$target" --appimage \
    --runtime "$work/runtime" >"$work/log" 2>&1 || fail 'no AppImage was made'
expect 'another runtime' 'not the AppImage runtime' "$work/log"
[ -x "$work/My App.AppImage" ] || fail 'the AppImage is not executable'
if command -v unsquashfs >/dev/null; then
    offset=$(wc -c <"$work/runtime/appimage-runtime")
    tail -c "+$((offset + 1))" "$work/My App.AppImage" >"$work/squashfs"
    unsquashfs -n -d "$work/image" "$work/squashfs" >"$work/log" 2>&1 ||
        fail "the picture cannot be read: $(cat "$work/log")"
    expect 'desktop entry' 'Name=My \\ App' "$work/image/My_App.desktop"
    (cd / && "$work/image/AppRun" one) >"$work/log" 2>&1 ||
        fail "the program of the AppImage ended with $?"
    expect 'AppImage' 'args one' "$work/log"
fi
# The real runtime, when the caller has it.
if [ -n "${WFC_TEST_APPIMAGE_RUNTIME:-}" ]; then
    cp "$WFC_TEST_APPIMAGE_RUNTIME" "$work/runtime/appimage-runtime"
    "$wfc" build app.vbp -o "$work/real.AppImage" --target "$target" \
        --appimage --runtime "$work/runtime" >"$work/log" 2>&1 ||
        fail 'no AppImage with the real runtime'
    ! grep -q 'not the AppImage runtime' "$work/log" ||
        fail "the pinned runtime: $(cat "$work/log")"
    (cd / && APPIMAGE_EXTRACT_AND_RUN=1 "$work/real.AppImage" one) \
        >"$work/log" 2>&1 || fail "the AppImage ended with $?"
    expect 'real AppImage' 'args one' "$work/log"
fi
for made in "$work/dll" "$work/ocx"; do
    [ ! -e "$made" ] || fail 'a refused program was made'
done
exit $failed
