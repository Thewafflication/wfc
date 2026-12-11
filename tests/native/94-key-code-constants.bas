' The KeyCodeConstants of VBRUN that are virtual-key codes beyond the letters
' and digits. SuMBOku compares KeyCode with the number pad.
Option Explicit

Sub Main()
    Print vbKeyLButton; vbKeyRButton; vbKeyCancel; vbKeyMButton
    Print vbKeyClear; vbKeyPause; vbKeyCapital; vbKeySelect; vbKeyPrint
    Print vbKeyExecute; vbKeySnapshot; vbKeyHelp; vbKeyNumlock; vbKeyScrollLock
    Print vbKeyNumpad0; vbKeyNumpad1; vbKeyNumpad2; vbKeyNumpad3; vbKeyNumpad4
    Print vbKeyNumpad5; vbKeyNumpad6; vbKeyNumpad7; vbKeyNumpad8; vbKeyNumpad9
    Print vbKeyMultiply; vbKeyAdd; vbKeySeparator; vbKeySubtract
    Print vbKeyDecimal; vbKeyDivide
    Print vbKeyF12; vbKeyF13; vbKeyF14; vbKeyF15; vbKeyF16
    Select Case 101
    Case vbKeyF5, vbKeyNumpad5: Print "five"
    Case Else: Print "other"
    End Select
End Sub
