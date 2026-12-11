VERSION 5.00
Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0"; "MSCOMCTL.OCX"
Object = "{86CF1D34-0C5F-11D2-A9FC-0000F8754DA1}#2.0#0"; "MSCOMCT2.OCX"
Begin VB.Form Form1 
   ClientHeight    =   7000
   ClientWidth     =   7000
   ScaleHeight     =   7000
   ScaleWidth      =   7000
   Begin MSComctlLib.ImageList Iml 
      Height          =   700
      Left            =   0
      Top             =   0
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      BackColor       =   -2147483643
      ImageWidth      =   24
      ImageHeight     =   24
      MaskColor       =   12632256
      UseMaskColor    =   0   'False
      _Version        =   393216
      BeginProperty Images {00000000-0000-0000-0000-000000000000} 
         NumListImages   =   3
         BeginProperty ListImage1 {00000000-0000-0000-0000-000000000000} 
            Picture         =   "277-comctl-saved.frx":0000
            Key             =   ""
         EndProperty
         BeginProperty ListImage2 {00000000-0000-0000-0000-000000000000} 
            Picture         =   "277-comctl-saved.frx":02E2
            Key             =   "two"
         EndProperty
         BeginProperty ListImage3 {00000000-0000-0000-0000-000000000000} 
            Picture         =   "277-comctl-saved.frx":05C4
            Key             =   "three"
            Object.Tag      =   "tg"
         EndProperty
      EndProperty
   End
   Begin MSComctlLib.TabStrip Tab 
      Height          =   700
      Left            =   50
      Top             =   700
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      TabWidthStyle   =   2
      MultiRow        =   -1  'True
      Style           =   1
      ShowTips        =   0   'False
      TabFixedWidth   =   2540
      TabFixedHeight  =   529
      HotTracking     =   -1  'True
      MultiSelect     =   -1  'True
      Placement       =   1
      Separators      =   -1  'True
      TabMinWidth     =   1270
      _Version        =   393216
      BeginProperty Tabs {00000000-0000-0000-0000-000000000000} 
         NumTabs         =   3
         BeginProperty Tab1 {00000000-0000-0000-0000-000000000000} 
            Caption         =   "One"
            Key             =   "k1"
            Object.Tag      =   "t1"
            Object.ToolTipText=   "tip"
            ImageVarType    =   2
         EndProperty
         BeginProperty Tab2 {00000000-0000-0000-0000-000000000000} 
            Caption         =   "T&wo"
            Key             =   "k2"
            ImageVarType    =   2
            ImageIndex      =   2
         EndProperty
         BeginProperty Tab3 {00000000-0000-0000-0000-000000000000} 
            ImageVarType    =   8
            ImageKey        =   "three"
         EndProperty
      EndProperty
   End
   Begin MSComctlLib.StatusBar Sta 
      Height          =   700
      Left            =   100
      Top             =   1400
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      Style           =   1
      SimpleText      =   "simple"
      ShowTips        =   0   'False
      _Version        =   393216
      BeginProperty Panels {00000000-0000-0000-0000-000000000000} 
         NumPanels       =   4
         BeginProperty Panel1 {00000000-0000-0000-0000-000000000000} 
            Text            =   "One"
            Object.Tag      =   "pt"
            TextSave        =   "One"
            Key             =   "p1"
            Object.ToolTipText=   "ptip"
         EndProperty
         BeginProperty Panel2 {00000000-0000-0000-0000-000000000000} 
            Style           =   6
            Alignment       =   2
            AutoSize        =   1
            Bevel           =   2
            Object.Width    =   5080
            MinWidth        =   2540
            TextSave        =   "1/1/2000"
            Key             =   "p2"
         EndProperty
         BeginProperty Panel3 {00000000-0000-0000-0000-000000000000} 
            Enabled         =   0   'False
            Visible         =   0   'False
            Bevel           =   0
            Object.Width    =   1270
            MinWidth        =   635
         EndProperty
         BeginProperty Panel4 {00000000-0000-0000-0000-000000000000} 
            Style           =   1
            AutoSize        =   2
            Object.Width    =   1270
         EndProperty
      EndProperty
   End
   Begin MSComctlLib.Toolbar Too 
      ImageList       =   "Iml"
      Height          =   700
      Left            =   150
      Top             =   2100
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      ButtonWidth     =   1270
      ButtonHeight    =   1016
      ToolTips        =   0   'False
      AllowCustomize  =   0   'False
      Wrappable       =   0   'False
      Appearance      =   0
      HelpContextID   =   12
      Style           =   1
      TextAlignment   =   1
      _Version        =   393216
      BeginProperty Buttons {00000000-0000-0000-0000-000000000000} 
         NumButtons      =   6
         BeginProperty Button1 {00000000-0000-0000-0000-000000000000} 
            Caption         =   "One"
            Key             =   "b1"
            Object.Tag      =   "bt"
            Object.ToolTipText=   "btip"
            Style           =   5
            BeginProperty ButtonMenus {00000000-0000-0000-0000-000000000000} 
               NumButtonMenus  =   2
               BeginProperty ButtonMenu1 {00000000-0000-0000-0000-000000000000} 
                  Key             =   "m1"
                  Text            =   "Menu"
                  Object.Tag      =   "mt"
               EndProperty
               BeginProperty ButtonMenu2 {00000000-0000-0000-0000-000000000000} 
                  Enabled         =   0   'False
                  Object.Visible  =   0   'False
                  Text            =   "M2"
               EndProperty
            EndProperty
         EndProperty
         BeginProperty Button2 {00000000-0000-0000-0000-000000000000} 
            Enabled         =   0   'False
            Object.Visible  =   0   'False
            Caption         =   "Two"
            Key             =   "b2"
            Description     =   "d"
            Style           =   1
            Value           =   1
            MixedState      =   -1  'True
            ImageIndex      =   2
         EndProperty
         BeginProperty Button3 {00000000-0000-0000-0000-000000000000} 
            Style           =   3
         EndProperty
         BeginProperty Button4 {00000000-0000-0000-0000-000000000000} 
            Style           =   4
            Object.Width    =   2540
         EndProperty
         BeginProperty Button5 {00000000-0000-0000-0000-000000000000} 
            Style           =   2
            Value           =   1
            ImageKey        =   "two"
         EndProperty
         BeginProperty Button6 {00000000-0000-0000-0000-000000000000} 
            Style           =   2
         EndProperty
      EndProperty
      BorderStyle     =   1
   End
   Begin MSComctlLib.ListView Lst 
      SmallIcons      =   "Iml"
      ColHdrIcons     =   "Iml"
      Height          =   700
      Left            =   200
      Top             =   2800
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      SortKey         =   1
      View            =   3
      Arrange         =   2
      LabelEdit       =   1
      SortOrder       =   -1  'True
      Sorted          =   -1  'True
      MultiSelect     =   -1  'True
      LabelWrap       =   0   'False
      HideSelection   =   0   'False
      HideColumnHeaders=   -1  'True
      AllowReorder    =   -1  'True
      Checkboxes      =   -1  'True
      FlatScrollBar   =   -1  'True
      FullRowSelect   =   -1  'True
      GridLines       =   -1  'True
      HotTracking     =   -1  'True
      HoverSelection  =   -1  'True
      TextBackground  =   -1  'True
      _Version        =   393217
      ForeColor       =   255
      BackColor       =   65535
      BorderStyle     =   0
      Appearance      =   0
      NumItems        =   3
      BeginProperty ColumnHeader(1) {00000000-0000-0000-0000-000000000000} 
         Key             =   "c1"
         Object.Tag      =   "ct"
         Text            =   "One"
         Object.Width    =   2540
      EndProperty
      BeginProperty ColumnHeader(2) {00000000-0000-0000-0000-000000000000} 
         Alignment       =   2
         SubItemIndex    =   1
         Key             =   "c2"
         Text            =   "Two"
         Object.Width    =   1270
      EndProperty
      BeginProperty ColumnHeader(3) {00000000-0000-0000-0000-000000000000} 
         Alignment       =   1
         SubItemIndex    =   2
         Text            =   "Three"
         Object.Width    =   1000
      EndProperty
   End
   Begin MSComctlLib.TreeView Tre 
      Height          =   700
      Left            =   250
      Top             =   3500
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      _Version        =   393217
      HideSelection   =   0   'False
      Indentation     =   529
      LabelEdit       =   1
      LineStyle       =   1
      PathSeparator   =   "/"
      Sorted          =   -1  'True
      Style           =   6
      Checkboxes      =   -1  'True
      FullRowSelect   =   -1  'True
      HotTracking     =   -1  'True
      Scroll          =   0   'False
      SingleSel       =   -1  'True
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin MSComctlLib.Slider Sld 
      Height          =   700
      Left            =   300
      Top             =   4200
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      _Version        =   393216
      BorderStyle     =   1
      Orientation     =   1
      LargeChange     =   20
      SmallChange     =   2
      Min             =   5
      Max             =   50
      SelectRange     =   -1  'True
      SelStart        =   10
      SelLength       =   7
      TickStyle       =   2
      TickFrequency   =   5
      Value           =   30
      TextPosition    =   1
   End
   Begin MSComctlLib.ProgressBar Prg 
      Height          =   700
      Left            =   350
      Top             =   4900
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      _Version        =   393216
      BorderStyle     =   1
      Appearance      =   0
      Min             =   1e-4
      Max             =   250
      Orientation     =   1
      Scrolling       =   1
   End
   Begin MSComctlLib.ImageCombo Cbo 
      Height          =   700
      Left            =   400
      Top             =   5600
      Width           =   4000
      _ExtentX        =   7056
      _ExtentY        =   1235
      _Version        =   393216
      ForeColor       =   255
      BackColor       =   65535
      Indentation     =   2
      Locked          =   -1  'True
      Text            =   "txt"
   End
   Begin MSComCtl2.DTPicker Dtp 
      Height          =   375
      Left            =   100
      Top             =   2000
      Width           =   2000
      _ExtentX        =   3528
      _ExtentY        =   661
      _Version        =   393216
      CheckBox        =   -1  'True
      CustomFormat    =   "yy-MM"
      DateIsNull      =   -1  'True
      Format          =   662831107
      UpDown          =   -1  'True
      CurrentDate     =   36925
      MaxDate         =   40000
      MinDate         =   30000
   End
   Begin MSComCtl2.DTPicker Dt2 
      Height          =   375
      Left            =   100
      Top             =   2400
      Width           =   2000
      _Version        =   393216
      Format          =   61800449
      CurrentDate     =   36925.5
   End
   Begin MSComCtl2.MonthView Mon 
      Height          =   2370
      Left            =   100
      Top             =   3000
      Width           =   2700
      _Version        =   393216
      ForeColor       =   255
      BackColor       =   65535
      MaxSelCount     =   9
      MonthColumns    =   2
      MultiSelect     =   -1  'True
      ShowToday       =   0   'False
      StartOfWeek     =   61800450
      CurrentDate     =   36925
   End
   Begin MSComCtl2.FlatScrollBar Fla 
      Height          =   300
      Left            =   100
      Top             =   5500
      Width           =   2700
      _Version        =   393216
      Appearance      =   2
      Arrows          =   65537
      Max             =   50
      LargeChange     =   5
      Orientation     =   155451393
      Value           =   7
   End
   Begin MSComCtl2.UpDown Upd 
      Height          =   300
      Left            =   2850
      Top             =   6000
      Width           =   240
      _Version        =   393216
      Value           =   7
      AutoBuddy       =   -1  'True
      BuddyControl    =   "Txt"
      BuddyDispid     =   196609
      OrigLeft        =   100
      Max             =   50
      Increment       =   3
      SyncBuddy       =   -1  'True
      BuddyProperty   =   65547
      Enabled         =   -1  'True
   End
   Begin VB.TextBox Txt 
      Height          =   300
      Left            =   100
      Top             =   6000
      Width           =   2700
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' The state the form designer saves for the common controls. The expected
' output is what MSCOMCTL.OCX and MSCOMCT2.OCX make of the same entries when
' they load them from a property bag (sizes: himetric to twips).
Private Sub Form_Load()
    First
    Second
    Unload Me
End Sub
Private Sub First()
    Ev "Iml.BackColor = " & CLng(Iml.BackColor)
    Ev "Iml.ImageWidth = " & CLng(Iml.ImageWidth)
    Ev "Iml.ImageHeight = " & CLng(Iml.ImageHeight)
    Ev "Iml.MaskColor = " & CLng(Iml.MaskColor)
    Ev "Iml.UseMaskColor = " & Iml.UseMaskColor
    Ev "Iml(1).Key = " & Iml.ListImages(1).Key
    Ev "Iml(1).Tag = " & Iml.ListImages(1).Tag
    Ev "Iml(1).Index = " & CLng(Iml.ListImages(1).Index)
    Ev "Iml(2).Key = " & Iml.ListImages(2).Key
    Ev "Iml(2).Tag = " & Iml.ListImages(2).Tag
    Ev "Iml(2).Index = " & CLng(Iml.ListImages(2).Index)
    Ev "Iml(3).Key = " & Iml.ListImages(3).Key
    Ev "Iml(3).Tag = " & Iml.ListImages(3).Tag
    Ev "Iml(3).Index = " & CLng(Iml.ListImages(3).Index)
    Ev "Tab.TabWidthStyle = " & CLng(Tab.TabWidthStyle)
    Ev "Tab.MultiRow = " & Tab.MultiRow
    Ev "Tab.Style = " & CLng(Tab.Style)
    Ev "Tab.ShowTips = " & Tab.ShowTips
    Ev "Tab.TabFixedWidth = " & CLng(Tab.TabFixedWidth)
    Ev "Tab.TabFixedHeight = " & CLng(Tab.TabFixedHeight)
    Ev "Tab.HotTracking = " & Tab.HotTracking
    Ev "Tab.MultiSelect = " & Tab.MultiSelect
    Ev "Tab.Placement = " & CLng(Tab.Placement)
    Ev "Tab.Separators = " & Tab.Separators
    Ev "Tab.TabMinWidth = " & CLng(Tab.TabMinWidth)
    Ev "Tab.TabStyle = " & CLng(Tab.TabStyle)
    Ev "Tab(1).Caption = " & Tab.Tabs(1).Caption
    Ev "Tab(1).Key = " & Tab.Tabs(1).Key
    Ev "Tab(1).Tag = " & Tab.Tabs(1).Tag
    Ev "Tab(1).ToolTipText = " & Tab.Tabs(1).ToolTipText
    Ev "Tab(1).Image = " & CLng(Tab.Tabs(1).Image)
    Ev "Tab(1).Index = " & CLng(Tab.Tabs(1).Index)
    Ev "Tab(1).Selected = " & Tab.Tabs(1).Selected
    Ev "Tab(1).HighLighted = " & Tab.Tabs(1).HighLighted
    Ev "Tab(2).Caption = " & Tab.Tabs(2).Caption
    Ev "Tab(2).Key = " & Tab.Tabs(2).Key
    Ev "Tab(2).Tag = " & Tab.Tabs(2).Tag
    Ev "Tab(2).ToolTipText = " & Tab.Tabs(2).ToolTipText
    Ev "Tab(2).Image = " & CLng(Tab.Tabs(2).Image)
    Ev "Tab(2).Index = " & CLng(Tab.Tabs(2).Index)
    Ev "Tab(2).HighLighted = " & Tab.Tabs(2).HighLighted
    Ev "Tab(3).Caption = " & Tab.Tabs(3).Caption
    Ev "Tab(3).Key = " & Tab.Tabs(3).Key
    Ev "Tab(3).Tag = " & Tab.Tabs(3).Tag
    Ev "Tab(3).ToolTipText = " & Tab.Tabs(3).ToolTipText
    Ev "Tab(3).Image = " & Tab.Tabs(3).Image
    Ev "Tab(3).Index = " & CLng(Tab.Tabs(3).Index)
    Ev "Tab(3).HighLighted = " & Tab.Tabs(3).HighLighted
    Ev "Sta.Style = " & CLng(Sta.Style)
    Ev "Sta.SimpleText = " & Sta.SimpleText
    Ev "Sta.ShowTips = " & Sta.ShowTips
    Ev "Sta(1).Text = " & Sta.Panels(1).Text
    Ev "Sta(1).Key = " & Sta.Panels(1).Key
    Ev "Sta(1).Tag = " & Sta.Panels(1).Tag
    Ev "Sta(1).ToolTipText = " & Sta.Panels(1).ToolTipText
    Ev "Sta(1).Style = " & CLng(Sta.Panels(1).Style)
    Ev "Sta(1).Alignment = " & CLng(Sta.Panels(1).Alignment)
    Ev "Sta(1).AutoSize = " & CLng(Sta.Panels(1).AutoSize)
    Ev "Sta(1).Bevel = " & CLng(Sta.Panels(1).Bevel)
    Ev "Sta(1).Width = " & CLng(Sta.Panels(1).Width)
    Ev "Sta(1).MinWidth = " & CLng(Sta.Panels(1).MinWidth)
    Ev "Sta(1).Enabled = " & Sta.Panels(1).Enabled
    Ev "Sta(1).Visible = " & Sta.Panels(1).Visible
    Ev "Sta(1).Index = " & CLng(Sta.Panels(1).Index)
    Ev "Sta(2).Text = " & Sta.Panels(2).Text
    Ev "Sta(2).Key = " & Sta.Panels(2).Key
    Ev "Sta(2).Tag = " & Sta.Panels(2).Tag
    Ev "Sta(2).ToolTipText = " & Sta.Panels(2).ToolTipText
    Ev "Sta(2).Style = " & CLng(Sta.Panels(2).Style)
    Ev "Sta(2).Alignment = " & CLng(Sta.Panels(2).Alignment)
    Ev "Sta(2).AutoSize = " & CLng(Sta.Panels(2).AutoSize)
    Ev "Sta(2).Bevel = " & CLng(Sta.Panels(2).Bevel)
    Ev "Sta(2).Width = " & CLng(Sta.Panels(2).Width)
    Ev "Sta(2).MinWidth = " & CLng(Sta.Panels(2).MinWidth)
    Ev "Sta(2).Enabled = " & Sta.Panels(2).Enabled
    Ev "Sta(2).Visible = " & Sta.Panels(2).Visible
    Ev "Sta(2).Index = " & CLng(Sta.Panels(2).Index)
    Ev "Sta(3).Text = " & Sta.Panels(3).Text
    Ev "Sta(3).Key = " & Sta.Panels(3).Key
    Ev "Sta(3).Tag = " & Sta.Panels(3).Tag
    Ev "Sta(3).ToolTipText = " & Sta.Panels(3).ToolTipText
    Ev "Sta(3).Style = " & CLng(Sta.Panels(3).Style)
    Ev "Sta(3).Alignment = " & CLng(Sta.Panels(3).Alignment)
    Ev "Sta(3).AutoSize = " & CLng(Sta.Panels(3).AutoSize)
    Ev "Sta(3).Bevel = " & CLng(Sta.Panels(3).Bevel)
    Ev "Sta(3).Width = " & CLng(Sta.Panels(3).Width)
    Ev "Sta(3).MinWidth = " & CLng(Sta.Panels(3).MinWidth)
    Ev "Sta(3).Enabled = " & Sta.Panels(3).Enabled
    Ev "Sta(3).Visible = " & Sta.Panels(3).Visible
    Ev "Sta(3).Index = " & CLng(Sta.Panels(3).Index)
    Ev "Sta(4).Text = " & Sta.Panels(4).Text
    Ev "Sta(4).Key = " & Sta.Panels(4).Key
    Ev "Sta(4).Tag = " & Sta.Panels(4).Tag
    Ev "Sta(4).ToolTipText = " & Sta.Panels(4).ToolTipText
    Ev "Sta(4).Style = " & CLng(Sta.Panels(4).Style)
    Ev "Sta(4).Alignment = " & CLng(Sta.Panels(4).Alignment)
    Ev "Sta(4).AutoSize = " & CLng(Sta.Panels(4).AutoSize)
    Ev "Sta(4).Bevel = " & CLng(Sta.Panels(4).Bevel)
    Ev "Sta(4).Width = " & CLng(Sta.Panels(4).Width)
    Ev "Sta(4).MinWidth = " & CLng(Sta.Panels(4).MinWidth)
    Ev "Sta(4).Enabled = " & Sta.Panels(4).Enabled
    Ev "Sta(4).Visible = " & Sta.Panels(4).Visible
    Ev "Sta(4).Index = " & CLng(Sta.Panels(4).Index)
    Ev "Too.ButtonWidth = " & CLng(Too.ButtonWidth)
    Ev "Too.ButtonHeight = " & CLng(Too.ButtonHeight)
    Ev "Too.ShowTips = " & Too.ShowTips
    Ev "Too.AllowCustomize = " & Too.AllowCustomize
    Ev "Too.Wrappable = " & Too.Wrappable
    Ev "Too.Appearance = " & CLng(Too.Appearance)
    Ev "Too.HelpContextID = " & CLng(Too.HelpContextID)
    Ev "Too.HelpFile = " & Too.HelpFile
    Ev "Too.Style = " & CLng(Too.Style)
    Ev "Too.TextAlignment = " & CLng(Too.TextAlignment)
    Ev "Too.BorderStyle = " & CLng(Too.BorderStyle)
    Ev "Too(1).Caption = " & Too.Buttons(1).Caption
    Ev "Too(1).Key = " & Too.Buttons(1).Key
    Ev "Too(1).Tag = " & Too.Buttons(1).Tag
    Ev "Too(1).ToolTipText = " & Too.Buttons(1).ToolTipText
    Ev "Too(1).Description = " & Too.Buttons(1).Description
    Ev "Too(1).Style = " & CLng(Too.Buttons(1).Style)
    Ev "Too(1).Visible = " & Too.Buttons(1).Visible
    Ev "Too(1).Image = " & CLng(Too.Buttons(1).Image)
    Ev "Too(1).Index = " & CLng(Too.Buttons(1).Index)
    Ev "menu1.Text = " & Too.Buttons(1).ButtonMenus(1).Text
    Ev "menu1.Key = " & Too.Buttons(1).ButtonMenus(1).Key
    Ev "menu1.Tag = " & Too.Buttons(1).ButtonMenus(1).Tag
    Ev "menu1.Enabled = " & Too.Buttons(1).ButtonMenus(1).Enabled
    Ev "menu1.Visible = " & Too.Buttons(1).ButtonMenus(1).Visible
    Ev "menu1.Index = " & CLng(Too.Buttons(1).ButtonMenus(1).Index)
    Ev "menu2.Text = " & Too.Buttons(1).ButtonMenus(2).Text
    Ev "menu2.Key = " & Too.Buttons(1).ButtonMenus(2).Key
    Ev "menu2.Tag = " & Too.Buttons(1).ButtonMenus(2).Tag
    Ev "menu2.Enabled = " & Too.Buttons(1).ButtonMenus(2).Enabled
    Ev "menu2.Visible = " & Too.Buttons(1).ButtonMenus(2).Visible
    Ev "menu2.Index = " & CLng(Too.Buttons(1).ButtonMenus(2).Index)
    Ev "Too(2).Caption = " & Too.Buttons(2).Caption
    Ev "Too(2).Key = " & Too.Buttons(2).Key
    Ev "Too(2).Tag = " & Too.Buttons(2).Tag
    Ev "Too(2).ToolTipText = " & Too.Buttons(2).ToolTipText
    Ev "Too(2).Description = " & Too.Buttons(2).Description
    Ev "Too(2).Style = " & CLng(Too.Buttons(2).Style)
    Ev "Too(2).Visible = " & Too.Buttons(2).Visible
    Ev "Too(2).Image = " & CLng(Too.Buttons(2).Image)
    Ev "Too(2).Index = " & CLng(Too.Buttons(2).Index)
    Ev "Too(3).Caption = " & Too.Buttons(3).Caption
    Ev "Too(3).Key = " & Too.Buttons(3).Key
    Ev "Too(3).Tag = " & Too.Buttons(3).Tag
    Ev "Too(3).ToolTipText = " & Too.Buttons(3).ToolTipText
End Sub
Private Sub Second()
    Ev "Too(3).Description = " & Too.Buttons(3).Description
    Ev "Too(3).Style = " & CLng(Too.Buttons(3).Style)
    Ev "Too(3).Visible = " & Too.Buttons(3).Visible
    Ev "Too(3).Image = " & CLng(Too.Buttons(3).Image)
    Ev "Too(3).Index = " & CLng(Too.Buttons(3).Index)
    Ev "Too(4).Caption = " & Too.Buttons(4).Caption
    Ev "Too(4).Key = " & Too.Buttons(4).Key
    Ev "Too(4).Tag = " & Too.Buttons(4).Tag
    Ev "Too(4).ToolTipText = " & Too.Buttons(4).ToolTipText
    Ev "Too(4).Description = " & Too.Buttons(4).Description
    Ev "Too(4).Style = " & CLng(Too.Buttons(4).Style)
    Ev "Too(4).Visible = " & Too.Buttons(4).Visible
    Ev "Too(4).Width = " & CLng(Too.Buttons(4).Width)
    Ev "Too(4).Image = " & CLng(Too.Buttons(4).Image)
    Ev "Too(4).Index = " & CLng(Too.Buttons(4).Index)
    Ev "Too(5).Caption = " & Too.Buttons(5).Caption
    Ev "Too(5).Key = " & Too.Buttons(5).Key
    Ev "Too(5).Tag = " & Too.Buttons(5).Tag
    Ev "Too(5).ToolTipText = " & Too.Buttons(5).ToolTipText
    Ev "Too(5).Description = " & Too.Buttons(5).Description
    Ev "Too(5).Style = " & CLng(Too.Buttons(5).Style)
    Ev "Too(5).Visible = " & Too.Buttons(5).Visible
    Ev "Too(5).Image = " & Too.Buttons(5).Image
    Ev "Too(5).Index = " & CLng(Too.Buttons(5).Index)
    Ev "Too(6).Caption = " & Too.Buttons(6).Caption
    Ev "Too(6).Key = " & Too.Buttons(6).Key
    Ev "Too(6).Tag = " & Too.Buttons(6).Tag
    Ev "Too(6).ToolTipText = " & Too.Buttons(6).ToolTipText
    Ev "Too(6).Description = " & Too.Buttons(6).Description
    Ev "Too(6).Style = " & CLng(Too.Buttons(6).Style)
    Ev "Too(6).Visible = " & Too.Buttons(6).Visible
    Ev "Too(6).Image = " & CLng(Too.Buttons(6).Image)
    Ev "Too(6).Index = " & CLng(Too.Buttons(6).Index)
    Ev "Lst.SortKey = " & CLng(Lst.SortKey)
    Ev "Lst.View = " & CLng(Lst.View)
    Ev "Lst.Arrange = " & CLng(Lst.Arrange)
    Ev "Lst.LabelEdit = " & CLng(Lst.LabelEdit)
    Ev "Lst.SortOrder = " & CLng(Lst.SortOrder)
    Ev "Lst.Sorted = " & Lst.Sorted
    Ev "Lst.MultiSelect = " & Lst.MultiSelect
    Ev "Lst.LabelWrap = " & Lst.LabelWrap
    Ev "Lst.HideSelection = " & Lst.HideSelection
    Ev "Lst.HideColumnHeaders = " & Lst.HideColumnHeaders
    Ev "Lst.AllowColumnReorder = " & Lst.AllowColumnReorder
    Ev "Lst.Checkboxes = " & Lst.Checkboxes
    Ev "Lst.FlatScrollBar = " & Lst.FlatScrollBar
    Ev "Lst.FullRowSelect = " & Lst.FullRowSelect
    Ev "Lst.GridLines = " & Lst.GridLines
    Ev "Lst.HotTracking = " & Lst.HotTracking
    Ev "Lst.HoverSelection = " & Lst.HoverSelection
    Ev "Lst.PictureAlignment = " & CLng(Lst.PictureAlignment)
    Ev "Lst.TextBackground = " & CLng(Lst.TextBackground)
    Ev "Lst.ForeColor = " & CLng(Lst.ForeColor)
    Ev "Lst.BackColor = " & CLng(Lst.BackColor)
    Ev "Lst.BorderStyle = " & CLng(Lst.BorderStyle)
    Ev "Lst.Appearance = " & CLng(Lst.Appearance)
    Ev "Lst(1).Text = " & Lst.ColumnHeaders(1).Text
    Ev "Lst(1).Key = " & Lst.ColumnHeaders(1).Key
    Ev "Lst(1).Tag = " & Lst.ColumnHeaders(1).Tag
    Ev "Lst(1).Alignment = " & CLng(Lst.ColumnHeaders(1).Alignment)
    Ev "Lst(1).Width = " & CLng(Lst.ColumnHeaders(1).Width)
    Ev "Lst(1).SubItemIndex = " & CLng(Lst.ColumnHeaders(1).SubItemIndex)
    Ev "Lst(1).Position = " & CLng(Lst.ColumnHeaders(1).Position)
    Ev "Lst(1).Icon = " & CLng(Lst.ColumnHeaders(1).Icon)
    Ev "Lst(1).Index = " & CLng(Lst.ColumnHeaders(1).Index)
    Ev "Lst(2).Text = " & Lst.ColumnHeaders(2).Text
    Ev "Lst(2).Key = " & Lst.ColumnHeaders(2).Key
    Ev "Lst(2).Tag = " & Lst.ColumnHeaders(2).Tag
    Ev "Lst(2).Alignment = " & CLng(Lst.ColumnHeaders(2).Alignment)
    Ev "Lst(2).Width = " & CLng(Lst.ColumnHeaders(2).Width)
    Ev "Lst(2).SubItemIndex = " & CLng(Lst.ColumnHeaders(2).SubItemIndex)
    Ev "Lst(2).Position = " & CLng(Lst.ColumnHeaders(2).Position)
    Ev "Lst(2).Icon = " & CLng(Lst.ColumnHeaders(2).Icon)
    Ev "Lst(2).Index = " & CLng(Lst.ColumnHeaders(2).Index)
    Ev "Lst(3).Text = " & Lst.ColumnHeaders(3).Text
    Ev "Lst(3).Key = " & Lst.ColumnHeaders(3).Key
    Ev "Lst(3).Tag = " & Lst.ColumnHeaders(3).Tag
    Ev "Lst(3).Alignment = " & CLng(Lst.ColumnHeaders(3).Alignment)
    Ev "Lst(3).Width = " & CLng(Lst.ColumnHeaders(3).Width)
    Ev "Lst(3).SubItemIndex = " & CLng(Lst.ColumnHeaders(3).SubItemIndex)
    Ev "Lst(3).Position = " & CLng(Lst.ColumnHeaders(3).Position)
    Ev "Lst(3).Icon = " & CLng(Lst.ColumnHeaders(3).Icon)
    Ev "Lst(3).Index = " & CLng(Lst.ColumnHeaders(3).Index)
    Ev "Tre.HideSelection = " & Tre.HideSelection
    Ev "Tre.Indentation = " & CLng(Tre.Indentation)
    Ev "Tre.LabelEdit = " & CLng(Tre.LabelEdit)
    Ev "Tre.LineStyle = " & CLng(Tre.LineStyle)
    Ev "Tre.PathSeparator = " & Tre.PathSeparator
    Ev "Tre.Sorted = " & Tre.Sorted
    Ev "Tre.Style = " & CLng(Tre.Style)
    Ev "Tre.Checkboxes = " & Tre.Checkboxes
    Ev "Tre.FullRowSelect = " & Tre.FullRowSelect
    Ev "Tre.HotTracking = " & Tre.HotTracking
    Ev "Tre.Scroll = " & Tre.Scroll
    Ev "Tre.SingleSel = " & Tre.SingleSel
    Ev "Tre.BorderStyle = " & CLng(Tre.BorderStyle)
    Ev "Tre.Appearance = " & CLng(Tre.Appearance)
    Ev "Sld.BorderStyle = " & CLng(Sld.BorderStyle)
    Ev "Sld.Orientation = " & CLng(Sld.Orientation)
    Ev "Sld.LargeChange = " & CLng(Sld.LargeChange)
    Ev "Sld.SmallChange = " & CLng(Sld.SmallChange)
    Ev "Sld.Min = " & CLng(Sld.Min)
    Ev "Sld.Max = " & CLng(Sld.Max)
    Ev "Sld.SelectRange = " & Sld.SelectRange
    Ev "Sld.SelStart = " & CLng(Sld.SelStart)
    Ev "Sld.SelLength = " & CLng(Sld.SelLength)
    Ev "Sld.TickStyle = " & CLng(Sld.TickStyle)
    Ev "Sld.TickFrequency = " & CLng(Sld.TickFrequency)
    Ev "Sld.Value = " & CLng(Sld.Value)
    Ev "Sld.TextPosition = " & CLng(Sld.TextPosition)
    Ev "Prg.BorderStyle = " & CLng(Prg.BorderStyle)
    Ev "Prg.Appearance = " & CLng(Prg.Appearance)
    Ev "Prg.Min = " & Prg.Min
    Ev "Prg.Max = " & CLng(Prg.Max)
    Ev "Prg.Orientation = " & CLng(Prg.Orientation)
    Ev "Prg.Scrolling = " & CLng(Prg.Scrolling)
    Ev "Cbo.ForeColor = " & CLng(Cbo.ForeColor)
    Ev "Cbo.BackColor = " & CLng(Cbo.BackColor)
    Ev "Cbo.Indentation = " & CLng(Cbo.Indentation)
    Ev "Cbo.Locked = " & Cbo.Locked
    Ev "Dtp.Format = " & CLng(Dtp.Format)
    Ev "Dtp.CheckBox = " & Dtp.CheckBox
    Ev "Dtp.CustomFormat = " & Dtp.CustomFormat
    Ev "Dtp.UpDown = " & Dtp.UpDown
    Ev "Dtp.MaxDate = " & Format$(Dtp.MaxDate, "yyyy-mm-dd")
    Ev "Dtp.MinDate = " & Format$(Dtp.MinDate, "yyyy-mm-dd")
    Ev "Dt2.Format = " & CLng(Dt2.Format)
    Ev "Mon.ForeColor = " & CLng(Mon.ForeColor)
    Ev "Mon.BackColor = " & CLng(Mon.BackColor)
    Ev "Mon.MonthColumns = " & CLng(Mon.MonthColumns)
    Ev "Mon.MultiSelect = " & Mon.MultiSelect
    Ev "Mon.ShowToday = " & Mon.ShowToday
    Ev "Mon.StartOfWeek = " & CLng(Mon.StartOfWeek)
    Ev "Mon.Value = " & Format$(Mon.Value, "yyyy-mm-dd")
    Ev "Fla.Appearance = " & CLng(Fla.Appearance)
    Ev "Fla.Arrows = " & CLng(Fla.Arrows)
    Ev "Fla.Max = " & CLng(Fla.Max)
    Ev "Fla.Min = " & CLng(Fla.Min)
    Ev "Fla.LargeChange = " & CLng(Fla.LargeChange)
    Ev "Fla.Orientation = " & CLng(Fla.Orientation)
    Ev "Upd.Value = " & CLng(Upd.Value)
    Ev "Upd.Max = " & CLng(Upd.Max)
    Ev "Upd.Increment = " & CLng(Upd.Increment)
    Ev "Too.ImageList.ListImages.Count = " & Too.ImageList.ListImages.Count
    Ev "Lst.SmallIcons.ListImages.Count = " & Lst.SmallIcons.ListImages.Count
    Ev "Lst.ColumnHeaderIcons.ListImages.Count = " & _
        Lst.ColumnHeaderIcons.ListImages.Count
    Ev "TypeName(Lst.Icons) = " & TypeName(Lst.Icons)
    Ev "Upd.BuddyControl.Name = " & Upd.BuddyControl.Name
    Ev "TypeName(Dtp.Value) = " & TypeName(Dtp.Value)
End Sub
