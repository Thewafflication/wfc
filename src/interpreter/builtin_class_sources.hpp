// VB source text of the built-in classes (Collection, Dictionary,
// FileSystemObject, RegExp, ...). Internal to the WFC evaluator; not part of
// the public API. Split out of src/evaluator.cpp; see
// src/interpreter/README.md.

#ifndef WFC_INTERPRETER_BUILTIN_CLASS_SOURCES_HPP
#define WFC_INTERPRETER_BUILTIN_CLASS_SOURCES_HPP

#include <string_view>

namespace wfc::detail {

// REQ-0243: the built-in `Collection`, written in the evaluator's own VB
// dialect and registered on demand; its storage is the native `WfcStore`.

// `Err` used as a value (`Set e = Err`, `TypeName(Err)`): the members read
// and set the one error state.
inline constexpr std::string_view kErrObjectSource =
    R"VB(Public Property Get Number() As Long
Attribute Number.VB_UserMemId = 0
Number = Err.Number
End Property
Public Property Let Number(ByVal NewValue As Long)
Err.Number = NewValue
End Property
Public Property Get Description() As String
Description = Err.Description
End Property
Public Property Let Description(ByVal NewValue As String)
Err.Description = NewValue
End Property
Public Property Get Source() As String
Source = Err.Source
End Property
Public Property Let Source(ByVal NewValue As String)
Err.Source = NewValue
End Property
Public Property Get HelpFile() As String
HelpFile = Err.HelpFile
End Property
Public Property Let HelpFile(ByVal NewValue As String)
Err.HelpFile = NewValue
End Property
Public Property Get HelpContext() As Long
HelpContext = Err.HelpContext
End Property
Public Property Let HelpContext(ByVal NewValue As Long)
Err.HelpContext = NewValue
End Property
Public Property Get LastDllError() As Long
LastDllError = Err.LastDllError
End Property
Public Sub Clear()
Err.Clear
End Sub
Public Sub Raise(ByVal Number As Long, Optional Source As Variant,)VB"
    R"VB( Optional Description As Variant, Optional HelpFile As Variant,)VB"
    R"VB( Optional HelpContext As Variant)
Err.Raise Number, Source, Description, HelpFile, HelpContext
End Sub
)VB";

inline constexpr std::string_view kCollectionSource =
    R"VB(Private Sub Class_Initialize()
Dim r As Long
r = WfcStore(10, Me, 1)
End Sub
Public Sub Add(ByVal Item As Variant, Optional Key As Variant, Optional)VB"
    R"VB( Before As Variant, Optional After As Variant)
Dim pos As Long
Dim k As Variant
If Not IsMissing(Before) And Not IsMissing(After) Then Err.Clear:)VB"
    R"VB( Err.Raise 5, ,)VB"
    R"VB( "Invalid procedure call or argument"
If Not IsMissing(Key) Then
If VarType(Key) <> 8 Then Err.Clear: Err.Raise 13, , "Type mismatch"
End If
If Not IsMissing(Key) Then
If Key <> "" Then
If WfcStore(2, Me, Key) > 0 Then Err.Clear: Err.Raise 457, , "This key is)VB"
    R"VB( already)VB"
    R"VB( associated with an element of this collection"
k = Key
End If
End If
pos = 0
If Not IsMissing(Before) Then pos = Locate(Before)
If Not IsMissing(After) Then pos = Locate(After) + 1
pos = WfcStore(3, Me, k, Item, pos)
End Sub
Public Property Get Count() As Long
Count = WfcStore(1, Me)
End Property
Public Function Item(Index As Variant) As Variant
Attribute Item.VB_UserMemId = 0
Dim p As Long
p = Locate(Index)
If WfcStore(11, Me, p) Then
Set Item = WfcStore(4, Me, p)
Else
Item = WfcStore(4, Me, p)
End If
End Function
Public Sub Remove(Index As Variant)
Dim p As Long
p = Locate(Index)
p = WfcStore(8, Me, p)
End Sub
Private Function Locate(Index As Variant) As Long
Dim p As Long
If VarType(Index) = 8 Then
p = WfcStore(2, Me, Index)
If p = 0 Then Err.Clear: Err.Raise 5, , "Invalid procedure call or argument"
Locate = p
Exit Function
End If
If WfcStore(1, Me) = 0 Then Err.Clear: Err.Raise 5, , "Invalid procedure)VB"
    R"VB( call or)VB"
    R"VB( argument"
If IsNull(Index) Then Err.Clear: Err.Raise 13, , "Type mismatch"
If Index < 1 Or Index > WfcStore(1, Me) Then Err.Clear: Err.Raise 9, ,)VB"
    R"VB( "Subscript out)VB"
    R"VB( of range"
Locate = CLng(Index)
End Function
Public Function NewEnum() As Object
Set NewEnum = Me
End Function
Public Function WfcItems() As Variant
WfcItems = WfcStore(12, Me)
End Function
)VB";

// Scripting.Dictionary, provided as VB source like Collection (case-sensitive
// keys unless CompareMode = 1; reading a missing key adds an Empty entry, as
// the real object does).
inline constexpr std::string_view kDictionarySource =
    R"VB(Private mode As Long
Public Property Get CompareMode() As Long
CompareMode = mode
End Property
Public Property Let CompareMode(v As Long)
Dim r As Long
If WfcStore(1, Me) > 0 Then Err.Clear: Err.Raise 5, , "Invalid procedure)VB"
    R"VB( call or)VB"
    R"VB( argument"
mode = v
r = WfcStore(10, Me, v)
End Property
Public Property Get Count() As Long
Count = WfcStore(1, Me)
End Property
Private Function IndexOf(Key As Variant) As Long
IndexOf = WfcStore(14, Me, Key)
End Function
Public Function HashVal(Key As Variant) As Long
Dim s As String
Dim i As Long
Dim h As Long
s = CStr(Key)
For i = 1 To Len(s)
h = (h * 31 + AscW(Mid$(s, i, 1))) Mod 1201
Next i
HashVal = h
End Function
Public Sub Add(Key As Variant, Item As Variant)
Dim r As Long
If IsArray(Key) Then Err.Clear: Err.Raise 5, , "Invalid procedure call or)VB"
    R"VB( argument"
If IndexOf(Key) > 0 Then Err.Clear: Err.Raise 457, , "This key)VB"
    R"VB( is already associated with an element of this collection"
r = WfcStore(3, Me, Key, Item, 0)
End Sub
Public Function Exists(Key As Variant) As Boolean
Exists = IndexOf(Key) > 0
End Function
Public Property Get Item(Key As Variant) As Variant
Attribute Item.VB_UserMemId = 0
Dim i As Long
Dim r As Long
i = IndexOf(Key)
If i = 0 Then
r = WfcStore(3, Me, Key, Empty, 0)
i = WfcStore(1, Me)
End If
If WfcStore(11, Me, i) Then
Set Item = WfcStore(4, Me, i)
Else
Item = WfcStore(4, Me, i)
End If
End Property
Public Property Let Item(Key As Variant, NewItem As Variant)
Dim i As Long
Dim r As Long
i = IndexOf(Key)
If i = 0 Then
r = WfcStore(3, Me, Key, NewItem, 0)
Else
r = WfcStore(6, Me, i, NewItem)
End If
End Property
Public Property Set Item(Key As Variant, NewItem As Object)
Dim i As Long
Dim r As Long
i = IndexOf(Key)
If i = 0 Then
r = WfcStore(3, Me, Key, NewItem, 0)
Else
r = WfcStore(6, Me, i, NewItem)
End If
End Property
Public Property Let Key(OldKey As Variant, NewKey As Variant)
Dim i As Long
Dim r As Long
i = IndexOf(OldKey)
If i = 0 Then Err.Clear: Err.Raise 32811, , "Application-)VB"
    R"VB(defined or object-defined error"
If IndexOf(NewKey) > 0 Then Err.Clear: Err.Raise 457, , "This)VB"
    R"VB( key is already associated with an element of this collection"
r = WfcStore(7, Me, i, NewKey)
End Property
Public Sub Remove(Key As Variant)
Dim i As Long
i = IndexOf(Key)
If i = 0 Then Err.Clear: Err.Raise 32811, , "Application-)VB"
    R"VB(defined or object-defined error"
i = WfcStore(8, Me, i)
End Sub
Public Sub RemoveAll()
Dim r As Long
r = WfcStore(9, Me)
End Sub
Public Function Keys() As Variant
Keys = WfcStore(13, Me)
End Function
Public Function Items() As Variant
Items = WfcStore(12, Me)
End Function
Public Function WfcItems() As Variant
WfcItems = WfcStore(13, Me)
End Function
)VB";

// The global Clipboard object delegates native Windows text to User32.
inline constexpr std::string_view kClipboardSource =
#if defined(_WIN32) && !defined(__WINE__)
    R"VB(Public Sub Clear()
Dim ignored As Variant
ignored = WfcClipboardText("clear")
End Sub
Public Sub SetText(ByVal Str As String, Optional ByVal Format As Variant)
Dim ignored As Variant
If IsMissing(Format) Then Format = 1
ignored = WfcClipboardText("set", Format, Str)
End Sub
Public Function GetText(Optional ByVal Format As Variant) As String
If IsMissing(Format) Then Format = 1
GetText = WfcClipboardText("get", Format)
End Function
Public Function GetFormat(ByVal Format As Integer) As Boolean
GetFormat = WfcClipboardText("format", Format)
End Function
)VB";
#else
    R"VB(Private mText As String
Private mHasText As Boolean
Public Sub Clear()
mText = ""
mHasText = False
End Sub
Public Sub SetText(ByVal Str As String, Optional ByVal Format As Variant)
mText = Str
mHasText = True
End Sub
Public Function GetText(Optional ByVal Format As Variant) As String
GetText = mText
End Function
Public Function GetFormat(ByVal Format As Integer) As Boolean
GetFormat = mHasText And (Format = 1 Or Format = 13)
End Function
)VB";
#endif

inline constexpr std::string_view kScreenSource =
    R"VB(Private mPointer As Integer
Public Property Get Width() As Single
Width = WfcSys(0) * TwipsPerPixelX
End Property
Public Property Get Height() As Single
Height = WfcSys(1) * TwipsPerPixelY
End Property
Public Property Get TwipsPerPixelX() As Single
TwipsPerPixelX = 1440 / WfcSys(2)
End Property
Public Property Get TwipsPerPixelY() As Single
TwipsPerPixelY = 1440 / WfcSys(3)
End Property
Public Property Get FontCount() As Integer
FontCount = WfcSys(4)
End Property
Public Property Get Fonts(ByVal Index As Integer) As String
Fonts = WfcSysFont(Index)
End Property
Public Property Get MousePointer() As Integer
MousePointer = mPointer
End Property
Public Property Let MousePointer(ByVal v As Integer)
mPointer = WfcSys(100, v)
End Property
Public Property Get ActiveForm() As Object
Set ActiveForm = WfcActive(0)
End Property
Public Property Get ActiveControl() As Object
Set ActiveControl = WfcActive(1)
End Property
)VB";

inline constexpr std::string_view kPropertyBagSource =
    R"VB(Private mNames() As String
Private mTypes() As Long
Private mValues() As String
Private mCount As Long
Private Function Find(ByVal Name As String) As Long
Dim i As Long
For i = 1 To mCount
If LCase$(mNames(i)) = LCase$(Name) Then
Find = i
Exit Function
End If
Next i
Find = 0
End Function
Private Sub Remove(ByVal Index As Long)
Dim i As Long
For i = Index To mCount - 1
mNames(i) = mNames(i + 1)
mTypes(i) = mTypes(i + 1)
mValues(i) = mValues(i + 1)
Next i
mCount = mCount - 1
End Sub
Public Sub WriteProperty(Name As String, Value, Optional DefaultValue)
Dim i As Long
If IsObject(Value) Then Err.Clear: Err.Raise 5, , "Invalid procedure call)VB"
    R"VB( or argument"
i = Find(Name)
If Not IsMissing(DefaultValue) Then
If VarType(Value) = VarType(DefaultValue) Then
If Value = DefaultValue Then
If i > 0 Then Remove i
Exit Sub
End If
End If
End If
If i = 0 Then
mCount = mCount + 1
ReDim Preserve mNames(1 To mCount)
ReDim Preserve mTypes(1 To mCount)
ReDim Preserve mValues(1 To mCount)
i = mCount
End If
mNames(i) = Name
mTypes(i) = VarType(Value)
If VarType(Value) = 11 Then
mValues(i) = CStr(CInt(Value))
Else
mValues(i) = CStr(Value)
End If
End Sub
Public Function ReadProperty(Name As String, Optional DefaultValue) As Variant
Dim i As Long
i = Find(Name)
If i = 0 Then
If IsMissing(DefaultValue) Then
ReadProperty = Empty
Else
ReadProperty = DefaultValue
End If
Exit Function
End If
Select Case mTypes(i)
Case 2: ReadProperty = CInt(mValues(i))
Case 3: ReadProperty = CLng(mValues(i))
Case 4: ReadProperty = CSng(mValues(i))
Case 5: ReadProperty = CDbl(mValues(i))
Case 6: ReadProperty = CCur(mValues(i))
Case 7: ReadProperty = CDate(mValues(i))
Case 11: ReadProperty = (mValues(i) <> "0")
Case 17: ReadProperty = CByte(mValues(i))
Case Else: ReadProperty = mValues(i)
End Select
End Function
Private Function Escape(ByVal s As String) As String
s = Replace(s, "\", "\\")
s = Replace(s, vbCr, "\r")
s = Replace(s, vbLf, "\n")
Escape = Replace(s, "=", "\e")
End Function
Private Function Unescape(ByVal s As String) As String
Dim i As Long
Dim c As String
Dim r As String
i = 1
Do While i <= Len(s)
c = Mid$(s, i, 1)
If c = "\" And i < Len(s) Then
i = i + 1
Select Case Mid$(s, i, 1)
Case "r": r = r & vbCr
Case "n": r = r & vbLf
Case "e": r = r & "="
Case Else: r = r & Mid$(s, i, 1)
End Select
Else
r = r & c
End If
i = i + 1
Loop
Unescape = r
End Function
Public Property Get Contents() As Variant
Dim i As Long
Dim blob As String
Dim bytes() As Byte
For i = 1 To mCount
blob = blob & Escape(mNames(i)) & "=" & mTypes(i) & "="
blob = blob & Escape(mValues(i)) & vbLf
Next i
bytes = StrConv(blob, vbFromUnicode)
Contents = bytes
End Property
Public Property Let Contents(ByVal v As Variant)
Dim blob As String
Dim lines() As String
Dim parts() As String
Dim i As Long
blob = StrConv(v, vbUnicode)
mCount = 0
lines = Split(blob, vbLf)
For i = 0 To UBound(lines)
If Len(lines(i)) > 0 Then
parts = Split(lines(i), "=")
If UBound(parts) <> 2 Then Err.Clear: Err.Raise 5, , "Invalid procedure)VB"
    R"VB( call or argument"
mCount = mCount + 1
ReDim Preserve mNames(1 To mCount)
ReDim Preserve mTypes(1 To mCount)
ReDim Preserve mValues(1 To mCount)
mNames(mCount) = Unescape(parts(0))
mTypes(mCount) = CLng(parts(1))
mValues(mCount) = Unescape(parts(2))
End If
Next i
End Property
)VB";

// The container values (`m...`) are filled by FormSupport::fill_ambient.
inline constexpr std::string_view kAmbientSource =
    R"VB(Private mBackColor As Long
Private mForeColor As Long
Private mDisplayName As String
Private mDisplayAsDefault As Boolean
Private mScaleUnits As String
Private mFont As Object
Private mUserMode As Boolean
Public Property Get BackColor() As Long
BackColor = mBackColor
End Property
Public Property Get ForeColor() As Long
ForeColor = mForeColor
End Property
Public Property Get DisplayName() As String
DisplayName = mDisplayName
End Property
Public Property Get Font() As Object
Set Font = mFont
End Property
Public Property Get LocaleID() As Long
LocaleID = 1033
End Property
Public Property Get UserMode() As Boolean
UserMode = mUserMode
End Property
Public Property Get UIDead() As Boolean
UIDead = False
End Property
Public Property Get SupportsMnemonics() As Boolean
SupportsMnemonics = True
End Property
Public Property Get ShowGrabHandles() As Boolean
ShowGrabHandles = False
End Property
Public Property Get ShowHatching() As Boolean
ShowHatching = False
End Property
Public Property Get MessageReflect() As Boolean
MessageReflect = False
End Property
Public Property Get TextAlign() As Integer
TextAlign = 0
End Property
Public Property Get ScaleUnits() As String
ScaleUnits = mScaleUnits
End Property
Public Property Get DisplayAsDefault() As Boolean
DisplayAsDefault = mDisplayAsDefault
End Property
Public Property Get RightToLeft() As Boolean
RightToLeft = False
End Property
)VB";

inline constexpr std::string_view kLicensesSource =
    R"VB(Private mIds() As String
Private mKeys() As String
Private mCount As Long
Private Function Find(ByVal Id As String) As Long
Dim i As Long
For i = 1 To mCount
If LCase$(mIds(i)) = LCase$(Id) Then
Find = i
Exit Function
End If
Next i
End Function
Public Property Get Count() As Long
Count = mCount
End Property
Public Sub Add(ByVal ProgId As String, Optional ByVal LicenseKey As Variant)
Dim i As Long
If Find(ProgId) <> 0 Then
Err.Clear: Err.Raise 457, , "This key is already associated with an element"
End If
mCount = mCount + 1
ReDim Preserve mIds(1 To mCount)
ReDim Preserve mKeys(1 To mCount)
mIds(mCount) = ProgId
mKeys(mCount) = ""
If Not IsMissing(LicenseKey) Then mKeys(mCount) = CStr(LicenseKey)
End Sub
Public Property Get Item(ByVal Index As Variant) As String
Attribute Item.VB_UserMemId = 0
Dim i As Long
If VarType(Index) = 8 Then
i = Find(CStr(Index))
Else
i = CLng(Index)
End If
If i < 1 Or i > mCount Then Err.Clear: Err.Raise 5, , "Invalid procedure)VB"
    R"VB( call or argument"
Item = mKeys(i)
End Property
Public Sub Remove(ByVal Index As Variant)
Dim i As Long
Dim j As Long
If VarType(Index) = 8 Then
i = Find(CStr(Index))
Else
i = CLng(Index)
End If
If i < 1 Or i > mCount Then Err.Clear: Err.Raise 5, , "Invalid procedure)VB"
    R"VB( call or argument"
For j = i To mCount - 1
mIds(j) = mIds(j + 1)
mKeys(j) = mKeys(j + 1)
Next j
mCount = mCount - 1
End Sub
)VB";

// What VBControlExtender's ObjectEvent gives (REQ-0293). Values of another
// type are refused, as VB6 refuses them.
inline constexpr std::string_view kEventParameterSource =
    R"VB(Private mName As String
Private mValue As Variant
Private Sub Refuse(ByVal Number As Long)
If Number <> 0 Then Err.Clear: Err.Raise -2147352571, , "Type mismatch", , -1
End Sub
Public Sub WfcSet(ByVal Name As String, ByVal Value As Variant)
mName = Name
If IsObject(Value) Then
Set mValue = Value
Else
mValue = Value
End If
End Sub
Public Property Get Name() As String
Name = mName
End Property
Public Property Get Value() As Variant
Attribute Value.VB_UserMemId = 0
If IsObject(mValue) Then
Set Value = mValue
Else
Value = mValue
End If
End Property
Public Property Let Value(ByVal NewValue As Variant)
Dim Number As Long
On Error Resume Next
Select Case VarType(mValue)
Case 2
mValue = CInt(NewValue)
Case 3
mValue = CLng(NewValue)
Case 4
mValue = CSng(NewValue)
Case 5
mValue = CDbl(NewValue)
Case 6
mValue = CCur(NewValue)
Case 7
mValue = CDate(NewValue)
Case 8
mValue = CStr(NewValue)
Case 11
mValue = CBool(NewValue)
Case 17
mValue = CByte(NewValue)
Case Else
mValue = NewValue
End Select
Number = Err.Number
On Error GoTo 0
Refuse Number
End Property
Public Property Set Value(ByVal NewValue As Variant)
Set mValue = NewValue
End Property
)VB";

inline constexpr std::string_view kEventParametersSource =
    R"VB(Private mItems As New Collection
Public Sub WfcAdd(ByVal Name As String, ByVal Value As Variant)
Dim p As New EventParameter
p.WfcSet Name, Value
mItems.Add p
End Sub
Public Property Get Count() As Long
Count = mItems.Count
End Property
Public Property Get Item(ByVal Index As Variant) As EventParameter
Attribute Item.VB_UserMemId = 0
Dim i As Long
If VarType(Index) = 8 Then
For i = 1 To mItems.Count
If LCase$(mItems(i).Name) = LCase$(Index) Then
Set Item = mItems(i)
Exit Property
End If
Next i
Err.Clear: Err.Raise -2147352572, , "Named argument not found", , -1
End If
If Index < 0 Or Index >= mItems.Count Then
Err.Clear: Err.Raise -2147352565, , "Subscript out of range", , -1
End If
Set Item = mItems(CLng(Index) + 1)
End Property
Public Function WfcItems() As Variant
WfcItems = mItems.WfcItems
End Function
)VB";

inline constexpr std::string_view kEventInfoSource =
    R"VB(Private mName As String
Private mItems As New EventParameters
Public Sub WfcSet(ByVal Name As String)
mName = Name
End Sub
Public Property Get Name() As String
Name = mName
End Property
Public Property Get EventParameters() As Object
Set EventParameters = mItems
End Property
)VB";

// The object of AsyncReadProgress and AsyncReadComplete; the fields are
// filled by FormSupport::async_read.
inline constexpr std::string_view kAsyncPropertySource =
    R"VB(Private mPropertyName As String
Private mTarget As String
Private mStatus As String
Private mFile As String
Private mAsyncType As Long
Private mStatusCode As Long
Private mBytesRead As Long
Private mBytesMax As Long
Private mBytes() As Byte
Public Sub WfcLoad()
Dim f As Integer
If mAsyncType <> 2 Or mBytesMax = 0 Then Exit Sub
ReDim mBytes(0 To mBytesMax - 1)
f = FreeFile
Open mFile For Binary Access Read Shared As #f
Get #f, 1, mBytes
Close #f
End Sub
Public Property Get PropertyName() As String
PropertyName = mPropertyName
End Property
Public Property Get Target() As String
Target = mTarget
End Property
Public Property Get Status() As String
Status = mStatus
End Property
Public Property Get StatusCode() As Long
StatusCode = mStatusCode
End Property
Public Property Get AsyncType() As Long
AsyncType = mAsyncType
End Property
Public Property Get BytesRead() As Long
BytesRead = mBytesRead
End Property
Public Property Get BytesMax() As Long
BytesMax = mBytesMax
End Property
Public Property Get Value() As Variant
Attribute Value.VB_UserMemId = 0
Select Case mAsyncType
Case 0
Set Value = LoadPicture(mFile)
Case 1
Value = mFile
Case Else
Value = mBytes
End Select
End Property
)VB";

inline constexpr std::string_view kDataObjectFilesSource =
    R"VB(Private mNames() As String
Private mCount As Long
Public Property Get Count() As Long
Count = mCount
End Property
Public Sub Add(ByVal bstrFilename As String)
mCount = mCount + 1
ReDim Preserve mNames(1 To mCount)
mNames(mCount) = bstrFilename
End Sub
Public Sub Clear()
mCount = 0
End Sub
Public Property Get Item(ByVal lIndex As Long) As String
Attribute Item.VB_UserMemId = 0
If lIndex < 1 Or lIndex > mCount Then Err.Clear: Err.Raise 9, , "Subscript)VB"
    R"VB( out of range"
Item = mNames(lIndex)
End Property
Public Sub Remove(ByVal vIndex As Long)
Dim i As Long
If vIndex < 1 Or vIndex > mCount Then Err.Clear: Err.Raise 9, , "Subscript)VB"
    R"VB( out of range"
For i = vIndex To mCount - 1
mNames(i) = mNames(i + 1)
Next i
mCount = mCount - 1
End Sub
)VB";

inline constexpr std::string_view kDataObjectSource =
    R"VB(Private mFormats() As Long
Private mData() As Variant
Private mCount As Long
Private mFiles As WfcDataObjectFiles
Private mTarget As Boolean
Private mLate() As Boolean
Private Function Find(ByVal Format As Long) As Long
Dim i As Long
For i = 1 To mCount
If mFormats(i) = Format Then
Find = i
Exit Function
End If
Next i
End Function
Public Property Get Files() As Object
Dim names As Variant
Dim i As Long
If mFiles Is Nothing Then
If mTarget Then
If Not WfcOleData("has", 15) Then Fail461
End If
Set mFiles = New WfcDataObjectFiles
If mTarget Then
names = Split(WfcOleData("get", 15), vbNullChar)
For i = 0 To UBound(names) - 1
mFiles.Add names(i)
Next i
End If
End If
Set Files = mFiles
End Property
Private Sub Fail461()
Err.Clear: Err.Raise 461, , "Specified format doesn't match format of data"
End Sub
Private Sub Fail425()
Err.Clear: Err.Raise 425, , "Invalid object use"
End Sub
Public Sub Clear()
If mTarget Then Fail425
mCount = 0
If Not mFiles Is Nothing Then mFiles.Clear
End Sub
Public Sub SetData(Optional Value, Optional Format)
Dim f As Long
Dim i As Long
If mTarget Then Fail425
If IsMissing(Format) Then f = 1 Else f = CLng(Format)
If f = 15 And Not IsMissing(Value) Then
Err.Clear: Err.Raise 5, , "Invalid procedure call or argument"
End If
i = Find(f)
If i = 0 Then
mCount = mCount + 1
ReDim Preserve mFormats(1 To mCount)
ReDim Preserve mData(1 To mCount)
ReDim Preserve mLate(1 To mCount)
i = mCount
End If
mFormats(i) = f
mLate(i) = IsMissing(Value)
If IsMissing(Value) Then Exit Sub
If IsObject(Value) Then Set mData(i) = Value Else mData(i) = Value
End Sub
Public Function GetData(ByVal Format As Integer) As Variant
Dim i As Long
If mTarget Then
If Format = 15 Then Err.Clear: Err.Raise 5, , "Invalid procedure call or)VB"
    R"VB( argument"
If Not WfcOleData("has", Format) Then Fail461
If Format = 2 Or Format = 8 Then
Set GetData = WfcOleData("get", Format)
Else
GetData = WfcOleData("get", Format)
End If
Exit Function
End If
i = Find(Format)
If i = 0 Then Fail461
If IsObject(mData(i)) Then Set GetData = mData(i) Else GetData = mData(i)
End Function
Public Function GetFormat(ByVal Format As Integer) As Boolean
If mTarget Then
GetFormat = WfcOleData("has", Format)
ElseIf Format = 15 Then
GetFormat = Find(15) <> 0
If Not mFiles Is Nothing Then GetFormat = GetFormat Or mFiles.Count > 0
Else
GetFormat = Find(Format) <> 0
End If
End Function
)VB";

inline constexpr std::string_view kFormsSource =
    R"VB(Public Property Get Count() As Long
Count = 0
End Property
Public Property Get Item(ByVal Index As Long) As Object
Attribute Item.VB_UserMemId = 0
Err.Clear: Err.Raise 9, , "Subscript out of range"
End Property
Public Function WfcItems() As Variant
WfcItems = Array()
End Function
)VB";

inline constexpr std::string_view kAppSource =
    R"VB(Public Property Get Path() As String
Path = WfcProgram()
If Len(WfcProgram()) = 0 Then Path = CurDir$
End Property
Private mTitle As String
Private mTitleSet As Boolean
Public Property Get Title() As String
If mTitleSet Then
Title = mTitle
Else
Title = ""
End If
End Property
Public Property Let Title(ByVal v As String)
mTitle = v
mTitleSet = True
End Property
Public Property Get EXEName() As String
EXEName = WfcProgram(1)
If Len(WfcProgram(1)) = 0 Then EXEName = "Project1"
End Property
Public Property Get PrevInstance() As Boolean
PrevInstance = False
End Property
Public Property Get Major() As Integer
Major = 1
End Property
Public Property Get Minor() As Long
Minor = 0
End Property
Public Property Get Revision() As Long
Revision = 0
End Property
Public Property Get hInstance() As Long
hInstance = 0
End Property
Public Property Get ThreadID() As Long
ThreadID = 0
End Property
Public Property Get CompanyName() As String
CompanyName = ""
End Property
Public Property Get ProductName() As String
ProductName = ""
End Property
Public Property Get FileDescription() As String
FileDescription = ""
End Property
Public Property Get Comments() As String
Comments = ""
End Property
Public Property Get LegalCopyright() As String
LegalCopyright = ""
End Property
Public Property Get LegalTrademarks() As String
LegalTrademarks = ""
End Property
Private mHelpFile As String
Public Property Get HelpFile() As String
HelpFile = mHelpFile
End Property
Public Property Let HelpFile(ByVal v As String)
mHelpFile = v
End Property
Private mTaskVisible As Boolean
Private mTaskSet As Boolean
Public Property Get TaskVisible() As Boolean
If mTaskSet Then
TaskVisible = mTaskVisible
Else
TaskVisible = True
End If
End Property
Public Property Let TaskVisible(ByVal v As Boolean)
mTaskVisible = v
mTaskSet = True
End Property
Public Property Get StartMode() As Integer
StartMode = 0
End Property
Public Property Get NonModalAllowed() As Boolean
NonModalAllowed = True
End Property
Public Property Get UnattendedApp() As Boolean
UnattendedApp = False
End Property
Public Property Get RetainedProject() As Boolean
RetainedProject = False
End Property
Private mLogMode As Long
Private mLogPath As String
Public Property Get LogMode() As Long
LogMode = mLogMode
End Property
Public Property Get LogPath() As String
LogPath = mLogPath
End Property
Public Sub StartLogging(LogTarget As String, LogModes As Long)
mLogPath = LogTarget
mLogMode = LogModes
End Sub
Private mBusyTimeout As Long
Private mBusyTimeoutSet As Boolean
Public Property Get OleServerBusyTimeout() As Long
If mBusyTimeoutSet Then
OleServerBusyTimeout = mBusyTimeout
Else
OleServerBusyTimeout = 10000
End If
End Property
Public Property Let OleServerBusyTimeout(ByVal v As Long)
mBusyTimeout = v
mBusyTimeoutSet = True
End Property
Private mBusyRaise As Boolean
Public Property Get OleServerBusyRaiseError() As Boolean
OleServerBusyRaiseError = mBusyRaise
End Property
Public Property Let OleServerBusyRaiseError(ByVal v As Boolean)
mBusyRaise = v
End Property
Private mBusyTitle As String
Private mBusyTitleSet As Boolean
Public Property Get OleServerBusyMsgTitle() As String
If mBusyTitleSet Then
OleServerBusyMsgTitle = mBusyTitle
Else
OleServerBusyMsgTitle = "Server Busy"
End If
End Property
Public Property Let OleServerBusyMsgTitle(ByVal v As String)
mBusyTitle = v
mBusyTitleSet = True
End Property
Private mBusyText As String
Private mBusyTextSet As Boolean
Public Property Get OleServerBusyMsgText() As String
If mBusyTextSet Then
OleServerBusyMsgText = mBusyText
Else
OleServerBusyMsgText = "This action cannot be completed because the other " & _
"application is busy. Choose 'Switch To' to activate the busy application " & _
"and correct the problem."
End If
End Property
Public Property Let OleServerBusyMsgText(ByVal v As String)
mBusyText = v
mBusyTextSet = True
End Property
Private mPendingTimeout As Long
Private mPendingTimeoutSet As Boolean
Public Property Get OleRequestPendingTimeout() As Long
If mPendingTimeoutSet Then
OleRequestPendingTimeout = mPendingTimeout
Else
OleRequestPendingTimeout = 5000
End If
End Property
Public Property Let OleRequestPendingTimeout(ByVal v As Long)
mPendingTimeout = v
mPendingTimeoutSet = True
End Property
Private mPendingTitle As String
Private mPendingTitleSet As Boolean
Public Property Get OleRequestPendingMsgTitle() As String
If mPendingTitleSet Then
OleRequestPendingMsgTitle = mPendingTitle
Else
OleRequestPendingMsgTitle = "Component Request Pending"
End If
End Property
Public Property Let OleRequestPendingMsgTitle(ByVal v As String)
mPendingTitle = v
mPendingTitleSet = True
End Property
Private mPendingText As String
Private mPendingTextSet As Boolean
Public Property Get OleRequestPendingMsgText() As String
If mPendingTextSet Then
OleRequestPendingMsgText = mPendingText
Else
OleRequestPendingMsgText = "An action cannot be completed because a " & _
"component is not responding. Choose 'Switch To' to activate the " & _
"component and correct the problem."
End If
End Property
Public Property Let OleRequestPendingMsgText(ByVal v As String)
mPendingText = v
mPendingTextSet = True
End Property
Public Sub LogEvent(LogBuffer As String, Optional EventType As Long = 1)
End Sub
)VB";

// Scripting.FileSystemObject and its TextStream / File objects, written in VB
// on top of the native file statements.
inline constexpr std::string_view kTextStreamSource =
    R"VB(Private fnum As Integer
Private mLine As Long
Private isOpen As Boolean
Public Sub Init(ByVal path As String, ByVal m As Long)
fnum = FreeFile
Select Case m
Case 1
Open path For Input As #fnum
Case 2
Open path For Output As #fnum
Case Else
Open path For Append As #fnum
End Select
isOpen = True
End Sub
Public Sub Write(ByVal Text As String)
Print #fnum, Text;
End Sub
Public Sub WriteLine(Optional ByVal Text As String = "")
Print #fnum, Text
End Sub
Public Sub WriteBlankLines(ByVal Lines As Long)
Dim i As Long
For i = 1 To Lines
Print #fnum, ""
Next i
End Sub
Public Function ReadLine() As String
Line Input #fnum, ReadLine
mLine = mLine + 1
End Function
Public Function ReadAll() As String
Dim t As String, first As Boolean
first = True
Do While Not EOF(fnum)
Line Input #fnum, t
If Not first Then ReadAll = ReadAll & vbCrLf
ReadAll = ReadAll & t
first = False
mLine = mLine + 1
Loop
End Function
Public Function Read(ByVal Characters As Long) As String
Read = Input$(Characters, #fnum)
End Function
Public Sub SkipLine()
Dim t As String
Line Input #fnum, t
mLine = mLine + 1
End Sub
Public Property Get AtEndOfStream() As Boolean
AtEndOfStream = EOF(fnum)
End Property
Public Property Get Line() As Long
Line = mLine + 1
End Property
Public Sub Close()
If isOpen Then Close #fnum
isOpen = False
End Sub
Private Sub Class_Terminate()
If isOpen Then Close #fnum
End Sub
)VB";

inline constexpr std::string_view kFileObjectSource =
    R"VB(Private mPath As String
Public Sub Init(ByVal path As String)
mPath = path
End Sub
Public Property Get Path() As String
Path = mPath
End Property
Public Property Get Name() As String
Dim i As Long
i = InStrRev(mPath, "\")
If InStrRev(mPath, "/") > i Then i = InStrRev(mPath, "/")
Name = Mid$(mPath, i + 1)
End Property
Public Property Get Size() As Long
Size = FileLen(mPath)
End Property
Public Property Get DateLastModified() As Date
DateLastModified = FileDateTime(mPath)
End Property
Public Sub Delete()
Kill mPath
End Sub
Public Property Get Attributes() As Long
Attributes = GetAttr(mPath)
End Property
Public Property Get DateCreated() As Date
DateCreated = FileDateTime(mPath)
End Property
Public Property Get DateLastAccessed() As Date
DateLastAccessed = FileDateTime(mPath)
End Property
Public Sub Copy(ByVal Destination As String,)VB"
    R"VB( Optional ByVal OverWriteFiles As Boolean = True)
FileCopy mPath, Destination
End Sub
Public Sub Move(ByVal Destination As String)
Name mPath As Destination
mPath = Destination
End Sub
)VB";

// A Scripting.Folder: path, name, and the files and folders directly inside.
inline constexpr std::string_view kFolderObjectSource =
    R"VB(Private mPath As String
Public Sub Init(ByVal path As String)
If Len(path) > 3 And (Right$(path, 1) = "\" Or Right$(path, 1) = "/") Then
path = Left$(path, Len(path) - 1)
End If
mPath = path
End Sub
Public Property Get Path() As String
Attribute Path.VB_UserMemId = 0
Path = mPath
End Property
Public Property Get Name() As String
Dim i As Long
i = InStrRev(mPath, "\")
If InStrRev(mPath, "/") > i Then i = InStrRev(mPath, "/")
Name = Mid$(mPath, i + 1)
End Property
Public Property Get DateLastModified() As Date
DateLastModified = FileDateTime(mPath)
End Property
Public Property Get Attributes() As Long
Attributes = GetAttr(mPath)
End Property
Public Property Get Files() As Object
Dim c As New Collection, n As String, f As Object
n = Dir$(mPath & "\*", 0)
Do While n <> ""
Set f = New WfcFile
f.Init mPath & "\" & n
c.Add f
n = Dir$
Loop
Set Files = c
End Property
Public Property Get SubFolders() As Object
Dim c As New Collection, n As String, f As Object, names() As String
Dim cnt As Long, i As Long
ReDim names(0 To 0)
n = Dir$(mPath & "\*", 16)
Do While n <> ""
If n <> "." And n <> ".." Then
If (GetAttr(mPath & "\" & n) And 16) <> 0 Then
cnt = cnt + 1
ReDim Preserve names(0 To cnt)
names(cnt) = n
End If
End If
n = Dir$
Loop
For i = 1 To cnt
Set f = New WfcFolder
f.Init mPath & "\" & names(i)
c.Add f
Next i
Set SubFolders = c
End Property
Public Sub Delete()
RmDir mPath
End Sub
)VB";

inline constexpr std::string_view kFileSystemObjectSource =
    R"VB(Public Function FileExists(ByVal FileSpec As String) As Boolean
On Error Resume Next
Err.Clear
FileExists = ((GetAttr(FileSpec) And 16) = 0)
If Err.Number <> 0 Then FileExists = False
End Function
Public Function FolderExists(ByVal FolderSpec As String) As Boolean
On Error Resume Next
Err.Clear
FolderExists = ((GetAttr(FolderSpec) And 16) <> 0)
If Err.Number <> 0 Then FolderExists = False
End Function
Private Function LastSep(ByVal path As String) As Long
LastSep = InStrRev(path, "\")
If InStrRev(path, "/") > LastSep Then LastSep = InStrRev(path, "/")
End Function
Public Function GetFileName(ByVal path As String) As String
GetFileName = Mid$(path, LastSep(path) + 1)
End Function
Public Function GetExtensionName(ByVal path As String) As String
Dim n As String, i As Long
n = GetFileName(path)
i = InStrRev(n, ".")
If i > 0 Then GetExtensionName = Mid$(n, i + 1)
End Function
Public Function GetBaseName(ByVal path As String) As String
Dim n As String, i As Long
n = GetFileName(path)
i = InStrRev(n, ".")
If i > 0 Then GetBaseName = Left$(n, i - 1) Else GetBaseName = n
End Function
Public Function GetParentFolderName(ByVal path As String) As String
Dim i As Long
i = LastSep(path)
If i > 1 Then GetParentFolderName = Left$(path, i - 1) Else)VB"
    R"VB( GetParentFolderName = ""
End Function
Public Function BuildPath(ByVal Path As String, ByVal Name As String) As String
If Path = "" Then
BuildPath = Name
ElseIf Right$(Path, 1) = "\" Or Right$(Path, 1) = "/" Then
BuildPath = Path & Name
Else
BuildPath = Path & "\" & Name
End If
End Function
Public Function GetAbsolutePathName(ByVal path As String) As String
If Mid$(path, 2, 1) = ":" Or Left$(path, 1) = "\" Or Left$(path, 1) = "/")VB"
    R"VB( Then
GetAbsolutePathName = path
Else
GetAbsolutePathName = BuildPath(CurDir$, path)
End If
End Function
Public Function GetTempName() As String
GetTempName = "rad" & Hex$(Int(Rnd * 65535)) & ".tmp"
End Function
Public Function CreateTextFile(ByVal FileName As String, Optional ByVal)VB"
    R"VB( overwrite As Boolean = True) As Object
Dim t As New WfcTextStream
If Not overwrite And FileExists(FileName) Then Err.Clear: Err.Raise 58,)VB"
    R"VB( , "File already exists"
t.Init FileName, 2
Set CreateTextFile = t
End Function
Public Function OpenTextFile(ByVal FileName As String,)VB"
    R"VB( Optional ByVal IOMode As Long = 1,)VB"
    R"VB( Optional ByVal create As Boolean = False) As Object
Dim t As New WfcTextStream
If IOMode = 1 And Not FileExists(FileName) Then Err.Clear: Err.Raise 53,)VB"
    R"VB( , "File not found"
t.Init FileName, IOMode
Set OpenTextFile = t
End Function
Public Function GetFile(ByVal FilePath As String) As Object
Dim f As New WfcFile
If Not FileExists(FilePath) Then Err.Clear: Err.Raise 53, , "File not)VB"
    R"VB( found"
f.Init FilePath
Set GetFile = f
End Function
Public Sub DeleteFile(ByVal FileSpec As String)
Kill FileSpec
End Sub
Public Sub CopyFile(ByVal Source As String,)VB"
    R"VB( ByVal Destination As String,)VB"
    R"VB( Optional ByVal OverWriteFiles As Boolean = True)
If Not OverWriteFiles And FileExists(Destination) Then Err.Clear:)VB"
    R"VB( Err.Raise 58,)VB"
    R"VB( , "File already exists"
FileCopy Source, Destination
End Sub
Public Sub MoveFile(ByVal Source As String, ByVal Destination As String)
Name Source As Destination
End Sub
Public Function CreateFolder(ByVal path As String) As Object
Dim f As New WfcFolder
MkDir path
f.Init path
Set CreateFolder = f
End Function
Public Function GetFolder(ByVal FolderPath As String) As Object
Dim f As New WfcFolder
If Not FolderExists(FolderPath) Then Err.Clear: Err.Raise 76, , "Path not found"
f.Init FolderPath
Set GetFolder = f
End Function
Public Function GetSpecialFolder(ByVal SpecialFolder As Long) As Object
Dim f As New WfcFolder, p As String
Select Case SpecialFolder
Case 0
p = Environ$("SystemRoot")
Case 1
p = Environ$("SystemRoot") & "\System32"
Case Else
p = Environ$("TEMP")
End Select
f.Init p
Set GetSpecialFolder = f
End Function
Public Function GetDriveName(ByVal path As String) As String
If Mid$(path, 2, 1) = ":" Then GetDriveName = Left$(path, 2)
End Function
Public Sub DeleteFolder(ByVal FolderSpec As String, Optional ByVal force As)VB"
    R"VB( Boolean = False)
Dim f As Object, x As Object
Set f = GetFolder(FolderSpec)
For Each x In f.Files
Kill x.Path
Next x
For Each x In f.SubFolders
DeleteFolder x.Path
Next x
RmDir FolderSpec
End Sub
)VB";

// VBScript.RegExp, written in VB over two native helpers (WfcRegexMatches /
// WfcRegexReplace, std::regex ECMAScript flavor).
inline constexpr std::string_view kRegExpSource =
    R"VB(Public Pattern As String
Public Global As Boolean
Public IgnoreCase As Boolean
Public MultiLine As Boolean
Public Function Test(ByVal sourceString As String) As Boolean
Dim m As Variant
m = WfcRegexMatches(Pattern, sourceString, IgnoreCase, MultiLine, False)
Test = UBound(m) >= 0
End Function
Public Function Execute(ByVal sourceString As String) As Object
Dim raw As Variant, i As Long, mc As New WfcMatchCollection
raw = WfcRegexMatches(Pattern, sourceString, IgnoreCase, MultiLine, Global)
For i = 0 To UBound(raw)
mc.AddRaw raw(i)
Next i
Set Execute = mc
End Function
Public Function Replace(ByVal sourceString As String,)VB"
    R"VB( ByVal replaceVar As String) As String
Replace = WfcRegexReplace(Pattern, sourceString, replaceVar, IgnoreCase,)VB"
    R"VB( MultiLine, Global)
End Function
)VB";

inline constexpr std::string_view kMatchCollectionSource =
    R"VB(Private items() As Variant
Private n As Long
Public Sub AddRaw(raw As Variant)
Dim m As New WfcMatch
m.Init raw
n = n + 1
If n = 1 Then
ReDim items(0 To 3)
ElseIf n > UBound(items) + 1 Then
ReDim Preserve items(0 To UBound(items) * 2 + 1)
End If
Set items(n - 1) = m
End Sub
Public Property Get Count() As Long
Count = n
End Property
Public Function Item(ByVal Index As Long) As Object
Attribute Item.VB_UserMemId = 0
If Index < 0 Or Index >= n Then Err.Clear: Err.Raise 9, , "Subscript out)VB"
    R"VB( of range"
Set Item = items(Index)
End Function
Public Function WfcItems() As Variant
Dim r() As Variant, i As Long
If n = 0 Then
WfcItems = Array()
Else
ReDim r(1 To n)
For i = 1 To n
Set r(i) = items(i - 1)
Next i
WfcItems = r
End If
End Function
)VB";

inline constexpr std::string_view kMatchSource = R"VB(Private mIndex As Long
Private mLength As Long
Private mValue As String
Private subs As Variant
Public Sub Init(raw As Variant)
Dim sm As New WfcSubMatches, i As Long
mIndex = raw(0)
mLength = raw(1)
mValue = raw(2)
For i = 3 To UBound(raw)
sm.AddText raw(i)
Next i
Set subs = sm
End Sub
Public Property Get Value() As String
Attribute Value.VB_UserMemId = 0
Value = mValue
End Property
Public Property Get FirstIndex() As Long
FirstIndex = mIndex
End Property
Public Property Get Length() As Long
Length = mLength
End Property
Public Property Get SubMatches() As Object
Set SubMatches = subs
End Property
)VB";

inline constexpr std::string_view kSubMatchesSource =
    R"VB(Private items() As Variant
Private n As Long
Public Sub AddText(ByVal s As String)
n = n + 1
If n = 1 Then
ReDim items(0 To 3)
ElseIf n > UBound(items) + 1 Then
ReDim Preserve items(0 To UBound(items) * 2 + 1)
End If
items(n - 1) = s
End Sub
Public Property Get Count() As Long
Count = n
End Property
Public Function Item(ByVal Index As Long) As String
Attribute Item.VB_UserMemId = 0
If Index < 0 Or Index >= n Then Err.Clear: Err.Raise 9, , "Subscript out)VB"
    R"VB( of range"
Item = items(Index)
End Function
Public Function WfcItems() As Variant
Dim r() As Variant, i As Long
If n = 0 Then
WfcItems = Array()
Else
ReDim r(1 To n)
For i = 1 To n
r(i) = items(i - 1)
Next i
WfcItems = r
End If
End Function
)VB";

// The dialog classes of the Win_Dialogs library (ColorDialog, FontDialog,
// OpenFileDialog, SaveFileDialog), over WFC's native dialogs. A project that
// names them but does not carry their source gets these. `WfcDialog` runs the
// dialog and returns its result fields joined by Chr(1): accepted (0 or 1),
// file name, filter index, color, font name, size, bold, italic.

inline constexpr std::string_view kFileDialogSource =
    R"VB(Public Filter As String
Public FilterIndex As Long
Public InitialDirectory As String
Public Title As String
Public FileName As String
Public DefaultExt As String
Public MultiSelect As Boolean
Public CheckFileExists As Boolean
Public CheckPathExists As Boolean
Public OverwritePrompt As Boolean
Public CreatePrompt As Boolean
Public AddExtension As Boolean
Public ValidateNames As Boolean
Public RestoreDirectory As Boolean
Public ShowHelp As Boolean
Public ShowReadOnly As Boolean
Public ReadOnlyChecked As Boolean
Private Sub Class_Initialize()
FilterIndex = 1
AddExtension = True
CheckPathExists = True
ValidateNames = True
End Sub
Public Property Get FileNames() As Variant
FileNames = Array(FileName)
End Property
Public Property Get SafeFileName() As String
Dim p As Long
p = InStrRev(FileName, "\")
SafeFileName = Mid(FileName, p + 1)
End Property
Public Function ShowDialog(Optional Owner As Variant) As Long
Dim r As String
Dim p As Variant
r = WfcDialog(WfcDialogKind(), Title, InitialDirectory, FileName, Filter,)VB"
    R"VB( DefaultExt, FilterIndex, 0, 0)
p = Split(r, Chr(1))
If p(0) = "1" Then
FileName = p(1)
FilterIndex = CLng(p(2))
ShowDialog = 1
Else
ShowDialog = 2
End If
End Function
Public Sub Reset()
Filter = ""
FilterIndex = 1
InitialDirectory = ""
Title = ""
FileName = ""
DefaultExt = ""
End Sub
Private Function WfcDialogKind() As String
If TypeName(Me) = "SaveFileDialog" Then
WfcDialogKind = "save"
Else
WfcDialogKind = "open"
End If
End Function
)VB";

inline constexpr std::string_view kColorDialogSource =
    R"VB(Public Color As Long
Public AllowFullOpen As Boolean
Public AnyColor As Boolean
Public FullOpen As Boolean
Public SolidColorOnly As Boolean
Public ShowHelp As Boolean
Private Sub Class_Initialize()
AllowFullOpen = True
End Sub
Public Function ShowDialog(Optional Owner As Variant) As Long
Dim r As String
Dim p As Variant
r = WfcDialog("color", "", "", "", "", "", 1, 0, Color)
p = Split(r, Chr(1))
If p(0) = "1" Then
Color = CLng(p(3))
ShowDialog = 1
Else
ShowDialog = 2
End If
End Function
)VB";

inline constexpr std::string_view kFontDialogSource =
    R"VB(Public FontName As String
Public FontSize As Single
Public FontBold As Boolean
Public FontItalic As Boolean
Public FontUnderline As Boolean
Public FontStrikeout As Boolean
Public Color As Long
Public ShowColor As Boolean
Public ShowEffects As Boolean
Public ShowHelp As Boolean
Private Sub Class_Initialize()
FontName = "MS Sans Serif"
FontSize = 8
ShowEffects = True
End Sub
Public Function ShowDialog(Optional Owner As Variant) As Long
Dim r As String
Dim p As Variant
r = WfcDialog("font", "", "", FontName, "", "", 1, 0, Color, FontName,)VB"
    R"VB( FontSize, FontBold, FontItalic)
p = Split(r, Chr(1))
If p(0) = "1" Then
FontName = p(4)
FontSize = CSng(p(5))
FontBold = (p(6) = "1")
FontItalic = (p(7) = "1")
Color = CLng(p(3))
ShowDialog = 1
Else
ShowDialog = 2
End If
End Function
)VB";

// ADODB over SQLite (wfc-adodb): Connection, Command, Recordset, Fields and
// Field, written in VB over the native helper WfcAdo (ado_helper.cpp).
inline constexpr std::string_view kAdoConnectionSource =
    R"VB(Private h As Long
Public ConnectionString As String
Public Provider As String
Public CursorLocation As Long
Public CommandTimeout As Long
Public Property Get State() As Long
If h <> 0 Then State = 1
End Property
Public Property Get Version() As String
Version = "2.8"
End Property
Public Property Get WfcEngine() As String
WfcEngine = "SQLite " & WfcAdo(8, h)
End Property
Public Sub Open(Optional ByVal ConnectionString As String = "",)VB"
    R"VB( Optional UserID As String = "",)VB"
    R"VB( Optional Password As String = "", Optional Options As Long = -1)
If h <> 0 Then Err.Clear: Err.Raise 3705, "ADODB.Connection", "Operation)VB"
    R"VB( is not allowed when the)VB"
    R"VB( object is open."
If ConnectionString = "" Then
ConnectionString = Me.ConnectionString
Else
Me.ConnectionString = ConnectionString
End If
h = WfcAdo(1, 0, ConnectionString)
End Sub
Public Sub Close()
Dim r As Long
If h = 0 Then Err.Clear: Err.Raise 3704, "ADODB.Connection", "Operation is)VB"
    R"VB( not allowed when the)VB"
    R"VB( object is closed."
r = WfcAdo(2, h)
h = 0
End Sub
Public Function WfcExec(ByVal sql As String, params As Variant) As Variant
WfcExec = WfcAdo(3, h, sql, params)
End Function
Public Function WfcExecRs(ByVal sql As String, ByVal lock As Long))VB"
    R"VB( As Object
Dim r As Variant, rs As New WfcAdoRecordset, u As Long
If h = 0 Then Err.Clear: Err.Raise 3704, "ADODB.Connection", "Operation is)VB"
    R"VB( not allowed when the)VB"
    R"VB( object is closed."
If lock > 1 Then u = 1
r = WfcAdo(3, h, sql, Array(), u)
rs.Attach r(0), Me
Set WfcExecRs = rs
End Function
Public Function Execute(ByVal CommandText As String,)VB"
    R"VB( Optional RecordsAffected As Variant,)VB"
    R"VB( Optional Options As Long = -1) As Object
Dim r As Variant, rs As New WfcAdoRecordset
r = WfcAdo(3, h, CommandText, Array())
rs.Attach r(0), Me
If Not IsMissing(RecordsAffected) Then RecordsAffected = r(1)
Set Execute = rs
End Function
Public Function BeginTrans() As Long
BeginTrans = WfcAdo(4, h)
End Function
Public Sub CommitTrans()
Dim r As Long
r = WfcAdo(5, h)
End Sub
Public Sub RollbackTrans()
Dim r As Long
r = WfcAdo(6, h)
End Sub
Private Sub Class_Terminate()
Dim r As Long
If h <> 0 Then r = WfcAdo(2, h)
End Sub
)VB";

inline constexpr std::string_view kAdoCommandSource =
    R"VB(Private cn As Object
Public CommandText As String
Public CommandType As Long
Public CommandTimeout As Long
Public Prepared As Boolean
Private ps As Object
Private Sub Class_Initialize()
CommandTimeout = 30
End Sub
Public Property Get ActiveConnection() As Object
Set ActiveConnection = cn
End Property
Public Property Set ActiveConnection(c As Object)
Set cn = c
End Property
Public Property Get Parameters() As Object
If ps Is Nothing Then Set ps = New WfcAdoParameters
Set Parameters = ps
End Property
Public Function CreateParameter(Optional ByVal Name As String = "",)VB"
    R"VB( Optional ByVal DataType As Long = 0,)VB"
    R"VB( Optional ByVal Direction As Long = 1,)VB"
    R"VB( Optional ByVal Size As Long = 0,)VB"
    R"VB( Optional ByVal Value As Variant) As Object
Dim p As New WfcAdoParameter
p.Name = Name
p.Init DataType, Direction, Size
If Not IsMissing(Value) Then p.Value = Value
Set CreateParameter = p
End Function
Public Function Execute(Optional RecordsAffected As Variant,)VB"
    R"VB( Optional Parameters As Variant, Optional Options As Long = -1))VB"
    R"VB( As Object
Dim r As Variant, rs As New WfcAdoRecordset
If cn Is Nothing Then Err.Clear: Err.Raise 3709, "ADODB.Command", "The)VB"
    R"VB( connection cannot be used)VB"
    R"VB( to perform this operation. It is either closed or invalid in)VB"
    R"VB( this context."
If Not IsMissing(Parameters) Then
r = cn.WfcExec(CommandText, Parameters)
ElseIf ps Is Nothing Then
r = cn.WfcExec(CommandText, Array())
Else
r = cn.WfcExec(CommandText, ps.WfcValues())
End If
rs.Attach r(0), cn
If Not IsMissing(RecordsAffected) Then RecordsAffected = r(1)
Set Execute = rs
End Function
)VB";

// ADODB Command.Parameters: values bind to the ? markers in order.
inline constexpr std::string_view kAdoParametersSource =
    R"VB(Private a() As Variant
Private n As Long
Public Property Get Count() As Long
Count = n
End Property
Public Sub Append(p As Object)
n = n + 1
ReDim Preserve a(1 To n)
Set a(n) = p
End Sub
Public Sub Delete(Index As Variant)
Dim i As Long, k As Long
k = Locate(Index)
For i = k To n - 1
Set a(i) = a(i + 1)
Next i
n = n - 1
If n > 0 Then ReDim Preserve a(1 To n)
End Sub
Public Sub Refresh()
End Sub
Private Function Locate(Index As Variant) As Long
Dim i As Long
If VarType(Index) = vbString Then
For i = 1 To n
If LCase(a(i).Name) = LCase(Index) Then
Locate = i
Exit Function
End If
Next i
)VB"
    R"VB(Err.Clear: Err.Raise 3265, "ADODB.Command", "Item cannot be found)VB"
    R"VB( in the collection)VB"
    R"VB( corresponding to the requested name or ordinal."
End If
i = CLng(Index) + 1
If i < 1 Or i > n Then Err.Clear: Err.Raise 3265, "ADODB.Command", "Item)VB"
    R"VB( cannot be)VB"
    R"VB( found in the collection corresponding to the requested)VB"
    R"VB( name or ordinal."
Locate = i
End Function
Public Function Item(Index As Variant) As Object
Attribute Item.VB_UserMemId = 0
Set Item = a(Locate(Index))
End Function
Public Function WfcValues() As Variant
Dim r() As Variant, i As Long
If n = 0 Then
WfcValues = Array()
Else
ReDim r(0 To n - 1)
For i = 1 To n
r(i - 1) = a(i).Value
Next i
WfcValues = r
End If
End Function
Public Function WfcItems() As Variant
Dim r() As Variant, i As Long
If n = 0 Then
WfcItems = Array()
Else
ReDim r(1 To n)
For i = 1 To n
Set r(i) = a(i)
Next i
WfcItems = r
End If
End Function
)VB";

inline constexpr std::string_view kAdoParameterSource =
    R"VB(Private t As Long
Private v As Variant
Public Name As String
Public Direction As Long
Public Size As Long
Public Attributes As Long
Public Precision As Long
Public NumericScale As Long
Public Sub Init(ByVal DataType As Long, ByVal Dir As Long,)VB"
    R"VB( ByVal Sz As Long)
t = DataType
Direction = Dir
Size = Sz
End Sub
Public Property Get Type() As Long
Let Type = t
End Property
Public Property Let Type(x As Long)
t = x
End Property
Public Property Get Value() As Variant
Attribute Value.VB_UserMemId = 0
Value = v
End Property
Public Property Let Value(x As Variant)
v = x
End Property
)VB";

inline constexpr std::string_view kAdoRecordsetSource =
    R"VB(Private h As Long
Private cn As Object
Public CursorType As Long
Public LockType As Long
Public CursorLocation As Long
Public PageSize As Long
Public Property Get ActiveConnection() As Object
Set ActiveConnection = cn
End Property
Public Property Set ActiveConnection(c As Object)
Set cn = c
End Property
Public Sub Attach(ByVal rh As Long, ByVal c As Object)
h = rh
Set cn = c
End Sub
Public Function WfcTake() As Long
WfcTake = h
h = 0
End Function
Public Property Get State() As Long
If h <> 0 Then State = WfcAdo(45, h)
End Property
Private Sub Need()
)VB"
    R"VB(If State = 0 Then Err.Clear: Err.Raise 3704, "ADODB.Recordset",)VB"
    R"VB( "Operation is not allowed)VB"
    R"VB( when the object is closed."
)VB"
    R"VB(End Sub
)VB"
    R"VB(Public Sub Open(Optional Source As Variant, Optional)VB"
    R"VB( ActiveConnection As Variant, Optional CursorType As Long = 0,)VB"
    R"VB( Optional LockType As Long = 1, Optional Options As Long = -1)
)VB"
    R"VB(Dim rs As Object, nh As Long, r As Long, sql As String
)VB"
    R"VB(If State <> 0 Then Err.Clear: Err.Raise 3705, "ADODB.Recordset",)VB"
    R"VB( "Operation is not allowed)VB"
    R"VB( when the object is open."
)VB"
    R"VB(If IsMissing(Source) Then
)VB"
    R"VB(If h = 0 Then Err.Clear: Err.Raise 3704, "ADODB.Recordset",)VB"
    R"VB( "Operation is not allowed when)VB"
    R"VB( the object is closed."
)VB"
    R"VB(r = WfcAdo(35, h)
Exit Sub
End If
If Not IsMissing(ActiveConnection) Then
If IsObject(ActiveConnection) Then
Set cn = ActiveConnection
Else
Set cn = CreateObject("ADODB.Connection")
cn.Open CStr(ActiveConnection)
End If
End If
)VB"
    R"VB(If cn Is Nothing Then Err.Clear: Err.Raise 3709,)VB"
    R"VB( "ADODB.Recordset", "The connection cannot)VB"
    R"VB( be used to perform this operation. It is either closed or)VB"
    R"VB( invalid in this context."
)VB"
    R"VB(sql = Trim(CStr(Source))
If Options = 2 Or InStr(sql, " ") = 0 Then sql = "select * from " & sql
Set rs = cn.WfcExecRs(sql, LockType)
nh = rs.WfcTake()
If h <> 0 Then r = WfcAdo(33, h)
h = nh
End Sub
Public Sub Close()
Dim r As Long
Need
r = WfcAdo(33, h)
h = 0
End Sub
Public Property Get Fields() As Object
Dim f As New WfcAdoFields
If h = 0 Then h = WfcAdo(40, 0)
f.Init h, Me
Set Fields = f
End Property
Public Property Get Collect(Index As Variant) As Object
Attribute Collect.VB_UserMemId = 0
Set Collect = Fields.Item(Index)
End Property
Public Property Let Collect(Index As Variant, v As Variant)
Dim f As Object
Set f = Fields.Item(Index)
f.Value = v
End Property
Public Property Get BOF() As Boolean
BOF = WfcAdo(28, h)
End Property
Public Property Get EOF() As Boolean
EOF = WfcAdo(29, h)
End Property
Public Property Get RecordCount() As Long
RecordCount = WfcAdo(30, h)
End Property
Public Property Get AbsolutePosition() As Long
AbsolutePosition = WfcAdo(31, h)
End Property
Public Property Let AbsolutePosition(ByVal v As Long)
Dim i As Long
Need
MoveFirst
For i = 2 To v
MoveNext
Next i
End Property
Public Sub Move(ByVal NumRecords As Long, Optional Start As Variant)
Dim i As Long
Need
If Not IsMissing(Start) Then
If Start = 1 Then MoveFirst
If Start = 2 Then MoveLast
End If
For i = 1 To Abs(NumRecords)
If NumRecords > 0 Then
MoveNext
Else
MovePrevious
End If
Next i
End Sub
)VB"
    R"VB(Public Function Supports(ByVal CursorOptions As Long) As Boolean
Supports = True
End Function
Public Function GetString(Optional ByVal StringFormat As Long = 2,)VB"
    R"VB( Optional ByVal NumRows As Long = -1,)VB"
    R"VB( Optional ByVal ColumnDelimeter As String = vbTab,)VB"
    R"VB( Optional ByVal RowDelimeter As String = vbCr,)VB"
    R"VB( Optional ByVal NullExpr As String = "") As String
Dim s As String, i As Long, nf As Long, n As Long, v As Variant
Need
nf = WfcAdo(20, h)
Do While Not WfcAdo(28, h) And Not WfcAdo(29, h)
If NumRows >= 0 And n >= NumRows Then Exit Do
For i = 0 To nf - 1
v = WfcAdo(23, h, i)
If IsNull(v) Then v = NullExpr
s = s & v
If i < nf - 1 Then s = s & ColumnDelimeter
Next i
s = s & RowDelimeter
n = n + 1
MoveNext
Loop
GetString = s
End Function
Public Property Get Filter() As Variant
Filter = WfcAdo(44, h)
End Property
Public Property Let Filter(v As Variant)
Dim r As Long
r = WfcAdo(42, h, CStr(v))
End Property
Public Property Get Bookmark() As Variant
Bookmark = WfcAdo(50, h)
End Property
Public Property Let Bookmark(v As Variant)
Dim r As Long
r = WfcAdo(51, h, CLng(v))
End Property
Public Property Get Sort() As String
Sort = WfcAdo(47, h)
End Property
Public Property Let Sort(v As String)
Dim r As Long
r = WfcAdo(46, h, v)
End Property
Public Sub MoveFirst()
Dim r As Long
r = WfcAdo(24, h)
End Sub
Public Sub MoveLast()
Dim r As Long
r = WfcAdo(25, h)
End Sub
Public Sub MoveNext()
Dim r As Long
r = WfcAdo(26, h)
End Sub
Public Sub MovePrevious()
Dim r As Long
r = WfcAdo(27, h)
End Sub
Public Sub AddNew()
Dim r As Long
r = WfcAdo(36, h)
End Sub
Public Sub Update()
Dim r As Long
r = WfcAdo(37, h)
End Sub
Public Sub CancelUpdate()
Dim r As Long
r = WfcAdo(39, h)
End Sub
Public Sub Delete()
Dim r As Long
r = WfcAdo(38, h)
End Sub
)VB"
    R"VB(Public Sub Find(Criteria As String, Optional SkipRows As Long)VB"
    R"VB( = 0, Optional SearchDirection As Long = 1, Optional Start As)VB"
    R"VB( Variant)
)VB"
    R"VB(Dim r As Long
r = WfcAdo(43, h, Criteria, SkipRows, SearchDirection)
End Sub
)VB"
    R"VB(Public Function GetRows(Optional Rows As Long = -1, Optional)VB"
    R"VB( Start As Variant, Optional Fields As Variant) As Variant
)VB"
    R"VB(Dim a() As Variant, nf As Long, n As Long, i As Long, j As)VB"
    R"VB( Long
)VB"
    R"VB(Need
nf = WfcAdo(20, h)
)VB"
    R"VB(If WfcAdo(29, h) Or WfcAdo(28, h) Then Err.Clear: Err.Raise 3021,)VB"
    R"VB( "ADODB.Recordset",)VB"
    R"VB( "Either BOF or EOF is True, or the current record has been)VB"
    R"VB( deleted. Requested operation requires a current record."
)VB"
    R"VB(n = WfcAdo(30, h) - WfcAdo(31, h) + 1
If Rows >= 0 And Rows < n Then n = Rows
ReDim a(0 To nf - 1, 0 To n - 1)
For j = 0 To n - 1
For i = 0 To nf - 1
a(i, j) = WfcAdo(23, h, i)
Next i
MoveNext
Next j
GetRows = a
End Function
Private Sub Class_Terminate()
Dim r As Long
If h <> 0 Then r = WfcAdo(33, h)
End Sub
)VB";

inline constexpr std::string_view kAdoFieldsSource =
    R"VB(Private rh As Long
Private owner As Object
Public Sub Init(ByVal h As Long, ByVal o As Object)
rh = h
Set owner = o
End Sub
Public Property Get Count() As Long
Count = WfcAdo(20, rh)
End Property
)VB"
    R"VB(Public Sub Append(FieldName As String, FieldType As Long,)VB"
    R"VB( Optional DefinedSize As Long = 0, Optional Attrib As Long =)VB"
    R"VB( -1)
)VB"
    R"VB(Dim r As Long
r = WfcAdo(34, rh, FieldName, FieldType, DefinedSize)
End Sub
Public Function Item(Index As Variant) As Object
Attribute Item.VB_UserMemId = 0
Dim f As New WfcAdoField, i As Long
If VarType(Index) = vbString Then
i = WfcAdo(32, rh, Index)
)VB"
    R"VB(If i < 0 Then Err.Clear: Err.Raise 3265, "ADODB.Recordset", "Item)VB"
    R"VB( cannot be found in the)VB"
    R"VB( collection corresponding to the requested name or ordinal."
)VB"
    R"VB(Else
i = CLng(Index)
End If
f.Init rh, i, owner
Set Item = f
End Function
Public Function WfcItems() As Variant
Dim r() As Variant, i As Long, n As Long
n = WfcAdo(20, rh)
If n = 0 Then
WfcItems = Array()
Else
ReDim r(1 To n)
For i = 1 To n
Set r(i) = Item(i - 1)
Next i
WfcItems = r
End If
End Function
)VB";

inline constexpr std::string_view kAdoFieldSource =
    R"VB(Private rh As Long
Private ix As Long
Private owner As Object
Public Sub Init(ByVal h As Long, ByVal i As Long, ByVal o As Object)
Set owner = o
rh = h
ix = i
End Sub
Public Property Get Name() As String
Name = WfcAdo(21, rh, ix)
End Property
Public Property Get Type() As Long
Let Type = WfcAdo(48, rh, ix)
End Property
Public Property Get DefinedSize() As Long
DefinedSize = WfcAdo(49, rh, ix)
End Property
Public Property Get Value() As Variant
Attribute Value.VB_UserMemId = 0
Value = WfcAdo(23, rh, ix)
End Property
Public Property Let Value(v As Variant)
Dim r As Long
r = WfcAdo(41, rh, ix, v)
End Property
)VB";

}  // namespace wfc::detail

#endif  // WFC_INTERPRETER_BUILTIN_CLASS_SOURCES_HPP
