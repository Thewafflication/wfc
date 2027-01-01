#!/bin/sh
# Forms in windows on an X server (REQ-0335): interpreted and as a program.
# usage: window_test.sh <wfc> <work folder>
# It runs in Xvfb, else on the X server there is, else it is skipped (77).
wfc=$1
work=$2

# The server of the test itself comes first: a window manager of a desktop may
# give the windows other sizes.
if [ -z "${WFC_TEST_DISPLAY-}" ] && command -v xvfb-run >/dev/null; then
    export WFC_TEST_DISPLAY=1
    # It must not reset between two programs: the next one could not connect.
    exec xvfb-run -a -s '-screen 0 1280x1024x24 -noreset' sh "$0" "$wfc" "$work"
fi
if [ -z "${DISPLAY-}" ]; then
    [ -z "${CI-}" ] || {
        echo 'FAIL: CI has no X server'
        exit 1
    }
    echo 'no X server and no xvfb-run: skipped'
    exit 77
fi

fail() {
    echo "FAIL: $*"
    exit 1
}
rm -rf "$work"
mkdir -p "$work" && cd "$work" || exit 1

printf 'Type=Exe\r\nForm=main.frm\r\nStartup="Form1"\r\n' >p.vbp
sed 's/$/\r/' >main.frm <<'END_OF_FORM'
VERSION 5.00
Begin VB.Form Form1
   AutoRedraw      =   -1  'True
   Caption         =   "Window test"
   ClientHeight    =   3000
   ClientWidth     =   4500
   ScaleHeight     =   3000
   ScaleWidth      =   4500
   Begin VB.TextBox Text1
      BorderStyle     =   0  'None
      Height          =   300
      Left            =   1500
      Text            =   "abc"
      Top             =   1500
      Width           =   1500
   End
   Begin VB.CommandButton Command1
      Caption         =   "&Go"
      Height          =   375
      Left            =   1500
      Top             =   2000
      Width           =   1500
   End
   Begin VB.Timer Timer1
      Interval        =   50
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "Form1"
Option Explicit
Private steps As Long
Private Sub Say(ByVal Text As String)
    Open App.Path & "/out.txt" For Append As #1
    Print #1, Text
    Close #1
End Sub
Private Sub Form_Load()
    Line (0, 0)-(600, 600), vbRed, BF
    Say "load " & Point(300, 300)
End Sub
Private Sub Command1_Click()
    Say "click"
End Sub
Private Sub Timer1_Timer()
    steps = steps + 1
    Select Case steps
    Case 1
        Say "size " & ScaleWidth & " " & ScaleHeight & " " & Visible
        Text1.SelStart = 1
        Text1.SelLength = 1
        Say "selected " & Text1.SelText
        Command1.Value = True
    Case 2
        Move Left, Top, Width + 1500, Height
        Say "wider " & ScaleWidth
    Case 3
        Unload Me
    End Select
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Say "unload"
End Sub
END_OF_FORM
cat >expected <<'END_OF_TEXT'
load 255
size 4500 3000 True
selected b
click
wider 6000
unload
END_OF_TEXT

run() {
    rm -f out.txt
    timeout 30 "$@" >log 2>&1
    code=$?
    [ "$code" = 0 ] || {
        cat log
        fail "$* ended with $code"
    }
    tr -d '\r' <out.txt | diff expected - || fail "$*: another result"
}
run "$wfc" --interpret p.vbp --gui
"$wfc" build p.vbp -o app >log 2>&1 || {
    cat log
    fail 'wfc build'
}
run ./app

# An MDI form with a child full of common controls.
rm -rf mdi && mkdir mdi && cd mdi || exit 1
tree='{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.1#0'
dates='{86CF1D34-0C5F-11D2-A9FC-0000F8754DA1}#2.0#0'
{
    printf 'Type=Exe\r\nObject=%s; MSCOMCTL.OCX\r\n' "$tree"
    printf 'Object=%s; MSCOMCT2.OCX\r\n' "$dates"
    printf 'Form=main.frm\r\nForm=child.frm\r\nStartup="Main"\r\n'
} >m.vbp
sed 's/$/\r/' >main.frm <<'END_OF_FORM'
VERSION 5.00
Begin VB.MDIForm Main
   Caption         =   "MDI test"
   ClientHeight    =   4500
   ClientWidth     =   7500
   Begin VB.Menu mnuWindow
      Caption         =   "&Window"
      WindowList      =   -1  'True
   End
End
Attribute VB_Name = "Main"
Option Explicit
Private Sub MDIForm_Load()
    Child.Show
End Sub
END_OF_FORM
{
    printf 'VERSION 5.00\r\n'
    printf 'Object = "%s"; "MSCOMCTL.OCX"\r\n' "$tree"
    printf 'Object = "%s"; "MSCOMCT2.OCX"\r\n' "$dates"
} >child.frm
sed 's/$/\r/' >>child.frm <<'END_OF_FORM'
Begin VB.Form Child
   Caption         =   "Child"
   ClientHeight    =   3000
   ClientWidth     =   6000
   MDIChild        =   -1  'True
   Begin MSComctlLib.TreeView Tree
      Height          =   1500
      Left            =   0
      Top             =   0
      Width           =   2000
   End
   Begin MSComctlLib.Slider Slider1
      Height          =   500
      Left            =   0
      Top             =   1600
      Width           =   2000
   End
   Begin MSComCtl2.MonthView Month1
      Height          =   2370
      Left            =   2200
      Top             =   0
      Width           =   2700
   End
   Begin VB.Timer Timer1
      Interval        =   50
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "Child"
Option Explicit
Private steps As Long
Private paints As Long
Private Sub Say(ByVal Text As String)
    Open App.Path & "/out.txt" For Append As #1
    Print #1, Text
    Close #1
End Sub
Private Sub Form_Load()
    Tree.Nodes.Add , , "a", "Root"
    Tree.Nodes.Add "a", tvwChild, "b", "Leaf"
    Tree.Nodes("a").Expanded = True
    Slider1.Value = 4
    Month1.Value = #2/14/2027#
End Sub
Private Sub Form_Paint()
    paints = paints + 1
End Sub
Private Sub Timer1_Timer()
    steps = steps + 1
    Select Case steps
    Case 1
        Say Main.ActiveForm.Caption & " " & Tree.Nodes.Count
        Say Slider1.Value & " " & Format$(Month1.Value, "yyyy-mm-dd")
        Say "painted " & paints
        WindowState = vbMaximized
    Case 2
        Say "maximized " & (Width > 7000)
        WindowState = vbNormal
        Say "normal " & ScaleWidth
    Case 3
        Unload Main
    End Select
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Say "unload"
End Sub
END_OF_FORM
cat >expected <<'END_OF_TEXT'
Child 2
4 2027-02-14
painted 1
maximized True
normal 6000
unload
END_OF_TEXT
run "$wfc" --interpret m.vbp --gui
"$wfc" build m.vbp -o app >log 2>&1 || {
    cat log
    fail 'wfc build of the MDI form'
}
run ./app
echo 'ok'
