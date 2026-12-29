Attribute VB_Name = "WithIn"
Option Explicit

Private Const CAddBo = KIn + KBo
Private Const CAddBy = KIn + KBy
Private Const CAddIn = KIn + KIn
Private Const CAddLo = KIn + KLo
Private Const CAddSi = KIn + KSi
Private Const CAddDo = KIn + KDo
Private Const CAddCu = KIn + KCu
Private Const CAddDa = KIn + KDa
Private Const CSubBo = KIn - KBo
Private Const CSubBy = KIn - KBy
Private Const CSubIn = KIn - KIn
Private Const CSubLo = KIn - KLo
Private Const CSubSi = KIn - KSi
Private Const CSubDo = KIn - KDo
Private Const CSubCu = KIn - KCu
Private Const CSubDa = KIn - KDa
Private Const CMulBo = KIn * KBo
Private Const CMulBy = KIn * KBy
Private Const CMulIn = KIn * KIn
Private Const CMulLo = KIn * KLo
Private Const CMulSi = KIn * KSi
Private Const CMulDo = KIn * KDo
Private Const CMulCu = KIn * KCu
Private Const CMulDa = KIn * KDa
Private Const CDivBo = KIn / KBo
Private Const CDivBy = KIn / KBy
Private Const CDivIn = KIn / KIn
Private Const CDivLo = KIn / KLo
Private Const CDivSi = KIn / KSi
Private Const CDivDo = KIn / KDo
Private Const CDivCu = KIn / KCu
Private Const CDivDa = KIn / KDa
Private Const CQuoBo = KIn \ KBo
Private Const CQuoBy = KIn \ KBy
Private Const CQuoIn = KIn \ KIn
Private Const CQuoLo = KIn \ KLo
Private Const CQuoSi = KIn \ KSi
Private Const CQuoDo = KIn \ KDo
Private Const CQuoCu = KIn \ KCu
Private Const CQuoDa = KIn \ KDa
Private Const CRemBo = KIn Mod KBo
Private Const CRemBy = KIn Mod KBy
Private Const CRemIn = KIn Mod KIn
Private Const CRemLo = KIn Mod KLo
Private Const CRemSi = KIn Mod KSi
Private Const CRemDo = KIn Mod KDo
Private Const CRemCu = KIn Mod KCu
Private Const CRemDa = KIn Mod KDa
Private Const CPowBo = KIn ^ KBo
Private Const CPowBy = KIn ^ KBy
Private Const CPowIn = KIn ^ KIn
Private Const CPowSi = KIn ^ KSi
Private Const CPowDo = KIn ^ KDo
Private Const CPowCu = KIn ^ KCu
Private Const CAndBo = KIn And KBo
Private Const CAndBy = KIn And KBy
Private Const CAndIn = KIn And KIn
Private Const CAndLo = KIn And KLo
Private Const CAndSi = KIn And KSi
Private Const CAndDo = KIn And KDo
Private Const CAndCu = KIn And KCu
Private Const CAndDa = KIn And KDa
Private Const COrBo = KIn Or KBo
Private Const COrBy = KIn Or KBy
Private Const COrIn = KIn Or KIn
Private Const COrLo = KIn Or KLo
Private Const COrSi = KIn Or KSi
Private Const COrDo = KIn Or KDo
Private Const COrCu = KIn Or KCu
Private Const COrDa = KIn Or KDa
Private Const CXorBo = KIn Xor KBo
Private Const CXorBy = KIn Xor KBy
Private Const CXorIn = KIn Xor KIn
Private Const CXorLo = KIn Xor KLo
Private Const CXorSi = KIn Xor KSi
Private Const CXorDo = KIn Xor KDo
Private Const CXorCu = KIn Xor KCu
Private Const CXorDa = KIn Xor KDa
Private Const CEqvBo = KIn Eqv KBo
Private Const CEqvBy = KIn Eqv KBy
Private Const CEqvIn = KIn Eqv KIn
Private Const CEqvLo = KIn Eqv KLo
Private Const CEqvSi = KIn Eqv KSi
Private Const CEqvDo = KIn Eqv KDo
Private Const CEqvCu = KIn Eqv KCu
Private Const CEqvDa = KIn Eqv KDa
Private Const CImpBo = KIn Imp KBo
Private Const CImpBy = KIn Imp KBy
Private Const CImpIn = KIn Imp KIn
Private Const CImpLo = KIn Imp KLo
Private Const CImpSi = KIn Imp KSi
Private Const CImpDo = KIn Imp KDo
Private Const CImpCu = KIn Imp KCu
Private Const CImpDa = KIn Imp KDa
Private Const CEqBo = KIn = KBo
Private Const CEqBy = KIn = KBy
Private Const CEqIn = KIn = KIn
Private Const CEqLo = KIn = KLo
Private Const CEqSi = KIn = KSi
Private Const CEqDo = KIn = KDo
Private Const CEqCu = KIn = KCu
Private Const CEqDa = KIn = KDa
Private Const CLtBo = KIn < KBo
Private Const CLtBy = KIn < KBy
Private Const CLtIn = KIn < KIn
Private Const CLtLo = KIn < KLo
Private Const CLtSi = KIn < KSi
Private Const CLtDo = KIn < KDo
Private Const CLtCu = KIn < KCu
Private Const CLtDa = KIn < KDa
Private Const CCatBo = KIn & KBo
Private Const CCatBy = KIn & KBy
Private Const CCatIn = KIn & KIn
Private Const CCatLo = KIn & KLo
Private Const CCatSi = KIn & KSi
Private Const CCatDo = KIn & KDo
Private Const CCatCu = KIn & KCu
Private Const CNeg = -KIn
Private Const CNot = Not KIn
Private Const CToByte As Byte = KIn
Private Const CToInteger As Integer = KIn
Private Const CToLong As Long = KIn
Private Const CToSingle As Single = KIn
Private Const CToDouble As Double = KIn
Private Const CToCurrency As Currency = KIn
Private Const CToDate As Date = KIn
Private Const CToBoolean As Boolean = KIn
Private Const CToString As String = KIn

Public Sub Run()
    Rec "In + Bo", CAddBo
    Rec "In + By", CAddBy
    Rec "In + In", CAddIn
    Rec "In + Lo", CAddLo
    Rec "In + Si", CAddSi
    Rec "In + Do", CAddDo
    Rec "In + Cu", CAddCu
    Rec "In + Da", CAddDa
    Rec "In - Bo", CSubBo
    Rec "In - By", CSubBy
    Rec "In - In", CSubIn
    Rec "In - Lo", CSubLo
    Rec "In - Si", CSubSi
    Rec "In - Do", CSubDo
    Rec "In - Cu", CSubCu
    Rec "In - Da", CSubDa
    Rec "In * Bo", CMulBo
    Rec "In * By", CMulBy
    Rec "In * In", CMulIn
    Rec "In * Lo", CMulLo
    Rec "In * Si", CMulSi
    Rec "In * Do", CMulDo
    Rec "In * Cu", CMulCu
    Rec "In * Da", CMulDa
    Rec "In / Bo", CDivBo
    Rec "In / By", CDivBy
    Rec "In / In", CDivIn
    Rec "In / Lo", CDivLo
    Rec "In / Si", CDivSi
    Rec "In / Do", CDivDo
    Rec "In / Cu", CDivCu
    Rec "In / Da", CDivDa
    Rec "In \ Bo", CQuoBo
    Rec "In \ By", CQuoBy
    Rec "In \ In", CQuoIn
    Rec "In \ Lo", CQuoLo
    Rec "In \ Si", CQuoSi
    Rec "In \ Do", CQuoDo
    Rec "In \ Cu", CQuoCu
    Rec "In \ Da", CQuoDa
    Rec "In Mod Bo", CRemBo
    Rec "In Mod By", CRemBy
    Rec "In Mod In", CRemIn
    Rec "In Mod Lo", CRemLo
    Rec "In Mod Si", CRemSi
    Rec "In Mod Do", CRemDo
    Rec "In Mod Cu", CRemCu
    Rec "In Mod Da", CRemDa
    Rec "In ^ Bo", CPowBo
    Rec "In ^ By", CPowBy
    Rec "In ^ In", CPowIn
    Rec "In ^ Si", CPowSi
    Rec "In ^ Do", CPowDo
    Rec "In ^ Cu", CPowCu
    Rec "In And Bo", CAndBo
    Rec "In And By", CAndBy
    Rec "In And In", CAndIn
    Rec "In And Lo", CAndLo
    Rec "In And Si", CAndSi
    Rec "In And Do", CAndDo
    Rec "In And Cu", CAndCu
    Rec "In And Da", CAndDa
    Rec "In Or Bo", COrBo
    Rec "In Or By", COrBy
    Rec "In Or In", COrIn
    Rec "In Or Lo", COrLo
    Rec "In Or Si", COrSi
    Rec "In Or Do", COrDo
    Rec "In Or Cu", COrCu
    Rec "In Or Da", COrDa
    Rec "In Xor Bo", CXorBo
    Rec "In Xor By", CXorBy
    Rec "In Xor In", CXorIn
    Rec "In Xor Lo", CXorLo
    Rec "In Xor Si", CXorSi
    Rec "In Xor Do", CXorDo
    Rec "In Xor Cu", CXorCu
    Rec "In Xor Da", CXorDa
    Rec "In Eqv Bo", CEqvBo
    Rec "In Eqv By", CEqvBy
    Rec "In Eqv In", CEqvIn
    Rec "In Eqv Lo", CEqvLo
    Rec "In Eqv Si", CEqvSi
    Rec "In Eqv Do", CEqvDo
    Rec "In Eqv Cu", CEqvCu
    Rec "In Eqv Da", CEqvDa
    Rec "In Imp Bo", CImpBo
    Rec "In Imp By", CImpBy
    Rec "In Imp In", CImpIn
    Rec "In Imp Lo", CImpLo
    Rec "In Imp Si", CImpSi
    Rec "In Imp Do", CImpDo
    Rec "In Imp Cu", CImpCu
    Rec "In Imp Da", CImpDa
    Rec "In = Bo", CEqBo
    Rec "In = By", CEqBy
    Rec "In = In", CEqIn
    Rec "In = Lo", CEqLo
    Rec "In = Si", CEqSi
    Rec "In = Do", CEqDo
    Rec "In = Cu", CEqCu
    Rec "In = Da", CEqDa
    Rec "In < Bo", CLtBo
    Rec "In < By", CLtBy
    Rec "In < In", CLtIn
    Rec "In < Lo", CLtLo
    Rec "In < Si", CLtSi
    Rec "In < Do", CLtDo
    Rec "In < Cu", CLtCu
    Rec "In < Da", CLtDa
    Rec "In & Bo", CCatBo
    Rec "In & By", CCatBy
    Rec "In & In", CCatIn
    Rec "In & Lo", CCatLo
    Rec "In & Si", CCatSi
    Rec "In & Do", CCatDo
    Rec "In & Cu", CCatCu
    Rec "-In", CNeg
    Rec "Not In", CNot
    Rec "In As Byte", CToByte
    Rec "In As Integer", CToInteger
    Rec "In As Long", CToLong
    Rec "In As Single", CToSingle
    Rec "In As Double", CToDouble
    Rec "In As Currency", CToCurrency
    Rec "In As Date", CToDate
    Rec "In As Boolean", CToBoolean
    Rec "In As String", CToString
End Sub
