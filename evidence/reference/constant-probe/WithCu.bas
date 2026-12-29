Attribute VB_Name = "WithCu"
Option Explicit

Private Const CAddBo = KCu + KBo
Private Const CAddBy = KCu + KBy
Private Const CAddIn = KCu + KIn
Private Const CAddLo = KCu + KLo
Private Const CAddSi = KCu + KSi
Private Const CAddDo = KCu + KDo
Private Const CAddCu = KCu + KCu
Private Const CAddDa = KCu + KDa
Private Const CSubBo = KCu - KBo
Private Const CSubBy = KCu - KBy
Private Const CSubIn = KCu - KIn
Private Const CSubLo = KCu - KLo
Private Const CSubSi = KCu - KSi
Private Const CSubDo = KCu - KDo
Private Const CSubCu = KCu - KCu
Private Const CSubDa = KCu - KDa
Private Const CMulBo = KCu * KBo
Private Const CMulBy = KCu * KBy
Private Const CMulIn = KCu * KIn
Private Const CMulLo = KCu * KLo
Private Const CMulSi = KCu * KSi
Private Const CMulDo = KCu * KDo
Private Const CMulCu = KCu * KCu
Private Const CMulDa = KCu * KDa
Private Const CDivBo = KCu / KBo
Private Const CDivBy = KCu / KBy
Private Const CDivIn = KCu / KIn
Private Const CDivLo = KCu / KLo
Private Const CDivSi = KCu / KSi
Private Const CDivDo = KCu / KDo
Private Const CDivCu = KCu / KCu
Private Const CDivDa = KCu / KDa
Private Const CQuoBo = KCu \ KBo
Private Const CQuoBy = KCu \ KBy
Private Const CQuoIn = KCu \ KIn
Private Const CQuoLo = KCu \ KLo
Private Const CQuoSi = KCu \ KSi
Private Const CQuoDo = KCu \ KDo
Private Const CQuoCu = KCu \ KCu
Private Const CQuoDa = KCu \ KDa
Private Const CRemBo = KCu Mod KBo
Private Const CRemBy = KCu Mod KBy
Private Const CRemIn = KCu Mod KIn
Private Const CRemLo = KCu Mod KLo
Private Const CRemSi = KCu Mod KSi
Private Const CRemDo = KCu Mod KDo
Private Const CRemCu = KCu Mod KCu
Private Const CRemDa = KCu Mod KDa
Private Const CPowBo = KCu ^ KBo
Private Const CPowBy = KCu ^ KBy
Private Const CPowIn = KCu ^ KIn
Private Const CPowSi = KCu ^ KSi
Private Const CPowDo = KCu ^ KDo
Private Const CPowCu = KCu ^ KCu
Private Const CAndBo = KCu And KBo
Private Const CAndBy = KCu And KBy
Private Const CAndIn = KCu And KIn
Private Const CAndLo = KCu And KLo
Private Const CAndSi = KCu And KSi
Private Const CAndDo = KCu And KDo
Private Const CAndCu = KCu And KCu
Private Const CAndDa = KCu And KDa
Private Const COrBo = KCu Or KBo
Private Const COrBy = KCu Or KBy
Private Const COrIn = KCu Or KIn
Private Const COrLo = KCu Or KLo
Private Const COrSi = KCu Or KSi
Private Const COrDo = KCu Or KDo
Private Const COrCu = KCu Or KCu
Private Const COrDa = KCu Or KDa
Private Const CXorBo = KCu Xor KBo
Private Const CXorBy = KCu Xor KBy
Private Const CXorIn = KCu Xor KIn
Private Const CXorLo = KCu Xor KLo
Private Const CXorSi = KCu Xor KSi
Private Const CXorDo = KCu Xor KDo
Private Const CXorCu = KCu Xor KCu
Private Const CXorDa = KCu Xor KDa
Private Const CEqvBo = KCu Eqv KBo
Private Const CEqvBy = KCu Eqv KBy
Private Const CEqvIn = KCu Eqv KIn
Private Const CEqvLo = KCu Eqv KLo
Private Const CEqvSi = KCu Eqv KSi
Private Const CEqvDo = KCu Eqv KDo
Private Const CEqvCu = KCu Eqv KCu
Private Const CEqvDa = KCu Eqv KDa
Private Const CImpBo = KCu Imp KBo
Private Const CImpBy = KCu Imp KBy
Private Const CImpIn = KCu Imp KIn
Private Const CImpLo = KCu Imp KLo
Private Const CImpSi = KCu Imp KSi
Private Const CImpDo = KCu Imp KDo
Private Const CImpCu = KCu Imp KCu
Private Const CImpDa = KCu Imp KDa
Private Const CEqBo = KCu = KBo
Private Const CEqBy = KCu = KBy
Private Const CEqIn = KCu = KIn
Private Const CEqLo = KCu = KLo
Private Const CEqSi = KCu = KSi
Private Const CEqDo = KCu = KDo
Private Const CEqCu = KCu = KCu
Private Const CEqDa = KCu = KDa
Private Const CLtBo = KCu < KBo
Private Const CLtBy = KCu < KBy
Private Const CLtIn = KCu < KIn
Private Const CLtLo = KCu < KLo
Private Const CLtSi = KCu < KSi
Private Const CLtDo = KCu < KDo
Private Const CLtCu = KCu < KCu
Private Const CLtDa = KCu < KDa
Private Const CCatBo = KCu & KBo
Private Const CCatBy = KCu & KBy
Private Const CCatIn = KCu & KIn
Private Const CCatLo = KCu & KLo
Private Const CCatSi = KCu & KSi
Private Const CCatDo = KCu & KDo
Private Const CCatCu = KCu & KCu
Private Const CNeg = -KCu
Private Const CNot = Not KCu
Private Const CToByte As Byte = KCu
Private Const CToInteger As Integer = KCu
Private Const CToLong As Long = KCu
Private Const CToSingle As Single = KCu
Private Const CToDouble As Double = KCu
Private Const CToCurrency As Currency = KCu
Private Const CToDate As Date = KCu
Private Const CToBoolean As Boolean = KCu
Private Const CToString As String = KCu

Public Sub Run()
    Rec "Cu + Bo", CAddBo
    Rec "Cu + By", CAddBy
    Rec "Cu + In", CAddIn
    Rec "Cu + Lo", CAddLo
    Rec "Cu + Si", CAddSi
    Rec "Cu + Do", CAddDo
    Rec "Cu + Cu", CAddCu
    Rec "Cu + Da", CAddDa
    Rec "Cu - Bo", CSubBo
    Rec "Cu - By", CSubBy
    Rec "Cu - In", CSubIn
    Rec "Cu - Lo", CSubLo
    Rec "Cu - Si", CSubSi
    Rec "Cu - Do", CSubDo
    Rec "Cu - Cu", CSubCu
    Rec "Cu - Da", CSubDa
    Rec "Cu * Bo", CMulBo
    Rec "Cu * By", CMulBy
    Rec "Cu * In", CMulIn
    Rec "Cu * Lo", CMulLo
    Rec "Cu * Si", CMulSi
    Rec "Cu * Do", CMulDo
    Rec "Cu * Cu", CMulCu
    Rec "Cu * Da", CMulDa
    Rec "Cu / Bo", CDivBo
    Rec "Cu / By", CDivBy
    Rec "Cu / In", CDivIn
    Rec "Cu / Lo", CDivLo
    Rec "Cu / Si", CDivSi
    Rec "Cu / Do", CDivDo
    Rec "Cu / Cu", CDivCu
    Rec "Cu / Da", CDivDa
    Rec "Cu \ Bo", CQuoBo
    Rec "Cu \ By", CQuoBy
    Rec "Cu \ In", CQuoIn
    Rec "Cu \ Lo", CQuoLo
    Rec "Cu \ Si", CQuoSi
    Rec "Cu \ Do", CQuoDo
    Rec "Cu \ Cu", CQuoCu
    Rec "Cu \ Da", CQuoDa
    Rec "Cu Mod Bo", CRemBo
    Rec "Cu Mod By", CRemBy
    Rec "Cu Mod In", CRemIn
    Rec "Cu Mod Lo", CRemLo
    Rec "Cu Mod Si", CRemSi
    Rec "Cu Mod Do", CRemDo
    Rec "Cu Mod Cu", CRemCu
    Rec "Cu Mod Da", CRemDa
    Rec "Cu ^ Bo", CPowBo
    Rec "Cu ^ By", CPowBy
    Rec "Cu ^ In", CPowIn
    Rec "Cu ^ Si", CPowSi
    Rec "Cu ^ Do", CPowDo
    Rec "Cu ^ Cu", CPowCu
    Rec "Cu And Bo", CAndBo
    Rec "Cu And By", CAndBy
    Rec "Cu And In", CAndIn
    Rec "Cu And Lo", CAndLo
    Rec "Cu And Si", CAndSi
    Rec "Cu And Do", CAndDo
    Rec "Cu And Cu", CAndCu
    Rec "Cu And Da", CAndDa
    Rec "Cu Or Bo", COrBo
    Rec "Cu Or By", COrBy
    Rec "Cu Or In", COrIn
    Rec "Cu Or Lo", COrLo
    Rec "Cu Or Si", COrSi
    Rec "Cu Or Do", COrDo
    Rec "Cu Or Cu", COrCu
    Rec "Cu Or Da", COrDa
    Rec "Cu Xor Bo", CXorBo
    Rec "Cu Xor By", CXorBy
    Rec "Cu Xor In", CXorIn
    Rec "Cu Xor Lo", CXorLo
    Rec "Cu Xor Si", CXorSi
    Rec "Cu Xor Do", CXorDo
    Rec "Cu Xor Cu", CXorCu
    Rec "Cu Xor Da", CXorDa
    Rec "Cu Eqv Bo", CEqvBo
    Rec "Cu Eqv By", CEqvBy
    Rec "Cu Eqv In", CEqvIn
    Rec "Cu Eqv Lo", CEqvLo
    Rec "Cu Eqv Si", CEqvSi
    Rec "Cu Eqv Do", CEqvDo
    Rec "Cu Eqv Cu", CEqvCu
    Rec "Cu Eqv Da", CEqvDa
    Rec "Cu Imp Bo", CImpBo
    Rec "Cu Imp By", CImpBy
    Rec "Cu Imp In", CImpIn
    Rec "Cu Imp Lo", CImpLo
    Rec "Cu Imp Si", CImpSi
    Rec "Cu Imp Do", CImpDo
    Rec "Cu Imp Cu", CImpCu
    Rec "Cu Imp Da", CImpDa
    Rec "Cu = Bo", CEqBo
    Rec "Cu = By", CEqBy
    Rec "Cu = In", CEqIn
    Rec "Cu = Lo", CEqLo
    Rec "Cu = Si", CEqSi
    Rec "Cu = Do", CEqDo
    Rec "Cu = Cu", CEqCu
    Rec "Cu = Da", CEqDa
    Rec "Cu < Bo", CLtBo
    Rec "Cu < By", CLtBy
    Rec "Cu < In", CLtIn
    Rec "Cu < Lo", CLtLo
    Rec "Cu < Si", CLtSi
    Rec "Cu < Do", CLtDo
    Rec "Cu < Cu", CLtCu
    Rec "Cu < Da", CLtDa
    Rec "Cu & Bo", CCatBo
    Rec "Cu & By", CCatBy
    Rec "Cu & In", CCatIn
    Rec "Cu & Lo", CCatLo
    Rec "Cu & Si", CCatSi
    Rec "Cu & Do", CCatDo
    Rec "Cu & Cu", CCatCu
    Rec "-Cu", CNeg
    Rec "Not Cu", CNot
    Rec "Cu As Byte", CToByte
    Rec "Cu As Integer", CToInteger
    Rec "Cu As Long", CToLong
    Rec "Cu As Single", CToSingle
    Rec "Cu As Double", CToDouble
    Rec "Cu As Currency", CToCurrency
    Rec "Cu As Date", CToDate
    Rec "Cu As Boolean", CToBoolean
    Rec "Cu As String", CToString
End Sub
