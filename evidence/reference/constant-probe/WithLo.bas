Attribute VB_Name = "WithLo"
Option Explicit

Private Const CAddBo = KLo + KBo
Private Const CAddBy = KLo + KBy
Private Const CAddIn = KLo + KIn
Private Const CAddLo = KLo + KLo
Private Const CAddSi = KLo + KSi
Private Const CAddDo = KLo + KDo
Private Const CAddCu = KLo + KCu
Private Const CAddDa = KLo + KDa
Private Const CSubBo = KLo - KBo
Private Const CSubBy = KLo - KBy
Private Const CSubIn = KLo - KIn
Private Const CSubLo = KLo - KLo
Private Const CSubSi = KLo - KSi
Private Const CSubDo = KLo - KDo
Private Const CSubCu = KLo - KCu
Private Const CSubDa = KLo - KDa
Private Const CMulBo = KLo * KBo
Private Const CMulBy = KLo * KBy
Private Const CMulIn = KLo * KIn
Private Const CMulSi = KLo * KSi
Private Const CMulDo = KLo * KDo
Private Const CMulCu = KLo * KCu
Private Const CMulDa = KLo * KDa
Private Const CDivBo = KLo / KBo
Private Const CDivBy = KLo / KBy
Private Const CDivIn = KLo / KIn
Private Const CDivLo = KLo / KLo
Private Const CDivSi = KLo / KSi
Private Const CDivDo = KLo / KDo
Private Const CDivCu = KLo / KCu
Private Const CDivDa = KLo / KDa
Private Const CQuoBo = KLo \ KBo
Private Const CQuoBy = KLo \ KBy
Private Const CQuoIn = KLo \ KIn
Private Const CQuoLo = KLo \ KLo
Private Const CQuoSi = KLo \ KSi
Private Const CQuoDo = KLo \ KDo
Private Const CQuoCu = KLo \ KCu
Private Const CQuoDa = KLo \ KDa
Private Const CRemBo = KLo Mod KBo
Private Const CRemBy = KLo Mod KBy
Private Const CRemIn = KLo Mod KIn
Private Const CRemLo = KLo Mod KLo
Private Const CRemSi = KLo Mod KSi
Private Const CRemDo = KLo Mod KDo
Private Const CRemCu = KLo Mod KCu
Private Const CRemDa = KLo Mod KDa
Private Const CPowBo = KLo ^ KBo
Private Const CPowBy = KLo ^ KBy
Private Const CPowIn = KLo ^ KIn
Private Const CPowSi = KLo ^ KSi
Private Const CPowDo = KLo ^ KDo
Private Const CPowCu = KLo ^ KCu
Private Const CAndBo = KLo And KBo
Private Const CAndBy = KLo And KBy
Private Const CAndIn = KLo And KIn
Private Const CAndLo = KLo And KLo
Private Const CAndSi = KLo And KSi
Private Const CAndDo = KLo And KDo
Private Const CAndCu = KLo And KCu
Private Const CAndDa = KLo And KDa
Private Const COrBo = KLo Or KBo
Private Const COrBy = KLo Or KBy
Private Const COrIn = KLo Or KIn
Private Const COrLo = KLo Or KLo
Private Const COrSi = KLo Or KSi
Private Const COrDo = KLo Or KDo
Private Const COrCu = KLo Or KCu
Private Const COrDa = KLo Or KDa
Private Const CXorBo = KLo Xor KBo
Private Const CXorBy = KLo Xor KBy
Private Const CXorIn = KLo Xor KIn
Private Const CXorLo = KLo Xor KLo
Private Const CXorSi = KLo Xor KSi
Private Const CXorDo = KLo Xor KDo
Private Const CXorCu = KLo Xor KCu
Private Const CXorDa = KLo Xor KDa
Private Const CEqvBo = KLo Eqv KBo
Private Const CEqvBy = KLo Eqv KBy
Private Const CEqvIn = KLo Eqv KIn
Private Const CEqvLo = KLo Eqv KLo
Private Const CEqvSi = KLo Eqv KSi
Private Const CEqvDo = KLo Eqv KDo
Private Const CEqvCu = KLo Eqv KCu
Private Const CEqvDa = KLo Eqv KDa
Private Const CImpBo = KLo Imp KBo
Private Const CImpBy = KLo Imp KBy
Private Const CImpIn = KLo Imp KIn
Private Const CImpLo = KLo Imp KLo
Private Const CImpSi = KLo Imp KSi
Private Const CImpDo = KLo Imp KDo
Private Const CImpCu = KLo Imp KCu
Private Const CImpDa = KLo Imp KDa
Private Const CEqBo = KLo = KBo
Private Const CEqBy = KLo = KBy
Private Const CEqIn = KLo = KIn
Private Const CEqLo = KLo = KLo
Private Const CEqSi = KLo = KSi
Private Const CEqDo = KLo = KDo
Private Const CEqCu = KLo = KCu
Private Const CEqDa = KLo = KDa
Private Const CLtBo = KLo < KBo
Private Const CLtBy = KLo < KBy
Private Const CLtIn = KLo < KIn
Private Const CLtLo = KLo < KLo
Private Const CLtSi = KLo < KSi
Private Const CLtDo = KLo < KDo
Private Const CLtCu = KLo < KCu
Private Const CLtDa = KLo < KDa
Private Const CCatBo = KLo & KBo
Private Const CCatBy = KLo & KBy
Private Const CCatIn = KLo & KIn
Private Const CCatLo = KLo & KLo
Private Const CCatSi = KLo & KSi
Private Const CCatDo = KLo & KDo
Private Const CCatCu = KLo & KCu
Private Const CNeg = -KLo
Private Const CNot = Not KLo
Private Const CToLong As Long = KLo
Private Const CToSingle As Single = KLo
Private Const CToDouble As Double = KLo
Private Const CToCurrency As Currency = KLo
Private Const CToDate As Date = KLo
Private Const CToBoolean As Boolean = KLo
Private Const CToString As String = KLo

Public Sub Run()
    Rec "Lo + Bo", CAddBo
    Rec "Lo + By", CAddBy
    Rec "Lo + In", CAddIn
    Rec "Lo + Lo", CAddLo
    Rec "Lo + Si", CAddSi
    Rec "Lo + Do", CAddDo
    Rec "Lo + Cu", CAddCu
    Rec "Lo + Da", CAddDa
    Rec "Lo - Bo", CSubBo
    Rec "Lo - By", CSubBy
    Rec "Lo - In", CSubIn
    Rec "Lo - Lo", CSubLo
    Rec "Lo - Si", CSubSi
    Rec "Lo - Do", CSubDo
    Rec "Lo - Cu", CSubCu
    Rec "Lo - Da", CSubDa
    Rec "Lo * Bo", CMulBo
    Rec "Lo * By", CMulBy
    Rec "Lo * In", CMulIn
    Rec "Lo * Si", CMulSi
    Rec "Lo * Do", CMulDo
    Rec "Lo * Cu", CMulCu
    Rec "Lo * Da", CMulDa
    Rec "Lo / Bo", CDivBo
    Rec "Lo / By", CDivBy
    Rec "Lo / In", CDivIn
    Rec "Lo / Lo", CDivLo
    Rec "Lo / Si", CDivSi
    Rec "Lo / Do", CDivDo
    Rec "Lo / Cu", CDivCu
    Rec "Lo / Da", CDivDa
    Rec "Lo \ Bo", CQuoBo
    Rec "Lo \ By", CQuoBy
    Rec "Lo \ In", CQuoIn
    Rec "Lo \ Lo", CQuoLo
    Rec "Lo \ Si", CQuoSi
    Rec "Lo \ Do", CQuoDo
    Rec "Lo \ Cu", CQuoCu
    Rec "Lo \ Da", CQuoDa
    Rec "Lo Mod Bo", CRemBo
    Rec "Lo Mod By", CRemBy
    Rec "Lo Mod In", CRemIn
    Rec "Lo Mod Lo", CRemLo
    Rec "Lo Mod Si", CRemSi
    Rec "Lo Mod Do", CRemDo
    Rec "Lo Mod Cu", CRemCu
    Rec "Lo Mod Da", CRemDa
    Rec "Lo ^ Bo", CPowBo
    Rec "Lo ^ By", CPowBy
    Rec "Lo ^ In", CPowIn
    Rec "Lo ^ Si", CPowSi
    Rec "Lo ^ Do", CPowDo
    Rec "Lo ^ Cu", CPowCu
    Rec "Lo And Bo", CAndBo
    Rec "Lo And By", CAndBy
    Rec "Lo And In", CAndIn
    Rec "Lo And Lo", CAndLo
    Rec "Lo And Si", CAndSi
    Rec "Lo And Do", CAndDo
    Rec "Lo And Cu", CAndCu
    Rec "Lo And Da", CAndDa
    Rec "Lo Or Bo", COrBo
    Rec "Lo Or By", COrBy
    Rec "Lo Or In", COrIn
    Rec "Lo Or Lo", COrLo
    Rec "Lo Or Si", COrSi
    Rec "Lo Or Do", COrDo
    Rec "Lo Or Cu", COrCu
    Rec "Lo Or Da", COrDa
    Rec "Lo Xor Bo", CXorBo
    Rec "Lo Xor By", CXorBy
    Rec "Lo Xor In", CXorIn
    Rec "Lo Xor Lo", CXorLo
    Rec "Lo Xor Si", CXorSi
    Rec "Lo Xor Do", CXorDo
    Rec "Lo Xor Cu", CXorCu
    Rec "Lo Xor Da", CXorDa
    Rec "Lo Eqv Bo", CEqvBo
    Rec "Lo Eqv By", CEqvBy
    Rec "Lo Eqv In", CEqvIn
    Rec "Lo Eqv Lo", CEqvLo
    Rec "Lo Eqv Si", CEqvSi
    Rec "Lo Eqv Do", CEqvDo
    Rec "Lo Eqv Cu", CEqvCu
    Rec "Lo Eqv Da", CEqvDa
    Rec "Lo Imp Bo", CImpBo
    Rec "Lo Imp By", CImpBy
    Rec "Lo Imp In", CImpIn
    Rec "Lo Imp Lo", CImpLo
    Rec "Lo Imp Si", CImpSi
    Rec "Lo Imp Do", CImpDo
    Rec "Lo Imp Cu", CImpCu
    Rec "Lo Imp Da", CImpDa
    Rec "Lo = Bo", CEqBo
    Rec "Lo = By", CEqBy
    Rec "Lo = In", CEqIn
    Rec "Lo = Lo", CEqLo
    Rec "Lo = Si", CEqSi
    Rec "Lo = Do", CEqDo
    Rec "Lo = Cu", CEqCu
    Rec "Lo = Da", CEqDa
    Rec "Lo < Bo", CLtBo
    Rec "Lo < By", CLtBy
    Rec "Lo < In", CLtIn
    Rec "Lo < Lo", CLtLo
    Rec "Lo < Si", CLtSi
    Rec "Lo < Do", CLtDo
    Rec "Lo < Cu", CLtCu
    Rec "Lo < Da", CLtDa
    Rec "Lo & Bo", CCatBo
    Rec "Lo & By", CCatBy
    Rec "Lo & In", CCatIn
    Rec "Lo & Lo", CCatLo
    Rec "Lo & Si", CCatSi
    Rec "Lo & Do", CCatDo
    Rec "Lo & Cu", CCatCu
    Rec "-Lo", CNeg
    Rec "Not Lo", CNot
    Rec "Lo As Long", CToLong
    Rec "Lo As Single", CToSingle
    Rec "Lo As Double", CToDouble
    Rec "Lo As Currency", CToCurrency
    Rec "Lo As Date", CToDate
    Rec "Lo As Boolean", CToBoolean
    Rec "Lo As String", CToString
End Sub
