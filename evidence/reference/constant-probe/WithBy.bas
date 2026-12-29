Attribute VB_Name = "WithBy"
Option Explicit

Private Const CAddBo = KBy + KBo
Private Const CAddBy = KBy + KBy
Private Const CAddIn = KBy + KIn
Private Const CAddLo = KBy + KLo
Private Const CAddSi = KBy + KSi
Private Const CAddDo = KBy + KDo
Private Const CAddCu = KBy + KCu
Private Const CAddDa = KBy + KDa
Private Const CSubBo = KBy - KBo
Private Const CSubBy = KBy - KBy
Private Const CSubIn = KBy - KIn
Private Const CSubLo = KBy - KLo
Private Const CSubSi = KBy - KSi
Private Const CSubDo = KBy - KDo
Private Const CSubCu = KBy - KCu
Private Const CSubDa = KBy - KDa
Private Const CMulBo = KBy * KBo
Private Const CMulBy = KBy * KBy
Private Const CMulIn = KBy * KIn
Private Const CMulLo = KBy * KLo
Private Const CMulSi = KBy * KSi
Private Const CMulDo = KBy * KDo
Private Const CMulCu = KBy * KCu
Private Const CMulDa = KBy * KDa
Private Const CDivBo = KBy / KBo
Private Const CDivBy = KBy / KBy
Private Const CDivIn = KBy / KIn
Private Const CDivLo = KBy / KLo
Private Const CDivSi = KBy / KSi
Private Const CDivDo = KBy / KDo
Private Const CDivCu = KBy / KCu
Private Const CDivDa = KBy / KDa
Private Const CQuoBo = KBy \ KBo
Private Const CQuoBy = KBy \ KBy
Private Const CQuoIn = KBy \ KIn
Private Const CQuoLo = KBy \ KLo
Private Const CQuoSi = KBy \ KSi
Private Const CQuoDo = KBy \ KDo
Private Const CQuoCu = KBy \ KCu
Private Const CQuoDa = KBy \ KDa
Private Const CRemBo = KBy Mod KBo
Private Const CRemBy = KBy Mod KBy
Private Const CRemIn = KBy Mod KIn
Private Const CRemLo = KBy Mod KLo
Private Const CRemSi = KBy Mod KSi
Private Const CRemDo = KBy Mod KDo
Private Const CRemCu = KBy Mod KCu
Private Const CRemDa = KBy Mod KDa
Private Const CPowBo = KBy ^ KBo
Private Const CPowBy = KBy ^ KBy
Private Const CPowIn = KBy ^ KIn
Private Const CPowSi = KBy ^ KSi
Private Const CPowDo = KBy ^ KDo
Private Const CPowCu = KBy ^ KCu
Private Const CAndBo = KBy And KBo
Private Const CAndBy = KBy And KBy
Private Const CAndIn = KBy And KIn
Private Const CAndLo = KBy And KLo
Private Const CAndSi = KBy And KSi
Private Const CAndDo = KBy And KDo
Private Const CAndCu = KBy And KCu
Private Const CAndDa = KBy And KDa
Private Const COrBo = KBy Or KBo
Private Const COrBy = KBy Or KBy
Private Const COrIn = KBy Or KIn
Private Const COrLo = KBy Or KLo
Private Const COrSi = KBy Or KSi
Private Const COrDo = KBy Or KDo
Private Const COrCu = KBy Or KCu
Private Const COrDa = KBy Or KDa
Private Const CXorBo = KBy Xor KBo
Private Const CXorBy = KBy Xor KBy
Private Const CXorIn = KBy Xor KIn
Private Const CXorLo = KBy Xor KLo
Private Const CXorSi = KBy Xor KSi
Private Const CXorDo = KBy Xor KDo
Private Const CXorCu = KBy Xor KCu
Private Const CXorDa = KBy Xor KDa
Private Const CEqvBo = KBy Eqv KBo
Private Const CEqvBy = KBy Eqv KBy
Private Const CEqvIn = KBy Eqv KIn
Private Const CEqvLo = KBy Eqv KLo
Private Const CEqvSi = KBy Eqv KSi
Private Const CEqvDo = KBy Eqv KDo
Private Const CEqvCu = KBy Eqv KCu
Private Const CEqvDa = KBy Eqv KDa
Private Const CImpBo = KBy Imp KBo
Private Const CImpBy = KBy Imp KBy
Private Const CImpIn = KBy Imp KIn
Private Const CImpLo = KBy Imp KLo
Private Const CImpSi = KBy Imp KSi
Private Const CImpDo = KBy Imp KDo
Private Const CImpCu = KBy Imp KCu
Private Const CImpDa = KBy Imp KDa
Private Const CEqBo = KBy = KBo
Private Const CEqBy = KBy = KBy
Private Const CEqIn = KBy = KIn
Private Const CEqLo = KBy = KLo
Private Const CEqSi = KBy = KSi
Private Const CEqDo = KBy = KDo
Private Const CEqCu = KBy = KCu
Private Const CEqDa = KBy = KDa
Private Const CLtBo = KBy < KBo
Private Const CLtBy = KBy < KBy
Private Const CLtIn = KBy < KIn
Private Const CLtLo = KBy < KLo
Private Const CLtSi = KBy < KSi
Private Const CLtDo = KBy < KDo
Private Const CLtCu = KBy < KCu
Private Const CLtDa = KBy < KDa
Private Const CCatBo = KBy & KBo
Private Const CCatBy = KBy & KBy
Private Const CCatIn = KBy & KIn
Private Const CCatLo = KBy & KLo
Private Const CCatSi = KBy & KSi
Private Const CCatDo = KBy & KDo
Private Const CCatCu = KBy & KCu
Private Const CNeg = -KBy
Private Const CNot = Not KBy
Private Const CToByte As Byte = KBy
Private Const CToInteger As Integer = KBy
Private Const CToLong As Long = KBy
Private Const CToSingle As Single = KBy
Private Const CToDouble As Double = KBy
Private Const CToCurrency As Currency = KBy
Private Const CToDate As Date = KBy
Private Const CToBoolean As Boolean = KBy
Private Const CToString As String = KBy

Public Sub Run()
    Rec "By + Bo", CAddBo
    Rec "By + By", CAddBy
    Rec "By + In", CAddIn
    Rec "By + Lo", CAddLo
    Rec "By + Si", CAddSi
    Rec "By + Do", CAddDo
    Rec "By + Cu", CAddCu
    Rec "By + Da", CAddDa
    Rec "By - Bo", CSubBo
    Rec "By - By", CSubBy
    Rec "By - In", CSubIn
    Rec "By - Lo", CSubLo
    Rec "By - Si", CSubSi
    Rec "By - Do", CSubDo
    Rec "By - Cu", CSubCu
    Rec "By - Da", CSubDa
    Rec "By * Bo", CMulBo
    Rec "By * By", CMulBy
    Rec "By * In", CMulIn
    Rec "By * Lo", CMulLo
    Rec "By * Si", CMulSi
    Rec "By * Do", CMulDo
    Rec "By * Cu", CMulCu
    Rec "By * Da", CMulDa
    Rec "By / Bo", CDivBo
    Rec "By / By", CDivBy
    Rec "By / In", CDivIn
    Rec "By / Lo", CDivLo
    Rec "By / Si", CDivSi
    Rec "By / Do", CDivDo
    Rec "By / Cu", CDivCu
    Rec "By / Da", CDivDa
    Rec "By \ Bo", CQuoBo
    Rec "By \ By", CQuoBy
    Rec "By \ In", CQuoIn
    Rec "By \ Lo", CQuoLo
    Rec "By \ Si", CQuoSi
    Rec "By \ Do", CQuoDo
    Rec "By \ Cu", CQuoCu
    Rec "By \ Da", CQuoDa
    Rec "By Mod Bo", CRemBo
    Rec "By Mod By", CRemBy
    Rec "By Mod In", CRemIn
    Rec "By Mod Lo", CRemLo
    Rec "By Mod Si", CRemSi
    Rec "By Mod Do", CRemDo
    Rec "By Mod Cu", CRemCu
    Rec "By Mod Da", CRemDa
    Rec "By ^ Bo", CPowBo
    Rec "By ^ By", CPowBy
    Rec "By ^ In", CPowIn
    Rec "By ^ Si", CPowSi
    Rec "By ^ Do", CPowDo
    Rec "By ^ Cu", CPowCu
    Rec "By And Bo", CAndBo
    Rec "By And By", CAndBy
    Rec "By And In", CAndIn
    Rec "By And Lo", CAndLo
    Rec "By And Si", CAndSi
    Rec "By And Do", CAndDo
    Rec "By And Cu", CAndCu
    Rec "By And Da", CAndDa
    Rec "By Or Bo", COrBo
    Rec "By Or By", COrBy
    Rec "By Or In", COrIn
    Rec "By Or Lo", COrLo
    Rec "By Or Si", COrSi
    Rec "By Or Do", COrDo
    Rec "By Or Cu", COrCu
    Rec "By Or Da", COrDa
    Rec "By Xor Bo", CXorBo
    Rec "By Xor By", CXorBy
    Rec "By Xor In", CXorIn
    Rec "By Xor Lo", CXorLo
    Rec "By Xor Si", CXorSi
    Rec "By Xor Do", CXorDo
    Rec "By Xor Cu", CXorCu
    Rec "By Xor Da", CXorDa
    Rec "By Eqv Bo", CEqvBo
    Rec "By Eqv By", CEqvBy
    Rec "By Eqv In", CEqvIn
    Rec "By Eqv Lo", CEqvLo
    Rec "By Eqv Si", CEqvSi
    Rec "By Eqv Do", CEqvDo
    Rec "By Eqv Cu", CEqvCu
    Rec "By Eqv Da", CEqvDa
    Rec "By Imp Bo", CImpBo
    Rec "By Imp By", CImpBy
    Rec "By Imp In", CImpIn
    Rec "By Imp Lo", CImpLo
    Rec "By Imp Si", CImpSi
    Rec "By Imp Do", CImpDo
    Rec "By Imp Cu", CImpCu
    Rec "By Imp Da", CImpDa
    Rec "By = Bo", CEqBo
    Rec "By = By", CEqBy
    Rec "By = In", CEqIn
    Rec "By = Lo", CEqLo
    Rec "By = Si", CEqSi
    Rec "By = Do", CEqDo
    Rec "By = Cu", CEqCu
    Rec "By = Da", CEqDa
    Rec "By < Bo", CLtBo
    Rec "By < By", CLtBy
    Rec "By < In", CLtIn
    Rec "By < Lo", CLtLo
    Rec "By < Si", CLtSi
    Rec "By < Do", CLtDo
    Rec "By < Cu", CLtCu
    Rec "By < Da", CLtDa
    Rec "By & Bo", CCatBo
    Rec "By & By", CCatBy
    Rec "By & In", CCatIn
    Rec "By & Lo", CCatLo
    Rec "By & Si", CCatSi
    Rec "By & Do", CCatDo
    Rec "By & Cu", CCatCu
    Rec "-By", CNeg
    Rec "Not By", CNot
    Rec "By As Byte", CToByte
    Rec "By As Integer", CToInteger
    Rec "By As Long", CToLong
    Rec "By As Single", CToSingle
    Rec "By As Double", CToDouble
    Rec "By As Currency", CToCurrency
    Rec "By As Date", CToDate
    Rec "By As Boolean", CToBoolean
    Rec "By As String", CToString
End Sub
