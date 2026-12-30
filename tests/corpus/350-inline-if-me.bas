Attribute VB_Name = "MeMain"
Sub Main()
    MeForm.Rename "Second"
    Print MeForm.Caption; "/"; MeForm.Tag
    MeForm.Rename "Second"
    Print MeForm.Caption; "/"; MeForm.Tag
    Unload MeForm
End Sub
