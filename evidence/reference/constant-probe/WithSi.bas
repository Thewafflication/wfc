Attribute VB_Name = "WithSi"
Option Explicit

Private Const CAddBo = KSi + KBo
Private Const CAddBy = KSi + KBy
Private Const CAddIn = KSi + KIn
Private Const CAddLo = KSi + KLo
Private Const CAddSi = KSi + KSi
Private Const CAddDo = KSi + KDo
Private Const CAddCu = KSi + KCu
Private Const CAddDa = KSi + KDa
Private Const CSubBo = KSi - KBo
Private Const CSubBy = KSi - KBy
Private Const CSubIn = KSi - KIn
Private Const CSubLo = KSi - KLo
Private Const CSubSi = KSi - KSi
Private Const CSubDo = KSi - KDo
Private Const CSubCu = KSi - KCu
Private Const CSubDa = KSi - KDa
Private Const CMulBo = KSi * KBo
Private Const CMulBy = KSi * KBy
Private Const CMulIn = KSi * KIn
Private Const CMulLo = KSi * KLo
Private Const CMulSi = KSi * KSi
Private Const CMulDo = KSi * KDo
Private Const CMulCu = KSi * KCu
Private Const CMulDa = KSi * KDa
Private Const CDivBo = KSi / KBo
Private Const CDivBy = KSi / KBy
Private Const CDivIn = KSi / KIn
Private Const CDivLo = KSi / KLo
Private Const CDivSi = KSi / KSi
Private Const CDivDo = KSi / KDo
Private Const CDivCu = KSi / KCu
Private Const CDivDa = KSi / KDa
Private Const CQuoBo = KSi \ KBo
Private Const CQuoBy = KSi \ KBy
Private Const CQuoIn = KSi \ KIn
Private Const CQuoLo = KSi \ KLo
Private Const CQuoSi = KSi \ KSi
Private Const CQuoDo = KSi \ KDo
Private Const CQuoCu = KSi \ KCu
Private Const CQuoDa = KSi \ KDa
Private Const CRemBo = KSi Mod KBo
Private Const CRemBy = KSi Mod KBy
Private Const CRemIn = KSi Mod KIn
Private Const CRemLo = KSi Mod KLo
Private Const CRemSi = KSi Mod KSi
Private Const CRemDo = KSi Mod KDo
Private Const CRemCu = KSi Mod KCu
Private Const CRemDa = KSi Mod KDa
Private Const CPowBo = KSi ^ KBo
Private Const CPowBy = KSi ^ KBy
Private Const CPowIn = KSi ^ KIn
Private Const CPowSi = KSi ^ KSi
Private Const CPowDo = KSi ^ KDo
Private Const CPowCu = KSi ^ KCu
Private Const CAndBo = KSi And KBo
Private Const CAndBy = KSi And KBy
Private Const CAndIn = KSi And KIn
Private Const CAndLo = KSi And KLo
Private Const CAndSi = KSi And KSi
Private Const CAndDo = KSi And KDo
Private Const CAndCu = KSi And KCu
Private Const CAndDa = KSi And KDa
Private Const COrBo = KSi Or KBo
Private Const COrBy = KSi Or KBy
Private Const COrIn = KSi Or KIn
Private Const COrLo = KSi Or KLo
Private Const COrSi = KSi Or KSi
Private Const COrDo = KSi Or KDo
Private Const COrCu = KSi Or KCu
Private Const COrDa = KSi Or KDa
Private Const CXorBo = KSi Xor KBo
Private Const CXorBy = KSi Xor KBy
Private Const CXorIn = KSi Xor KIn
Private Const CXorLo = KSi Xor KLo
Private Const CXorSi = KSi Xor KSi
Private Const CXorDo = KSi Xor KDo
Private Const CXorCu = KSi Xor KCu
Private Const CXorDa = KSi Xor KDa
Private Const CEqvBo = KSi Eqv KBo
Private Const CEqvBy = KSi Eqv KBy
Private Const CEqvIn = KSi Eqv KIn
Private Const CEqvLo = KSi Eqv KLo
Private Const CEqvSi = KSi Eqv KSi
Private Const CEqvDo = KSi Eqv KDo
Private Const CEqvCu = KSi Eqv KCu
Private Const CEqvDa = KSi Eqv KDa
Private Const CImpBo = KSi Imp KBo
Private Const CImpBy = KSi Imp KBy
Private Const CImpIn = KSi Imp KIn
Private Const CImpLo = KSi Imp KLo
Private Const CImpSi = KSi Imp KSi
Private Const CImpDo = KSi Imp KDo
Private Const CImpCu = KSi Imp KCu
Private Const CImpDa = KSi Imp KDa
Private Const CEqBo = KSi = KBo
Private Const CEqBy = KSi = KBy
Private Const CEqIn = KSi = KIn
Private Const CEqLo = KSi = KLo
Private Const CEqSi = KSi = KSi
Private Const CEqDo = KSi = KDo
Private Const CEqCu = KSi = KCu
Private Const CEqDa = KSi = KDa
Private Const CLtBo = KSi < KBo
Private Const CLtBy = KSi < KBy
Private Const CLtIn = KSi < KIn
Private Const CLtLo = KSi < KLo
Private Const CLtSi = KSi < KSi
Private Const CLtDo = KSi < KDo
Private Const CLtCu = KSi < KCu
Private Const CLtDa = KSi < KDa
Private Const CCatBo = KSi & KBo
Private Const CCatBy = KSi & KBy
Private Const CCatIn = KSi & KIn
Private Const CCatLo = KSi & KLo
Private Const CCatSi = KSi & KSi
Private Const CCatDo = KSi & KDo
Private Const CCatCu = KSi & KCu
Private Const CNeg = -KSi
Private Const CNot = Not KSi
Private Const CToByte As Byte = KSi
Private Const CToInteger As Integer = KSi
Private Const CToLong As Long = KSi
Private Const CToSingle As Single = KSi
Private Const CToDouble As Double = KSi
Private Const CToCurrency As Currency = KSi
Private Const CToDate As Date = KSi
Private Const CToBoolean As Boolean = KSi
Private Const CToString As String = KSi

Public Sub Run()
    Rec "Si + Bo", CAddBo
    Rec "Si + By", CAddBy
    Rec "Si + In", CAddIn
    Rec "Si + Lo", CAddLo
    Rec "Si + Si", CAddSi
    Rec "Si + Do", CAddDo
    Rec "Si + Cu", CAddCu
    Rec "Si + Da", CAddDa
    Rec "Si - Bo", CSubBo
    Rec "Si - By", CSubBy
    Rec "Si - In", CSubIn
    Rec "Si - Lo", CSubLo
    Rec "Si - Si", CSubSi
    Rec "Si - Do", CSubDo
    Rec "Si - Cu", CSubCu
    Rec "Si - Da", CSubDa
    Rec "Si * Bo", CMulBo
    Rec "Si * By", CMulBy
    Rec "Si * In", CMulIn
    Rec "Si * Lo", CMulLo
    Rec "Si * Si", CMulSi
    Rec "Si * Do", CMulDo
    Rec "Si * Cu", CMulCu
    Rec "Si * Da", CMulDa
    Rec "Si / Bo", CDivBo
    Rec "Si / By", CDivBy
    Rec "Si / In", CDivIn
    Rec "Si / Lo", CDivLo
    Rec "Si / Si", CDivSi
    Rec "Si / Do", CDivDo
    Rec "Si / Cu", CDivCu
    Rec "Si / Da", CDivDa
    Rec "Si \ Bo", CQuoBo
    Rec "Si \ By", CQuoBy
    Rec "Si \ In", CQuoIn
    Rec "Si \ Lo", CQuoLo
    Rec "Si \ Si", CQuoSi
    Rec "Si \ Do", CQuoDo
    Rec "Si \ Cu", CQuoCu
    Rec "Si \ Da", CQuoDa
    Rec "Si Mod Bo", CRemBo
    Rec "Si Mod By", CRemBy
    Rec "Si Mod In", CRemIn
    Rec "Si Mod Lo", CRemLo
    Rec "Si Mod Si", CRemSi
    Rec "Si Mod Do", CRemDo
    Rec "Si Mod Cu", CRemCu
    Rec "Si Mod Da", CRemDa
    Rec "Si ^ Bo", CPowBo
    Rec "Si ^ By", CPowBy
    Rec "Si ^ In", CPowIn
    Rec "Si ^ Si", CPowSi
    Rec "Si ^ Do", CPowDo
    Rec "Si ^ Cu", CPowCu
    Rec "Si And Bo", CAndBo
    Rec "Si And By", CAndBy
    Rec "Si And In", CAndIn
    Rec "Si And Lo", CAndLo
    Rec "Si And Si", CAndSi
    Rec "Si And Do", CAndDo
    Rec "Si And Cu", CAndCu
    Rec "Si And Da", CAndDa
    Rec "Si Or Bo", COrBo
    Rec "Si Or By", COrBy
    Rec "Si Or In", COrIn
    Rec "Si Or Lo", COrLo
    Rec "Si Or Si", COrSi
    Rec "Si Or Do", COrDo
    Rec "Si Or Cu", COrCu
    Rec "Si Or Da", COrDa
    Rec "Si Xor Bo", CXorBo
    Rec "Si Xor By", CXorBy
    Rec "Si Xor In", CXorIn
    Rec "Si Xor Lo", CXorLo
    Rec "Si Xor Si", CXorSi
    Rec "Si Xor Do", CXorDo
    Rec "Si Xor Cu", CXorCu
    Rec "Si Xor Da", CXorDa
    Rec "Si Eqv Bo", CEqvBo
    Rec "Si Eqv By", CEqvBy
    Rec "Si Eqv In", CEqvIn
    Rec "Si Eqv Lo", CEqvLo
    Rec "Si Eqv Si", CEqvSi
    Rec "Si Eqv Do", CEqvDo
    Rec "Si Eqv Cu", CEqvCu
    Rec "Si Eqv Da", CEqvDa
    Rec "Si Imp Bo", CImpBo
    Rec "Si Imp By", CImpBy
    Rec "Si Imp In", CImpIn
    Rec "Si Imp Lo", CImpLo
    Rec "Si Imp Si", CImpSi
    Rec "Si Imp Do", CImpDo
    Rec "Si Imp Cu", CImpCu
    Rec "Si Imp Da", CImpDa
    Rec "Si = Bo", CEqBo
    Rec "Si = By", CEqBy
    Rec "Si = In", CEqIn
    Rec "Si = Lo", CEqLo
    Rec "Si = Si", CEqSi
    Rec "Si = Do", CEqDo
    Rec "Si = Cu", CEqCu
    Rec "Si = Da", CEqDa
    Rec "Si < Bo", CLtBo
    Rec "Si < By", CLtBy
    Rec "Si < In", CLtIn
    Rec "Si < Lo", CLtLo
    Rec "Si < Si", CLtSi
    Rec "Si < Do", CLtDo
    Rec "Si < Cu", CLtCu
    Rec "Si < Da", CLtDa
    Rec "Si & Bo", CCatBo
    Rec "Si & By", CCatBy
    Rec "Si & In", CCatIn
    Rec "Si & Lo", CCatLo
    Rec "Si & Si", CCatSi
    Rec "Si & Do", CCatDo
    Rec "Si & Cu", CCatCu
    Rec "-Si", CNeg
    Rec "Not Si", CNot
    Rec "Si As Byte", CToByte
    Rec "Si As Integer", CToInteger
    Rec "Si As Long", CToLong
    Rec "Si As Single", CToSingle
    Rec "Si As Double", CToDouble
    Rec "Si As Currency", CToCurrency
    Rec "Si As Date", CToDate
    Rec "Si As Boolean", CToBoolean
    Rec "Si As String", CToString
End Sub
