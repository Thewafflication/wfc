Attribute VB_Name = "WithBo"
Option Explicit

Private Const CAddBo = KBo + KBo
Private Const CAddBy = KBo + KBy
Private Const CAddIn = KBo + KIn
Private Const CAddLo = KBo + KLo
Private Const CAddSi = KBo + KSi
Private Const CAddDo = KBo + KDo
Private Const CAddCu = KBo + KCu
Private Const CAddDa = KBo + KDa
Private Const CSubBo = KBo - KBo
Private Const CSubBy = KBo - KBy
Private Const CSubIn = KBo - KIn
Private Const CSubLo = KBo - KLo
Private Const CSubSi = KBo - KSi
Private Const CSubDo = KBo - KDo
Private Const CSubCu = KBo - KCu
Private Const CSubDa = KBo - KDa
Private Const CMulBo = KBo * KBo
Private Const CMulBy = KBo * KBy
Private Const CMulIn = KBo * KIn
Private Const CMulLo = KBo * KLo
Private Const CMulSi = KBo * KSi
Private Const CMulDo = KBo * KDo
Private Const CMulCu = KBo * KCu
Private Const CMulDa = KBo * KDa
Private Const CDivBo = KBo / KBo
Private Const CDivBy = KBo / KBy
Private Const CDivIn = KBo / KIn
Private Const CDivLo = KBo / KLo
Private Const CDivSi = KBo / KSi
Private Const CDivDo = KBo / KDo
Private Const CDivCu = KBo / KCu
Private Const CDivDa = KBo / KDa
Private Const CQuoBo = KBo \ KBo
Private Const CQuoBy = KBo \ KBy
Private Const CQuoIn = KBo \ KIn
Private Const CQuoLo = KBo \ KLo
Private Const CQuoSi = KBo \ KSi
Private Const CQuoDo = KBo \ KDo
Private Const CQuoCu = KBo \ KCu
Private Const CQuoDa = KBo \ KDa
Private Const CRemBo = KBo Mod KBo
Private Const CRemBy = KBo Mod KBy
Private Const CRemIn = KBo Mod KIn
Private Const CRemLo = KBo Mod KLo
Private Const CRemSi = KBo Mod KSi
Private Const CRemDo = KBo Mod KDo
Private Const CRemCu = KBo Mod KCu
Private Const CRemDa = KBo Mod KDa
Private Const CPowBo = KBo ^ KBo
Private Const CPowBy = KBo ^ KBy
Private Const CPowIn = KBo ^ KIn
Private Const CPowLo = KBo ^ KLo
Private Const CAndBo = KBo And KBo
Private Const CAndBy = KBo And KBy
Private Const CAndIn = KBo And KIn
Private Const CAndLo = KBo And KLo
Private Const CAndSi = KBo And KSi
Private Const CAndDo = KBo And KDo
Private Const CAndCu = KBo And KCu
Private Const CAndDa = KBo And KDa
Private Const COrBo = KBo Or KBo
Private Const COrBy = KBo Or KBy
Private Const COrIn = KBo Or KIn
Private Const COrLo = KBo Or KLo
Private Const COrSi = KBo Or KSi
Private Const COrDo = KBo Or KDo
Private Const COrCu = KBo Or KCu
Private Const COrDa = KBo Or KDa
Private Const CXorBo = KBo Xor KBo
Private Const CXorBy = KBo Xor KBy
Private Const CXorIn = KBo Xor KIn
Private Const CXorLo = KBo Xor KLo
Private Const CXorSi = KBo Xor KSi
Private Const CXorDo = KBo Xor KDo
Private Const CXorCu = KBo Xor KCu
Private Const CXorDa = KBo Xor KDa
Private Const CEqvBo = KBo Eqv KBo
Private Const CEqvBy = KBo Eqv KBy
Private Const CEqvIn = KBo Eqv KIn
Private Const CEqvLo = KBo Eqv KLo
Private Const CEqvSi = KBo Eqv KSi
Private Const CEqvDo = KBo Eqv KDo
Private Const CEqvCu = KBo Eqv KCu
Private Const CEqvDa = KBo Eqv KDa
Private Const CImpBo = KBo Imp KBo
Private Const CImpBy = KBo Imp KBy
Private Const CImpIn = KBo Imp KIn
Private Const CImpLo = KBo Imp KLo
Private Const CImpSi = KBo Imp KSi
Private Const CImpDo = KBo Imp KDo
Private Const CImpCu = KBo Imp KCu
Private Const CImpDa = KBo Imp KDa
Private Const CEqBo = KBo = KBo
Private Const CEqBy = KBo = KBy
Private Const CEqIn = KBo = KIn
Private Const CEqLo = KBo = KLo
Private Const CEqSi = KBo = KSi
Private Const CEqDo = KBo = KDo
Private Const CEqCu = KBo = KCu
Private Const CEqDa = KBo = KDa
Private Const CLtBo = KBo < KBo
Private Const CLtBy = KBo < KBy
Private Const CLtIn = KBo < KIn
Private Const CLtLo = KBo < KLo
Private Const CLtSi = KBo < KSi
Private Const CLtDo = KBo < KDo
Private Const CLtCu = KBo < KCu
Private Const CLtDa = KBo < KDa
Private Const CCatBo = KBo & KBo
Private Const CCatBy = KBo & KBy
Private Const CCatIn = KBo & KIn
Private Const CCatLo = KBo & KLo
Private Const CCatSi = KBo & KSi
Private Const CCatDo = KBo & KDo
Private Const CCatCu = KBo & KCu
Private Const CNeg = -KBo
Private Const CNot = Not KBo
Private Const CToInteger As Integer = KBo
Private Const CToLong As Long = KBo
Private Const CToSingle As Single = KBo
Private Const CToDouble As Double = KBo
Private Const CToCurrency As Currency = KBo
Private Const CToDate As Date = KBo
Private Const CToBoolean As Boolean = KBo
Private Const CToString As String = KBo

Public Sub Run()
    Rec "Bo + Bo", CAddBo
    Rec "Bo + By", CAddBy
    Rec "Bo + In", CAddIn
    Rec "Bo + Lo", CAddLo
    Rec "Bo + Si", CAddSi
    Rec "Bo + Do", CAddDo
    Rec "Bo + Cu", CAddCu
    Rec "Bo + Da", CAddDa
    Rec "Bo - Bo", CSubBo
    Rec "Bo - By", CSubBy
    Rec "Bo - In", CSubIn
    Rec "Bo - Lo", CSubLo
    Rec "Bo - Si", CSubSi
    Rec "Bo - Do", CSubDo
    Rec "Bo - Cu", CSubCu
    Rec "Bo - Da", CSubDa
    Rec "Bo * Bo", CMulBo
    Rec "Bo * By", CMulBy
    Rec "Bo * In", CMulIn
    Rec "Bo * Lo", CMulLo
    Rec "Bo * Si", CMulSi
    Rec "Bo * Do", CMulDo
    Rec "Bo * Cu", CMulCu
    Rec "Bo * Da", CMulDa
    Rec "Bo / Bo", CDivBo
    Rec "Bo / By", CDivBy
    Rec "Bo / In", CDivIn
    Rec "Bo / Lo", CDivLo
    Rec "Bo / Si", CDivSi
    Rec "Bo / Do", CDivDo
    Rec "Bo / Cu", CDivCu
    Rec "Bo / Da", CDivDa
    Rec "Bo \ Bo", CQuoBo
    Rec "Bo \ By", CQuoBy
    Rec "Bo \ In", CQuoIn
    Rec "Bo \ Lo", CQuoLo
    Rec "Bo \ Si", CQuoSi
    Rec "Bo \ Do", CQuoDo
    Rec "Bo \ Cu", CQuoCu
    Rec "Bo \ Da", CQuoDa
    Rec "Bo Mod Bo", CRemBo
    Rec "Bo Mod By", CRemBy
    Rec "Bo Mod In", CRemIn
    Rec "Bo Mod Lo", CRemLo
    Rec "Bo Mod Si", CRemSi
    Rec "Bo Mod Do", CRemDo
    Rec "Bo Mod Cu", CRemCu
    Rec "Bo Mod Da", CRemDa
    Rec "Bo ^ Bo", CPowBo
    Rec "Bo ^ By", CPowBy
    Rec "Bo ^ In", CPowIn
    Rec "Bo ^ Lo", CPowLo
    Rec "Bo And Bo", CAndBo
    Rec "Bo And By", CAndBy
    Rec "Bo And In", CAndIn
    Rec "Bo And Lo", CAndLo
    Rec "Bo And Si", CAndSi
    Rec "Bo And Do", CAndDo
    Rec "Bo And Cu", CAndCu
    Rec "Bo And Da", CAndDa
    Rec "Bo Or Bo", COrBo
    Rec "Bo Or By", COrBy
    Rec "Bo Or In", COrIn
    Rec "Bo Or Lo", COrLo
    Rec "Bo Or Si", COrSi
    Rec "Bo Or Do", COrDo
    Rec "Bo Or Cu", COrCu
    Rec "Bo Or Da", COrDa
    Rec "Bo Xor Bo", CXorBo
    Rec "Bo Xor By", CXorBy
    Rec "Bo Xor In", CXorIn
    Rec "Bo Xor Lo", CXorLo
    Rec "Bo Xor Si", CXorSi
    Rec "Bo Xor Do", CXorDo
    Rec "Bo Xor Cu", CXorCu
    Rec "Bo Xor Da", CXorDa
    Rec "Bo Eqv Bo", CEqvBo
    Rec "Bo Eqv By", CEqvBy
    Rec "Bo Eqv In", CEqvIn
    Rec "Bo Eqv Lo", CEqvLo
    Rec "Bo Eqv Si", CEqvSi
    Rec "Bo Eqv Do", CEqvDo
    Rec "Bo Eqv Cu", CEqvCu
    Rec "Bo Eqv Da", CEqvDa
    Rec "Bo Imp Bo", CImpBo
    Rec "Bo Imp By", CImpBy
    Rec "Bo Imp In", CImpIn
    Rec "Bo Imp Lo", CImpLo
    Rec "Bo Imp Si", CImpSi
    Rec "Bo Imp Do", CImpDo
    Rec "Bo Imp Cu", CImpCu
    Rec "Bo Imp Da", CImpDa
    Rec "Bo = Bo", CEqBo
    Rec "Bo = By", CEqBy
    Rec "Bo = In", CEqIn
    Rec "Bo = Lo", CEqLo
    Rec "Bo = Si", CEqSi
    Rec "Bo = Do", CEqDo
    Rec "Bo = Cu", CEqCu
    Rec "Bo = Da", CEqDa
    Rec "Bo < Bo", CLtBo
    Rec "Bo < By", CLtBy
    Rec "Bo < In", CLtIn
    Rec "Bo < Lo", CLtLo
    Rec "Bo < Si", CLtSi
    Rec "Bo < Do", CLtDo
    Rec "Bo < Cu", CLtCu
    Rec "Bo < Da", CLtDa
    Rec "Bo & Bo", CCatBo
    Rec "Bo & By", CCatBy
    Rec "Bo & In", CCatIn
    Rec "Bo & Lo", CCatLo
    Rec "Bo & Si", CCatSi
    Rec "Bo & Do", CCatDo
    Rec "Bo & Cu", CCatCu
    Rec "-Bo", CNeg
    Rec "Not Bo", CNot
    Rec "Bo As Integer", CToInteger
    Rec "Bo As Long", CToLong
    Rec "Bo As Single", CToSingle
    Rec "Bo As Double", CToDouble
    Rec "Bo As Currency", CToCurrency
    Rec "Bo As Date", CToDate
    Rec "Bo As Boolean", CToBoolean
    Rec "Bo As String", CToString
End Sub
