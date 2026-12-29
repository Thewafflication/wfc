Attribute VB_Name = "WithDo"
Option Explicit

Private Const CAddBo = KDo + KBo
Private Const CAddBy = KDo + KBy
Private Const CAddIn = KDo + KIn
Private Const CAddLo = KDo + KLo
Private Const CAddSi = KDo + KSi
Private Const CAddDo = KDo + KDo
Private Const CAddCu = KDo + KCu
Private Const CAddDa = KDo + KDa
Private Const CSubBo = KDo - KBo
Private Const CSubBy = KDo - KBy
Private Const CSubIn = KDo - KIn
Private Const CSubLo = KDo - KLo
Private Const CSubSi = KDo - KSi
Private Const CSubDo = KDo - KDo
Private Const CSubCu = KDo - KCu
Private Const CSubDa = KDo - KDa
Private Const CMulBo = KDo * KBo
Private Const CMulBy = KDo * KBy
Private Const CMulIn = KDo * KIn
Private Const CMulLo = KDo * KLo
Private Const CMulSi = KDo * KSi
Private Const CMulDo = KDo * KDo
Private Const CMulCu = KDo * KCu
Private Const CMulDa = KDo * KDa
Private Const CDivBo = KDo / KBo
Private Const CDivBy = KDo / KBy
Private Const CDivIn = KDo / KIn
Private Const CDivLo = KDo / KLo
Private Const CDivSi = KDo / KSi
Private Const CDivDo = KDo / KDo
Private Const CDivCu = KDo / KCu
Private Const CDivDa = KDo / KDa
Private Const CQuoBo = KDo \ KBo
Private Const CQuoBy = KDo \ KBy
Private Const CQuoIn = KDo \ KIn
Private Const CQuoLo = KDo \ KLo
Private Const CQuoSi = KDo \ KSi
Private Const CQuoDo = KDo \ KDo
Private Const CQuoCu = KDo \ KCu
Private Const CQuoDa = KDo \ KDa
Private Const CRemBo = KDo Mod KBo
Private Const CRemBy = KDo Mod KBy
Private Const CRemIn = KDo Mod KIn
Private Const CRemLo = KDo Mod KLo
Private Const CRemSi = KDo Mod KSi
Private Const CRemDo = KDo Mod KDo
Private Const CRemCu = KDo Mod KCu
Private Const CRemDa = KDo Mod KDa
Private Const CPowBo = KDo ^ KBo
Private Const CPowBy = KDo ^ KBy
Private Const CPowIn = KDo ^ KIn
Private Const CPowSi = KDo ^ KSi
Private Const CPowDo = KDo ^ KDo
Private Const CPowCu = KDo ^ KCu
Private Const CAndBo = KDo And KBo
Private Const CAndBy = KDo And KBy
Private Const CAndIn = KDo And KIn
Private Const CAndLo = KDo And KLo
Private Const CAndSi = KDo And KSi
Private Const CAndDo = KDo And KDo
Private Const CAndCu = KDo And KCu
Private Const CAndDa = KDo And KDa
Private Const COrBo = KDo Or KBo
Private Const COrBy = KDo Or KBy
Private Const COrIn = KDo Or KIn
Private Const COrLo = KDo Or KLo
Private Const COrSi = KDo Or KSi
Private Const COrDo = KDo Or KDo
Private Const COrCu = KDo Or KCu
Private Const COrDa = KDo Or KDa
Private Const CXorBo = KDo Xor KBo
Private Const CXorBy = KDo Xor KBy
Private Const CXorIn = KDo Xor KIn
Private Const CXorLo = KDo Xor KLo
Private Const CXorSi = KDo Xor KSi
Private Const CXorDo = KDo Xor KDo
Private Const CXorCu = KDo Xor KCu
Private Const CXorDa = KDo Xor KDa
Private Const CEqvBo = KDo Eqv KBo
Private Const CEqvBy = KDo Eqv KBy
Private Const CEqvIn = KDo Eqv KIn
Private Const CEqvLo = KDo Eqv KLo
Private Const CEqvSi = KDo Eqv KSi
Private Const CEqvDo = KDo Eqv KDo
Private Const CEqvCu = KDo Eqv KCu
Private Const CEqvDa = KDo Eqv KDa
Private Const CImpBo = KDo Imp KBo
Private Const CImpBy = KDo Imp KBy
Private Const CImpIn = KDo Imp KIn
Private Const CImpLo = KDo Imp KLo
Private Const CImpSi = KDo Imp KSi
Private Const CImpDo = KDo Imp KDo
Private Const CImpCu = KDo Imp KCu
Private Const CImpDa = KDo Imp KDa
Private Const CEqBo = KDo = KBo
Private Const CEqBy = KDo = KBy
Private Const CEqIn = KDo = KIn
Private Const CEqLo = KDo = KLo
Private Const CEqSi = KDo = KSi
Private Const CEqDo = KDo = KDo
Private Const CEqCu = KDo = KCu
Private Const CEqDa = KDo = KDa
Private Const CLtBo = KDo < KBo
Private Const CLtBy = KDo < KBy
Private Const CLtIn = KDo < KIn
Private Const CLtLo = KDo < KLo
Private Const CLtSi = KDo < KSi
Private Const CLtDo = KDo < KDo
Private Const CLtCu = KDo < KCu
Private Const CLtDa = KDo < KDa
Private Const CCatBo = KDo & KBo
Private Const CCatBy = KDo & KBy
Private Const CCatIn = KDo & KIn
Private Const CCatLo = KDo & KLo
Private Const CCatSi = KDo & KSi
Private Const CCatDo = KDo & KDo
Private Const CCatCu = KDo & KCu
Private Const CNeg = -KDo
Private Const CNot = Not KDo
Private Const CToByte As Byte = KDo
Private Const CToInteger As Integer = KDo
Private Const CToLong As Long = KDo
Private Const CToSingle As Single = KDo
Private Const CToDouble As Double = KDo
Private Const CToCurrency As Currency = KDo
Private Const CToDate As Date = KDo
Private Const CToBoolean As Boolean = KDo
Private Const CToString As String = KDo

Public Sub Run()
    Rec "Do + Bo", CAddBo
    Rec "Do + By", CAddBy
    Rec "Do + In", CAddIn
    Rec "Do + Lo", CAddLo
    Rec "Do + Si", CAddSi
    Rec "Do + Do", CAddDo
    Rec "Do + Cu", CAddCu
    Rec "Do + Da", CAddDa
    Rec "Do - Bo", CSubBo
    Rec "Do - By", CSubBy
    Rec "Do - In", CSubIn
    Rec "Do - Lo", CSubLo
    Rec "Do - Si", CSubSi
    Rec "Do - Do", CSubDo
    Rec "Do - Cu", CSubCu
    Rec "Do - Da", CSubDa
    Rec "Do * Bo", CMulBo
    Rec "Do * By", CMulBy
    Rec "Do * In", CMulIn
    Rec "Do * Lo", CMulLo
    Rec "Do * Si", CMulSi
    Rec "Do * Do", CMulDo
    Rec "Do * Cu", CMulCu
    Rec "Do * Da", CMulDa
    Rec "Do / Bo", CDivBo
    Rec "Do / By", CDivBy
    Rec "Do / In", CDivIn
    Rec "Do / Lo", CDivLo
    Rec "Do / Si", CDivSi
    Rec "Do / Do", CDivDo
    Rec "Do / Cu", CDivCu
    Rec "Do / Da", CDivDa
    Rec "Do \ Bo", CQuoBo
    Rec "Do \ By", CQuoBy
    Rec "Do \ In", CQuoIn
    Rec "Do \ Lo", CQuoLo
    Rec "Do \ Si", CQuoSi
    Rec "Do \ Do", CQuoDo
    Rec "Do \ Cu", CQuoCu
    Rec "Do \ Da", CQuoDa
    Rec "Do Mod Bo", CRemBo
    Rec "Do Mod By", CRemBy
    Rec "Do Mod In", CRemIn
    Rec "Do Mod Lo", CRemLo
    Rec "Do Mod Si", CRemSi
    Rec "Do Mod Do", CRemDo
    Rec "Do Mod Cu", CRemCu
    Rec "Do Mod Da", CRemDa
    Rec "Do ^ Bo", CPowBo
    Rec "Do ^ By", CPowBy
    Rec "Do ^ In", CPowIn
    Rec "Do ^ Si", CPowSi
    Rec "Do ^ Do", CPowDo
    Rec "Do ^ Cu", CPowCu
    Rec "Do And Bo", CAndBo
    Rec "Do And By", CAndBy
    Rec "Do And In", CAndIn
    Rec "Do And Lo", CAndLo
    Rec "Do And Si", CAndSi
    Rec "Do And Do", CAndDo
    Rec "Do And Cu", CAndCu
    Rec "Do And Da", CAndDa
    Rec "Do Or Bo", COrBo
    Rec "Do Or By", COrBy
    Rec "Do Or In", COrIn
    Rec "Do Or Lo", COrLo
    Rec "Do Or Si", COrSi
    Rec "Do Or Do", COrDo
    Rec "Do Or Cu", COrCu
    Rec "Do Or Da", COrDa
    Rec "Do Xor Bo", CXorBo
    Rec "Do Xor By", CXorBy
    Rec "Do Xor In", CXorIn
    Rec "Do Xor Lo", CXorLo
    Rec "Do Xor Si", CXorSi
    Rec "Do Xor Do", CXorDo
    Rec "Do Xor Cu", CXorCu
    Rec "Do Xor Da", CXorDa
    Rec "Do Eqv Bo", CEqvBo
    Rec "Do Eqv By", CEqvBy
    Rec "Do Eqv In", CEqvIn
    Rec "Do Eqv Lo", CEqvLo
    Rec "Do Eqv Si", CEqvSi
    Rec "Do Eqv Do", CEqvDo
    Rec "Do Eqv Cu", CEqvCu
    Rec "Do Eqv Da", CEqvDa
    Rec "Do Imp Bo", CImpBo
    Rec "Do Imp By", CImpBy
    Rec "Do Imp In", CImpIn
    Rec "Do Imp Lo", CImpLo
    Rec "Do Imp Si", CImpSi
    Rec "Do Imp Do", CImpDo
    Rec "Do Imp Cu", CImpCu
    Rec "Do Imp Da", CImpDa
    Rec "Do = Bo", CEqBo
    Rec "Do = By", CEqBy
    Rec "Do = In", CEqIn
    Rec "Do = Lo", CEqLo
    Rec "Do = Si", CEqSi
    Rec "Do = Do", CEqDo
    Rec "Do = Cu", CEqCu
    Rec "Do = Da", CEqDa
    Rec "Do < Bo", CLtBo
    Rec "Do < By", CLtBy
    Rec "Do < In", CLtIn
    Rec "Do < Lo", CLtLo
    Rec "Do < Si", CLtSi
    Rec "Do < Do", CLtDo
    Rec "Do < Cu", CLtCu
    Rec "Do < Da", CLtDa
    Rec "Do & Bo", CCatBo
    Rec "Do & By", CCatBy
    Rec "Do & In", CCatIn
    Rec "Do & Lo", CCatLo
    Rec "Do & Si", CCatSi
    Rec "Do & Do", CCatDo
    Rec "Do & Cu", CCatCu
    Rec "-Do", CNeg
    Rec "Not Do", CNot
    Rec "Do As Byte", CToByte
    Rec "Do As Integer", CToInteger
    Rec "Do As Long", CToLong
    Rec "Do As Single", CToSingle
    Rec "Do As Double", CToDouble
    Rec "Do As Currency", CToCurrency
    Rec "Do As Date", CToDate
    Rec "Do As Boolean", CToBoolean
    Rec "Do As String", CToString
End Sub
