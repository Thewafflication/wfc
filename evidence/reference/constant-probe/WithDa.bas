Attribute VB_Name = "WithDa"
Option Explicit

Private Const CAddBo = KDa + KBo
Private Const CAddBy = KDa + KBy
Private Const CAddIn = KDa + KIn
Private Const CAddLo = KDa + KLo
Private Const CAddSi = KDa + KSi
Private Const CAddDo = KDa + KDo
Private Const CAddCu = KDa + KCu
Private Const CAddDa = KDa + KDa
Private Const CSubBo = KDa - KBo
Private Const CSubBy = KDa - KBy
Private Const CSubIn = KDa - KIn
Private Const CSubLo = KDa - KLo
Private Const CSubSi = KDa - KSi
Private Const CSubDo = KDa - KDo
Private Const CSubCu = KDa - KCu
Private Const CSubDa = KDa - KDa
Private Const CMulBo = KDa * KBo
Private Const CMulBy = KDa * KBy
Private Const CMulIn = KDa * KIn
Private Const CMulLo = KDa * KLo
Private Const CMulSi = KDa * KSi
Private Const CMulDo = KDa * KDo
Private Const CMulCu = KDa * KCu
Private Const CMulDa = KDa * KDa
Private Const CDivBo = KDa / KBo
Private Const CDivBy = KDa / KBy
Private Const CDivIn = KDa / KIn
Private Const CDivLo = KDa / KLo
Private Const CDivSi = KDa / KSi
Private Const CDivDo = KDa / KDo
Private Const CDivCu = KDa / KCu
Private Const CDivDa = KDa / KDa
Private Const CQuoBo = KDa \ KBo
Private Const CQuoBy = KDa \ KBy
Private Const CQuoIn = KDa \ KIn
Private Const CQuoLo = KDa \ KLo
Private Const CQuoSi = KDa \ KSi
Private Const CQuoDo = KDa \ KDo
Private Const CQuoCu = KDa \ KCu
Private Const CQuoDa = KDa \ KDa
Private Const CRemBo = KDa Mod KBo
Private Const CRemBy = KDa Mod KBy
Private Const CRemIn = KDa Mod KIn
Private Const CRemLo = KDa Mod KLo
Private Const CRemSi = KDa Mod KSi
Private Const CRemDo = KDa Mod KDo
Private Const CRemCu = KDa Mod KCu
Private Const CRemDa = KDa Mod KDa
Private Const CPowBo = KDa ^ KBo
Private Const CPowBy = KDa ^ KBy
Private Const CPowIn = KDa ^ KIn
Private Const CPowSi = KDa ^ KSi
Private Const CPowDo = KDa ^ KDo
Private Const CPowCu = KDa ^ KCu
Private Const CAndBo = KDa And KBo
Private Const CAndBy = KDa And KBy
Private Const CAndIn = KDa And KIn
Private Const CAndLo = KDa And KLo
Private Const CAndSi = KDa And KSi
Private Const CAndDo = KDa And KDo
Private Const CAndCu = KDa And KCu
Private Const CAndDa = KDa And KDa
Private Const COrBo = KDa Or KBo
Private Const COrBy = KDa Or KBy
Private Const COrIn = KDa Or KIn
Private Const COrLo = KDa Or KLo
Private Const COrSi = KDa Or KSi
Private Const COrDo = KDa Or KDo
Private Const COrCu = KDa Or KCu
Private Const COrDa = KDa Or KDa
Private Const CXorBo = KDa Xor KBo
Private Const CXorBy = KDa Xor KBy
Private Const CXorIn = KDa Xor KIn
Private Const CXorLo = KDa Xor KLo
Private Const CXorSi = KDa Xor KSi
Private Const CXorDo = KDa Xor KDo
Private Const CXorCu = KDa Xor KCu
Private Const CXorDa = KDa Xor KDa
Private Const CEqvBo = KDa Eqv KBo
Private Const CEqvBy = KDa Eqv KBy
Private Const CEqvIn = KDa Eqv KIn
Private Const CEqvLo = KDa Eqv KLo
Private Const CEqvSi = KDa Eqv KSi
Private Const CEqvDo = KDa Eqv KDo
Private Const CEqvCu = KDa Eqv KCu
Private Const CEqvDa = KDa Eqv KDa
Private Const CImpBo = KDa Imp KBo
Private Const CImpBy = KDa Imp KBy
Private Const CImpIn = KDa Imp KIn
Private Const CImpLo = KDa Imp KLo
Private Const CImpSi = KDa Imp KSi
Private Const CImpDo = KDa Imp KDo
Private Const CImpCu = KDa Imp KCu
Private Const CImpDa = KDa Imp KDa
Private Const CEqBo = KDa = KBo
Private Const CEqBy = KDa = KBy
Private Const CEqIn = KDa = KIn
Private Const CEqLo = KDa = KLo
Private Const CEqSi = KDa = KSi
Private Const CEqDo = KDa = KDo
Private Const CEqCu = KDa = KCu
Private Const CEqDa = KDa = KDa
Private Const CLtBo = KDa < KBo
Private Const CLtBy = KDa < KBy
Private Const CLtIn = KDa < KIn
Private Const CLtLo = KDa < KLo
Private Const CLtSi = KDa < KSi
Private Const CLtDo = KDa < KDo
Private Const CLtCu = KDa < KCu
Private Const CLtDa = KDa < KDa
Private Const CNeg = -KDa
Private Const CNot = Not KDa
Private Const CToLong As Long = KDa
Private Const CToSingle As Single = KDa
Private Const CToDouble As Double = KDa
Private Const CToCurrency As Currency = KDa
Private Const CToDate As Date = KDa
Private Const CToBoolean As Boolean = KDa

Public Sub Run()
    Rec "Da + Bo", CAddBo
    Rec "Da + By", CAddBy
    Rec "Da + In", CAddIn
    Rec "Da + Lo", CAddLo
    Rec "Da + Si", CAddSi
    Rec "Da + Do", CAddDo
    Rec "Da + Cu", CAddCu
    Rec "Da + Da", CAddDa
    Rec "Da - Bo", CSubBo
    Rec "Da - By", CSubBy
    Rec "Da - In", CSubIn
    Rec "Da - Lo", CSubLo
    Rec "Da - Si", CSubSi
    Rec "Da - Do", CSubDo
    Rec "Da - Cu", CSubCu
    Rec "Da - Da", CSubDa
    Rec "Da * Bo", CMulBo
    Rec "Da * By", CMulBy
    Rec "Da * In", CMulIn
    Rec "Da * Lo", CMulLo
    Rec "Da * Si", CMulSi
    Rec "Da * Do", CMulDo
    Rec "Da * Cu", CMulCu
    Rec "Da * Da", CMulDa
    Rec "Da / Bo", CDivBo
    Rec "Da / By", CDivBy
    Rec "Da / In", CDivIn
    Rec "Da / Lo", CDivLo
    Rec "Da / Si", CDivSi
    Rec "Da / Do", CDivDo
    Rec "Da / Cu", CDivCu
    Rec "Da / Da", CDivDa
    Rec "Da \ Bo", CQuoBo
    Rec "Da \ By", CQuoBy
    Rec "Da \ In", CQuoIn
    Rec "Da \ Lo", CQuoLo
    Rec "Da \ Si", CQuoSi
    Rec "Da \ Do", CQuoDo
    Rec "Da \ Cu", CQuoCu
    Rec "Da \ Da", CQuoDa
    Rec "Da Mod Bo", CRemBo
    Rec "Da Mod By", CRemBy
    Rec "Da Mod In", CRemIn
    Rec "Da Mod Lo", CRemLo
    Rec "Da Mod Si", CRemSi
    Rec "Da Mod Do", CRemDo
    Rec "Da Mod Cu", CRemCu
    Rec "Da Mod Da", CRemDa
    Rec "Da ^ Bo", CPowBo
    Rec "Da ^ By", CPowBy
    Rec "Da ^ In", CPowIn
    Rec "Da ^ Si", CPowSi
    Rec "Da ^ Do", CPowDo
    Rec "Da ^ Cu", CPowCu
    Rec "Da And Bo", CAndBo
    Rec "Da And By", CAndBy
    Rec "Da And In", CAndIn
    Rec "Da And Lo", CAndLo
    Rec "Da And Si", CAndSi
    Rec "Da And Do", CAndDo
    Rec "Da And Cu", CAndCu
    Rec "Da And Da", CAndDa
    Rec "Da Or Bo", COrBo
    Rec "Da Or By", COrBy
    Rec "Da Or In", COrIn
    Rec "Da Or Lo", COrLo
    Rec "Da Or Si", COrSi
    Rec "Da Or Do", COrDo
    Rec "Da Or Cu", COrCu
    Rec "Da Or Da", COrDa
    Rec "Da Xor Bo", CXorBo
    Rec "Da Xor By", CXorBy
    Rec "Da Xor In", CXorIn
    Rec "Da Xor Lo", CXorLo
    Rec "Da Xor Si", CXorSi
    Rec "Da Xor Do", CXorDo
    Rec "Da Xor Cu", CXorCu
    Rec "Da Xor Da", CXorDa
    Rec "Da Eqv Bo", CEqvBo
    Rec "Da Eqv By", CEqvBy
    Rec "Da Eqv In", CEqvIn
    Rec "Da Eqv Lo", CEqvLo
    Rec "Da Eqv Si", CEqvSi
    Rec "Da Eqv Do", CEqvDo
    Rec "Da Eqv Cu", CEqvCu
    Rec "Da Eqv Da", CEqvDa
    Rec "Da Imp Bo", CImpBo
    Rec "Da Imp By", CImpBy
    Rec "Da Imp In", CImpIn
    Rec "Da Imp Lo", CImpLo
    Rec "Da Imp Si", CImpSi
    Rec "Da Imp Do", CImpDo
    Rec "Da Imp Cu", CImpCu
    Rec "Da Imp Da", CImpDa
    Rec "Da = Bo", CEqBo
    Rec "Da = By", CEqBy
    Rec "Da = In", CEqIn
    Rec "Da = Lo", CEqLo
    Rec "Da = Si", CEqSi
    Rec "Da = Do", CEqDo
    Rec "Da = Cu", CEqCu
    Rec "Da = Da", CEqDa
    Rec "Da < Bo", CLtBo
    Rec "Da < By", CLtBy
    Rec "Da < In", CLtIn
    Rec "Da < Lo", CLtLo
    Rec "Da < Si", CLtSi
    Rec "Da < Do", CLtDo
    Rec "Da < Cu", CLtCu
    Rec "Da < Da", CLtDa
    Rec "-Da", CNeg
    Rec "Not Da", CNot
    Rec "Da As Long", CToLong
    Rec "Da As Single", CToSingle
    Rec "Da As Double", CToDouble
    Rec "Da As Currency", CToCurrency
    Rec "Da As Date", CToDate
    Rec "Da As Boolean", CToBoolean
End Sub
