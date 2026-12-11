// The enumerations of the type libraries that come with VB6 (REQ-0097).

#include "library_constants.hpp"

#include <charconv>
#include <string>
#include <unordered_map>

namespace wfc::detail {

namespace {

struct Enumeration {
    std::string_view name;
    std::string_view constants;  // "name value name value ..."
};

// Read from the type libraries of MSVBVM60.DLL (VBA and VBRUN), stdole2.tlb,
// MSCOMCTL.OCX, MSCOMCT2.OCX, COMDLG32.OCX and MSWINSCK.OCX. Enumerations of
// the same name (MousePointerConstants, ErrorConstants) are one entry: no two
// of them give one name different values.
constexpr Enumeration kEnumerations[] = {
    {"VbVarType",
     "vbEmpty 0 vbNull 1 vbInteger 2 vbLong 3 vbSingle 4 vbDouble 5 "
     "vbCurrency 6 vbDate 7 vbString 8 vbObject 9 vbError 10 "
     "vbBoolean 11 vbVariant 12 vbDataObject 13 vbDecimal 14 vbByte 17 "
     "vbUserDefinedType 36 vbArray 8192"},
    {"VbMsgBoxStyle",
     "vbOKOnly 0 vbOKCancel 1 vbAbortRetryIgnore 2 vbYesNoCancel 3 "
     "vbYesNo 4 vbRetryCancel 5 vbCritical 16 vbQuestion 32 "
     "vbExclamation 48 vbInformation 64 vbDefaultButton1 0 "
     "vbDefaultButton2 256 vbDefaultButton3 512 vbDefaultButton4 768 "
     "vbApplicationModal 0 vbSystemModal 4096 vbMsgBoxHelpButton 16384 "
     "vbMsgBoxRight 524288 vbMsgBoxRtlReading 1048576 "
     "vbMsgBoxSetForeground 65536"},
    {"VbMsgBoxResult",
     "vbOK 1 vbCancel 2 vbAbort 3 vbRetry 4 vbIgnore 5 vbYes 6 vbNo 7"},
    {"VbFileAttribute",
     "vbNormal 0 vbReadOnly 1 vbHidden 2 vbSystem 4 vbVolume 8 "
     "vbDirectory 16 vbArchive 32 vbAlias 64"},
    {"VbStrConv",
     "vbUpperCase 1 vbLowerCase 2 vbProperCase 3 vbWide 4 vbNarrow 8 "
     "vbKatakana 16 vbHiragana 32 vbUnicode 64 vbFromUnicode 128"},
    {"VbDayOfWeek",
     "vbUseSystemDayOfWeek 0 vbSunday 1 vbMonday 2 vbTuesday 3 "
     "vbWednesday 4 vbThursday 5 vbFriday 6 vbSaturday 7"},
    {"VbFirstWeekOfYear",
     "vbUseSystem 0 vbFirstJan1 1 vbFirstFourDays 2 vbFirstFullWeek 3"},
    {"VbIMEStatus",
     "vbIMENoOp 0 vbIMEModeNoControl 0 vbIMEOn 1 vbIMEModeOn 1 "
     "vbIMEOff 2 vbIMEModeOff 2 vbIMEDisable 3 vbIMEModeDisable 3 "
     "vbIMEHiragana 4 vbIMEModeHiragana 4 vbIMEKatakanaDbl 5 "
     "vbIMEModeKatakana 5 vbIMEKatakanaSng 6 vbIMEModeKatakanaHalf 6 "
     "vbIMEAlphaDbl 7 vbIMEModeAlphaFull 7 vbIMEAlphaSng 8 "
     "vbIMEModeAlpha 8 vbIMEModeHangulFull 9 vbIMEModeHangul 10"},
    {"VbAppWinStyle",
     "vbHide 0 vbNormalFocus 1 vbMinimizedFocus 2 vbMaximizedFocus 3 "
     "vbNormalNoFocus 4 vbMinimizedNoFocus 6"},
    {"VbCompareMethod",
     "vbBinaryCompare 0 vbTextCompare 1 vbDatabaseCompare 2"},
    {"VbCalendar", "vbCalGreg 0 vbCalHijri 1"},
    {"VbDateTimeFormat",
     "vbGeneralDate 0 vbLongDate 1 vbShortDate 2 vbLongTime 3 "
     "vbShortTime 4"},
    {"VbTriState", "vbUseDefault -2 vbTrue -1 vbFalse 0"},
    {"VbCallType", "VbMethod 1 VbGet 2 VbLet 4 VbSet 8"},
    {"OLE_TRISTATE", "Unchecked 0 Checked 1 Gray 2"},
    {"LoadPictureConstants", "Default 0 Monochrome 1 VgaColor 2 Color 4"},
    {"PaletteModeConstants",
     "vbPaletteModeHalftone 0 vbPaletteModeUseZOrder 1 "
     "vbPaletteModeCustom 2 vbPaletteModeContainer 3 "
     "vbPaletteModeNone 4 vbPaletteModeObject 5"},
    {"AsyncTypeConstants",
     "vbAsyncTypePicture 0 vbAsyncTypeFile 1 vbAsyncTypeByteArray 2"},
    {"AsyncReadConstants",
     "vbAsyncReadSynchronousDownload 1 vbAsyncReadOfflineOperation 8 "
     "vbAsyncReadForceUpdate 16 vbAsyncReadResynchronize 512 "
     "vbAsyncReadGetFromCacheIfNetFail 524288"},
    {"AsyncStatusCodeConstants",
     "vbAsyncStatusCodeError 0 vbAsyncStatusCodeFindingResource 1 "
     "vbAsyncStatusCodeConnecting 2 vbAsyncStatusCodeRedirecting 3 "
     "vbAsyncStatusCodeBeginDownloadData 4 "
     "vbAsyncStatusCodeDownloadingData 5 "
     "vbAsyncStatusCodeEndDownloadData 6 "
     "vbAsyncStatusCodeUsingCachedCopy 10 "
     "vbAsyncStatusCodeSendingRequest 11 "
     "vbAsyncStatusCodeMIMETypeAvailable 13 "
     "vbAsyncStatusCodeCacheFileNameAvailable 14 "
     "vbAsyncStatusCodeBeginSyncOperation 15 "
     "vbAsyncStatusCodeEndSyncOperation 16"},
    {"LogEventTypeConstants",
     "vbLogEventTypeError 1 vbLogEventTypeWarning 2 "
     "vbLogEventTypeInformation 4"},
    {"QueryUnloadConstants",
     "vbFormControlMenu 0 vbFormCode 1 vbAppWindows 2 "
     "vbAppTaskManager 3 vbFormMDIForm 4 vbFormOwner 5"},
    {"ZOrderConstants", "vbBringToFront 0 vbSendToBack 1"},
    {"ShiftConstants", "vbShiftMask 1 vbCtrlMask 2 vbAltMask 4"},
    {"MouseButtonConstants", "vbLeftButton 1 vbRightButton 2 vbMiddleButton 4"},
    {"ApplicationStartConstants", "vbSModeStandalone 0 vbSModeAutomation 1"},
    {"ScrollBarConstants", "vbSBNone 0 vbHorizontal 1 vbVertical 2 vbBoth 3"},
    {"ShapeConstants",
     "vbShapeRectangle 0 vbShapeSquare 1 vbShapeOval 2 vbShapeCircle 3 "
     "vbShapeRoundedRectangle 4 vbShapeRoundedSquare 5"},
    {"PictureTypeConstants",
     "vbPicTypeNone 0 vbPicTypeBitmap 1 vbPicTypeMetafile 2 "
     "vbPicTypeIcon 3 vbPicTypeEMetafile 4"},
    {"ComboBoxConstants",
     "vbComboDropdown 0 vbComboSimple 1 vbComboDropdownList 2"},
    {"MultiSelectConstants",
     "vbMultiSelectNone 0 vbMultiSelectSimple 1 vbMultiSelectExtended 2"},
    {"DataErrorConstants", "vbDataErrContinue 0 vbDataErrDisplay 1"},
    {"DataValidateConstants",
     "vbDataActionCancel 0 vbDataActionMoveFirst 1 "
     "vbDataActionMovePrevious 2 vbDataActionMoveNext 3 "
     "vbDataActionMoveLast 4 vbDataActionAddNew 5 vbDataActionUpdate 6 "
     "vbDataActionDelete 7 vbDataActionFind 8 vbDataActionBookmark 9 "
     "vbDataActionClose 10 vbDataActionUnload 11"},
    {"DataBOFconstants", "vbMoveFirst 0 vbBOF 1"},
    {"DataEOFConstants", "vbMoveLast 0 vbEOF 1 vbAddNew 2"},
    {"DefaultCursorTypeConstants",
     "vbUseDefaultCursor 0 vbUseODBCCursor 1 vbUseServersideCursor 2"},
    {"VariantTypeConstants",
     "vbVEmpty 0 vbVNull 1 vbVInteger 2 vbVLong 3 vbVSingle 4 "
     "vbVDouble 5 vbVCurrency 6 vbVDate 7 vbVString 8"},
    {"LinkErrorConstants",
     "vbWrongFormat 1 vbDDESourceClosed 6 vbTooManyLinks 7 "
     "vbDataTransferFailed 8"},
    {"LinkModeConstants",
     "vbLinkNone 0 vbLinkSource 1 vbLinkAutomatic 1 vbLinkManual 2 "
     "vbLinkNotify 3"},
    {"OldLinkModeConstants", "vbHot 1 vbServer 1 vbCold 2"},
    {"ClipBoardConstants",
     "vbCFLink -16640 vbCFText 1 vbCFBitmap 2 vbCFMetafile 3 vbCFDIB 8 "
     "vbCFPalette 9 vbCFEMetafile 14 vbCFFiles 15 vbCFRTF -16639 "
     "ccCFText 1 ccCFBitmap 2 ccCFMetafile 3 ccCFDIB 8 ccCFPalette 9 "
     "ccCFEMetafile 14 ccCFFiles 15 ccCFRTF -16639 cc2CFText 1 "
     "cc2CFBitmap 2 cc2CFMetafile 3 cc2CFDIB 8 cc2CFPalette 9 "
     "cc2CFEMetafile 14 cc2CFFiles 15 cc2CFRTF -16639"},
    {"DragOverConstants",
     "vbEnter 0 vbLeave 1 vbOver 2 ccEnter 0 ccLeave 1 ccOver 2 "
     "cc2Enter 0 cc2Leave 1 cc2Over 2"},
    {"DragConstants", "vbCancel 0 vbBeginDrag 1 vbEndDrag 2"},
    {"DragModeConstants", "vbManual 0 vbAutomatic 1"},
    {"OLEDropEffectConstants",
     "vbDropEffectNone 0 vbDropEffectCopy 1 vbDropEffectMove 2 "
     "vbDropEffectScroll -2147483648 ccOLEDropEffectNone 0 "
     "ccOLEDropEffectCopy 1 ccOLEDropEffectMove 2 "
     "ccOLEDropEffectScroll -2147483648 cc2OLEDropEffectNone 0 "
     "cc2OLEDropEffectCopy 1 cc2OLEDropEffectMove 2 "
     "cc2OLEDropEffectScroll -2147483648"},
    {"OLEDragConstants",
     "vbOLEDragManual 0 vbOLEDragAutomatic 1 ccOLEDragManual 0 "
     "ccOLEDragAutomatic 1"},
    {"OLEDropConstants",
     "vbOLEDropNone 0 vbOLEDropManual 1 vbOLEDropAutomatic 2 "
     "ccOLEDropNone 0 ccOLEDropManual 1 cc2OLEDropNone 0 "
     "cc2OLEDropManual 1"},
    {"FormShowConstants", "vbModeless 0 vbModal 1"},
    {"FormArrangeConstants",
     "vbCascade 0 vbTileHorizontal 1 vbTileVertical 2 vbArrangeIcons 3"},
    {"FormWindowStateConstants", "vbNormal 0 vbMinimized 1 vbMaximized 2"},
    {"KeyCodeConstants",
     "vbKeyLButton 1 vbKeyRButton 2 vbKeyCancel 3 vbKeyMButton 4 "
     "vbKeyBack 8 vbKeyTab 9 vbKeyClear 12 vbKeyReturn 13 vbKeyShift 16 "
     "vbKeyControl 17 vbKeyMenu 18 vbKeyPause 19 vbKeyCapital 20 "
     "vbKeyEscape 27 vbKeySpace 32 vbKeyPageUp 33 vbKeyPageDown 34 "
     "vbKeyEnd 35 vbKeyHome 36 vbKeyLeft 37 vbKeyUp 38 vbKeyRight 39 "
     "vbKeyDown 40 vbKeySelect 41 vbKeyPrint 42 vbKeyExecute 43 "
     "vbKeySnapshot 44 vbKeyInsert 45 vbKeyDelete 46 vbKeyHelp 47 "
     "vbKeyNumlock 144 vbKeyScrollLock 145 vbKeyA 65 vbKeyB 66 "
     "vbKeyC 67 vbKeyD 68 vbKeyE 69 vbKeyF 70 vbKeyG 71 vbKeyH 72 "
     "vbKeyI 73 vbKeyJ 74 vbKeyK 75 vbKeyL 76 vbKeyM 77 vbKeyN 78 "
     "vbKeyO 79 vbKeyP 80 vbKeyQ 81 vbKeyR 82 vbKeyS 83 vbKeyT 84 "
     "vbKeyU 85 vbKeyV 86 vbKeyW 87 vbKeyX 88 vbKeyY 89 vbKeyZ 90 "
     "vbKey0 48 vbKey1 49 vbKey2 50 vbKey3 51 vbKey4 52 vbKey5 53 "
     "vbKey6 54 vbKey7 55 vbKey8 56 vbKey9 57 vbKeyNumpad0 96 "
     "vbKeyNumpad1 97 vbKeyNumpad2 98 vbKeyNumpad3 99 vbKeyNumpad4 100 "
     "vbKeyNumpad5 101 vbKeyNumpad6 102 vbKeyNumpad7 103 "
     "vbKeyNumpad8 104 vbKeyNumpad9 105 vbKeyMultiply 106 vbKeyAdd 107 "
     "vbKeySeparator 108 vbKeySubtract 109 vbKeyDecimal 110 "
     "vbKeyDivide 111 vbKeyF1 112 vbKeyF2 113 vbKeyF3 114 vbKeyF4 115 "
     "vbKeyF5 116 vbKeyF6 117 vbKeyF7 118 vbKeyF8 119 vbKeyF9 120 "
     "vbKeyF10 121 vbKeyF11 122 vbKeyF12 123 vbKeyF13 124 vbKeyF14 125 "
     "vbKeyF15 126 vbKeyF16 127"},
    {"MenuAccelConstants",
     "vbMenuAccelCtrlA 1 vbMenuAccelCtrlB 2 vbMenuAccelCtrlC 3 "
     "vbMenuAccelCtrlD 4 vbMenuAccelCtrlE 5 vbMenuAccelCtrlF 6 "
     "vbMenuAccelCtrlG 7 vbMenuAccelCtrlH 8 vbMenuAccelCtrlI 9 "
     "vbMenuAccelCtrlJ 10 vbMenuAccelCtrlK 11 vbMenuAccelCtrlL 12 "
     "vbMenuAccelCtrlM 13 vbMenuAccelCtrlN 14 vbMenuAccelCtrlO 15 "
     "vbMenuAccelCtrlP 16 vbMenuAccelCtrlQ 17 vbMenuAccelCtrlR 18 "
     "vbMenuAccelCtrlS 19 vbMenuAccelCtrlT 20 vbMenuAccelCtrlU 21 "
     "vbMenuAccelCtrlV 22 vbMenuAccelCtrlW 23 vbMenuAccelCtrlX 24 "
     "vbMenuAccelCtrlY 25 vbMenuAccelCtrlZ 26 vbMenuAccelF1 27 "
     "vbMenuAccelF2 28 vbMenuAccelF3 29 vbMenuAccelF4 30 "
     "vbMenuAccelF5 31 vbMenuAccelF6 32 vbMenuAccelF7 33 "
     "vbMenuAccelF8 34 vbMenuAccelF9 35 vbMenuAccelF11 36 "
     "vbMenuAccelF12 37 vbMenuAccelCtrlF1 38 vbMenuAccelCtrlF2 39 "
     "vbMenuAccelCtrlF3 40 vbMenuAccelCtrlF4 41 vbMenuAccelCtrlF5 42 "
     "vbMenuAccelCtrlF6 43 vbMenuAccelCtrlF7 44 vbMenuAccelCtrlF8 45 "
     "vbMenuAccelCtrlF9 46 vbMenuAccelCtrlF11 47 vbMenuAccelCtrlF12 48 "
     "vbMenuAccelShiftF1 49 vbMenuAccelShfitF2 50 vbMenuAccelShiftF3 51 "
     "vbMenuAccelShiftF4 52 vbMenuAccelShiftF5 53 vbMenuAccelShiftF6 54 "
     "vbMenuAccelShiftF7 55 vbMenuAccelShiftF8 56 vbMenuAccelShiftF9 57 "
     "vbMenuAccelShiftF11 58 vbMenuAccelShiftF12 59 "
     "vbMenuAccelShiftCtrlF1 60 vbMenuAccelShiftCtrlF2 61 "
     "vbMenuAccelShiftCtrlF3 62 vbMenuAccelShiftCtrlF4 63 "
     "vbMenuAccelShiftCtrlF5 64 vbMenuAccelShiftCtrlF6 65 "
     "vbMenuAccelShiftCtrlF7 66 vbMenuAccelShiftCtrlF8 67 "
     "vbMenuAccelShiftCtrlF9 68 vbMenuAccelShiftCtrlF11 69 "
     "vbMenuAccelShiftCtrlF12 70 vbMenuAccelCtrlIns 71 "
     "vbMenuAccelShiftIns 72 vbMenuAccelDel 73 vbMenuAccelShiftDel 74 "
     "vbMenuAccelAltBksp 75"},
    {"ColorConstants",
     "vbBlack 0 vbRed 255 vbGreen 65280 vbYellow 65535 vbBlue 16711680 "
     "vbMagenta 16711935 vbCyan 16776960 vbWhite 16777215 "
     "cdlCCRGBInit 1 cdlCCFullOpen 2 cdlCCPreventFullOpen 4 "
     "cdlCCHelpButton 8"},
    {"SystemColorConstants",
     "vbScrollBars -2147483648 vbDesktop -2147483647 "
     "vbActiveTitleBar -2147483646 vbInactiveTitleBar -2147483645 "
     "vbMenuBar -2147483644 vbWindowBackground -2147483643 "
     "vbWindowFrame -2147483642 vbMenuText -2147483641 "
     "vbWindowText -2147483640 vbTitleBarText -2147483639 "
     "vbActiveBorder -2147483638 vbInactiveBorder -2147483637 "
     "vbApplicationWorkspace -2147483636 vbHighlight -2147483635 "
     "vbHighlightText -2147483634 vbButtonFace -2147483633 "
     "vbButtonShadow -2147483632 vbGrayText -2147483631 "
     "vbButtonText -2147483630 vbActiveTitleBarText -2147483639 "
     "vbInactiveTitleBarText -2147483629 "
     "vbInactiveCaptionText -2147483629 vb3DHighlight -2147483628 "
     "vb3DFace -2147483633 vb3DShadow -2147483632 "
     "vb3DDKShadow -2147483627 vb3DLight -2147483626 "
     "vbInfoText -2147483625 vbInfoBackground -2147483624"},
    {"AlignConstants",
     "vbAlignNone 0 vbAlignTop 1 vbAlignBottom 2 vbAlignLeft 3 "
     "vbAlignRight 4"},
    {"AlignmentConstants",
     "vbLeftJustify 0 vbRightJustify 1 vbCenter 2 cc2AlignmentLeft 0 "
     "cc2AlignmentRight 1"},
    {"FormBorderStyleConstants",
     "vbBSNone 0 vbFixedSingle 1 vbSizable 2 vbFixedDouble 3 "
     "vbFixedDialog 3 vbFixedToolWindow 4 vbSizableToolWindow 5"},
    {"BorderStyleConstants",
     "vbTransparent 0 vbBSSolid 1 vbBSDash 2 vbBSDot 3 vbBSDashDot 4 "
     "vbBSDashDotDot 5 vbBSInsideSolid 6 ccNone 0 ccFixedSingle 1 "
     "cc2None 0 cc2FixedSingle 1"},
    {"MousePointerConstants",
     "vbDefault 0 vbArrow 1 vbCrosshair 2 vbIbeam 3 vbIconPointer 4 "
     "vbSizePointer 5 vbSizeNESW 6 vbSizeNS 7 vbSizeNWSE 8 vbSizeWE 9 "
     "vbUpArrow 10 vbHourglass 11 vbNoDrop 12 vbArrowHourglass 13 "
     "vbArrowQuestion 14 vbSizeAll 15 vbCustom 99 ccDefault 0 ccArrow 1 "
     "ccCross 2 ccIBeam 3 ccIcon 4 ccSize 5 ccSizeNESW 6 ccSizeNS 7 "
     "ccSizeNWSE 8 ccSizeEW 9 ccUpArrow 10 ccHourglass 11 ccNoDrop 12 "
     "ccArrowHourglass 13 ccArrowQuestion 14 ccSizeAll 15 ccCustom 99 "
     "cc2Default 0 cc2Arrow 1 cc2Cross 2 cc2IBeam 3 cc2Icon 4 cc2Size 5 "
     "cc2SizeNESW 6 cc2SizeNS 7 cc2SizeNWSE 8 cc2SizeEW 9 cc2UpArrow 10 "
     "cc2Hourglass 11 cc2NoDrop 12 cc2ArrowHourglass 13 "
     "cc2ArrowQuestion 14 cc2SizeAll 15 cc2Custom 99"},
    {"DrawModeConstants",
     "vbBlackness 1 vbNotMergePen 2 vbMaskNotPen 3 vbNotCopyPen 4 "
     "vbMaskPenNot 5 vbInvert 6 vbXorPen 7 vbNotMaskPen 8 vbMaskPen 9 "
     "vbNotXorPen 10 vbNop 11 vbMergeNotPen 12 vbCopyPen 13 "
     "vbMergePenNot 14 vbMergePen 15 vbWhiteness 16"},
    {"StartUpPositionConstants",
     "vbStartUpManual 0 vbStartUpOwner 1 vbStartUpScreen 2 "
     "vbStartUpWindowsDefault 3"},
    {"DrawStyleConstants",
     "vbSolid 0 vbDash 1 vbDot 2 vbDashDot 3 vbDashDotDot 4 "
     "vbInvisible 5 vbInsideSolid 6"},
    {"FillStyleConstants",
     "vbFSSolid 0 vbFSTransparent 1 vbHorizontalLine 2 vbVerticalLine 3 "
     "vbUpwardDiagonal 4 vbDownwardDiagonal 5 vbCross 6 "
     "vbDiagonalCross 7"},
    {"ScaleModeConstants",
     "vbUser 0 vbTwips 1 vbPoints 2 vbPixels 3 vbCharacters 4 "
     "vbInches 5 vbMillimeters 6 vbCentimeters 7 vbHimetric 8 "
     "vbContainerPosition 9 vbContainerSize 10"},
    {"OLEContainerConstants",
     "vbOLELinked 0 vbOLEEmbedded 1 vbOLENone 3 vbOLEEither 2 "
     "vbOLEAutomatic 0 vbOLEFrozen 1 vbOLEManual 2 "
     "vbOLEActivateManual 0 vbOLEActivateGetFocus 1 "
     "vbOLEActivateDoubleclick 2 vbOLEActivateAuto 3 vbOLESizeClip 0 "
     "vbOLESizeStretch 1 vbOLESizeAutoSize 2 vbOLESizeZoom 3 "
     "vbOLEDisplayContent 0 vbOLEDisplayIcon 1 vbOLEChanged 0 "
     "vbOLESaved 1 vbOLEClosed 2 vbOLERenamed 3 vbOLEPrimary 0 "
     "vbOLEShow -1 vbOLEOpen -2 vbOLEHide -3 vbOLEUIActivate -4 "
     "vbOLEInPlaceActivate -5 vbOLEDiscardUndoState -6 "
     "vbOLEFlagGrayed 1 vbOLEFlagDisabled 2 vbOLEFlagChecked 8 "
     "vbOLEFlagSeparator 2048 vbOLEMiscFlagMemStorage 1 "
     "vbOLEMiscFlagDisableInPlace 2"},
    {"MenuControlConstants",
     "vbPopupMenuLeftAlign 0 vbPopupMenuCenterAlign 4 "
     "vbPopupMenuRightAlign 8 vbPopupMenuLeftButton 0 "
     "vbPopupMenuRightButton 2"},
    {"PrinterObjectConstants",
     "vbPRCMMonochrome 1 vbPRCMColor 2 vbPRDPSimplex 1 "
     "vbPRDPHorizontal 2 vbPRDPVertical 3 vbPRORPortrait 1 "
     "vbPRORLandscape 2 vbPRPQDraft -1 vbPRPQLow -2 vbPRPQMedium -3 "
     "vbPRPQHigh -4 vbPRBNUpper 1 vbPRBNLower 2 vbPRBNMiddle 3 "
     "vbPRBNManual 4 vbPRBNEnvelope 5 vbPRBNEnvManual 6 vbPRBNAuto 7 "
     "vbPRBNTractor 8 vbPRBNSmallFmt 9 vbPRBNLargeFmt 10 "
     "vbPRBNLargeCapacity 11 vbPRBNCassette 14 vbPRPSLetter 1 "
     "vbPRPSLetterSmall 2 vbPRPSTabloid 3 vbPRPSLedger 4 vbPRPSLegal 5 "
     "vbPRPSStatement 6 vbPRPSExecutive 7 vbPRPSA3 8 vbPRPSA4 9 "
     "vbPRPSA4Small 10 vbPRPSA5 11 vbPRPSB4 12 vbPRPSB5 13 "
     "vbPRPSFolio 14 vbPRPSQuarto 15 vbPRPS10x14 16 vbPRPS11x17 17 "
     "vbPRPSNote 18 vbPRPSEnv9 19 vbPRPSEnv10 20 vbPRPSEnv11 21 "
     "vbPRPSEnv12 22 vbPRPSEnv14 23 vbPRPSCSheet 24 vbPRPSDSheet 25 "
     "vbPRPSESheet 26 vbPRPSEnvDL 27 vbPRPSEnvC3 29 vbPRPSEnvC4 30 "
     "vbPRPSEnvC5 28 vbPRPSEnvC6 31 vbPRPSEnvC65 32 vbPRPSEnvB4 33 "
     "vbPRPSEnvB5 34 vbPRPSEnvB6 35 vbPRPSEnvItaly 36 "
     "vbPRPSEnvMonarch 37 vbPRPSEnvPersonal 38 vbPRPSFanfoldUS 39 "
     "vbPRPSFanfoldStdGerman 40 vbPRPSFanfoldLglGerman 41 vbPRPSUser 256"},
    {"RasterOpConstants",
     "vbDstInvert 5570569 vbMergeCopy 12583114 vbMergePaint 12255782 "
     "vbNotSrcCopy 3342344 vbNotSrcErase 1114278 vbSrcAnd 8913094 "
     "vbSrcCopy 13369376 vbSrcErase 4457256 vbSrcInvert 6684742 "
     "vbSrcPaint 15597702 vbPatCopy 15728673 vbPatPaint 16452105 "
     "vbPatInvert 5898313"},
    {"CheckBoxConstants", "vbUnchecked 0 vbChecked 1 vbGrayed 2"},
    {"LoadResConstants", "vbResBitmap 0 vbResIcon 1 vbResCursor 2"},
    {"ButtonConstants", "vbButtonStandard 0 vbButtonGraphical 1"},
    {"ListBoxConstants", "vbListBoxStandard 0 vbListBoxCheckbox 1"},
    {"ParentControlsType", "vbNoExtender 0 vbExtender 1"},
    {"LoadPictureSizeConstants",
     "vbLPSmall 0 vbLPLarge 1 vbLPSmallShell 2 vbLPLargeShell 3 "
     "vbLPCustom 4"},
    {"LoadPictureColorConstants",
     "vbLPDefault 0 vbLPMonochrome 1 vbLPVGAColor 2 vbLPColor 3"},
    {"HitResultConstants",
     "vbHitResultOutside 0 vbHitResultTransparent 1 vbHitResultClose 2 "
     "vbHitResultHit 3"},
    {"LogModeConstants",
     "vbLogAuto 0 vbLogOff 1 vbLogToFile 2 vbLogToNT 3 "
     "vbLogOverwrite 16 vbLogThreadID 32"},
    {"AppearanceConstants", "ccFlat 0 cc3D 1 cc2Flat 0 cc23D 1"},
    {"VB4AppearanceConstants", "vbFlat 0 vb3D 1"},
    {"ScrollingConstants", "ccScrollingStandard 0 ccScrollingSmooth 1"},
    {"OrientationConstants",
     "ccOrientationHorizontal 0 ccOrientationVertical 1 "
     "cc2OrientationVertical 0 cc2OrientationHorizontal 1"},
    {"ErrorConstants",
     "ccInvalidProcedureCall 5 ccOutOfMemory 7 ccTypeMismatch 13 "
     "ccObjectVariableNotSet 91 ccInvalidPropertyValue 380 "
     "ccSetNotSupportedAtRuntime 382 ccSetNotSupported 383 "
     "ccSetNotPermitted 387 ccGetNotSupported 394 ccInvalidPicture 481 "
     "ccInvalidObjectUse 425 ccWrongClipboardFormat 461 "
     "ccDataObjectLocked 672 ccExpectedAnArgument 673 "
     "ccRecursiveOleDrag 674 ccFormatNotByteArray 675 "
     "ccDataNotSetForFormat 676 ccIndexOutOfBounds 35600 "
     "ccElemNotFound 35601 ccNonUniqueKey 35602 ccInvalidKey 35603 "
     "ccElemNotPartOfCollection 35605 "
     "ccCollectionChangedDuringEnum 35606 ccWouldIntroduceCycle 35614 "
     "ccMissingRequiredArg 35607 ccBadObjectReference 35610 "
     "ccCircularReference 35700 ccCol1MustBeLeftAligned 35604 "
     "ccReadOnlyIfHasImages 35611 ccImageListMustBeInitialized 35613 "
     "ccNotSameSize 35615 ccImageListLocked 35617 "
     "ccMaxPanelsExceeded 35616 ccMaxButtonsExceeded 35619 "
     "ccInvalidSafeModeProcCall 680 cc2BadFileNameOrNumber 52 "
     "cc2FileNotFound 53 cc2InvalidPropertyValue 380 "
     "cc2SetNotSupportedAtRuntime 382 cc2SetNotSupported 383 "
     "cc2GetNotSupported 394 cc2DataObjectLocked 672 "
     "cc2ExpectedAnArgument 673 cc2InvalidProcedureCall 5 "
     "cc2InvalidObjectUse 425 cc2WrongClipboardFormat 461 "
     "cc2RecursiveOleDrag 674 cc2FormatNotByteArray 675 "
     "cc2DataNotSetForFormat 676 cc2InconsistentObject 35750 "
     "cc2ErrorDuringSet 35751 cc2ErrorOpeningVideo 35752 "
     "cc2ErrorPlayingVideo 35753 cc2VideoNotOpen 35755 "
     "cc2ErrorStoppingVideo 35757 cc2ErrorClosingVideo 35758 "
     "cc2CantStopAutoPlay 35759 cc2NoValidBuddyCtl 35754 "
     "cc2AutoBuddyNotSet 35756 cc2BuddyNotASibling 35760 "
     "cc2NoUpDownAsBuddy 35761 cc2InvalidRange 35770 "
     "cc2InvalidMaxDate 35771 cc2InvalidMinDate 35772 "
     "cc2DateOutOfRange 35773 cc2InvalidMaxDateMin 35774 "
     "cc2InvalidMinDateMax 35775 cc2InvalidRowColValue 35776 "
     "cc2InvalidRowColTotal 35777 cc2MonthViewError 35778 "
     "cc2SetDayMultiSelectOn 35779 cc2SetDayOfWeekMultiSelectOn 35780 "
     "cc2SetMonthMultiSelectOn 35781 cc2SetWeekMultiSelectOn 35782 "
     "cc2SetYearMultiSelectOn 35783 "
     "cc2SetMaxSelCountMultiSelectOff 35784 "
     "cc2SetSelEndMultiSelectOff 35785 "
     "cc2SetSelStartMultiSelectOff 35786 cc2NullValueNotAllowed 35787 "
     "cc2DTPickerError 35788 cc2ScrollValueOutOfRange 35789 "
     "cdlInvalidPropertyValue 380 cdlGetNotSupported 394 "
     "cdlSetNotSupported 383 cdlAlloc 32752 cdlCancel 32755 "
     "cdlDialogFailure -32768 cdlFindResFailure 32761 cdlHelp 32751 "
     "cdlInitialization 32765 cdlLoadResFailure 32760 "
     "cdlLoadStrFailure 32762 cdlLockResFailure 32759 "
     "cdlMemAllocFailure 32758 cdlMemLockFailure 32757 cdlNoFonts 24574 "
     "cdlBufferTooSmall 20476 cdlInvalidFileName 20477 "
     "cdlSubclassFailure 20478 cdlCreateICFailure 28661 "
     "cdlDndmMismatch 28662 cdlGetDevModeFail 28666 "
     "cdlInitFailure 28665 cdlLoadDrvFailure 28667 "
     "cdlNoDefaultPrn 28663 cdlNoDevices 28664 cdlParseFailure 28669 "
     "cdlPrinterCodes 28671 cdlPrinterNotFound 28660 "
     "cdlRetDefFailure 28668 cdlSetupFailure 28670 cdlNoTemplate 32764 "
     "cdlNoInstance 32763 cdlInvalidSafeModeProcCall 680 "
     "sckInvalidPropertyValue 380 sckGetNotSupported 394 "
     "sckSetNotSupported 383 sckOutOfMemory 7 sckBadState 40006 "
     "sckInvalidArg 40014 sckSuccess 40017 sckUnsupported 40018 "
     "sckInvalidOp 40020 sckOutOfRange 40021 sckWrongProtocol 40026 "
     "sckOpCanceled 10004 sckInvalidArgument 10014 sckWouldBlock 10035 "
     "sckInProgress 10036 sckAlreadyComplete 10037 sckNotSocket 10038 "
     "sckMsgTooBig 10040 sckPortNotSupported 10043 "
     "sckAddressInUse 10048 sckAddressNotAvailable 10049 "
     "sckNetworkSubsystemFailed 10050 sckNetworkUnreachable 10051 "
     "sckNetReset 10052 sckConnectAborted 10053 "
     "sckConnectionReset 10054 sckNoBufferSpace 10055 "
     "sckAlreadyConnected 10056 sckNotConnected 10057 "
     "sckSocketShutdown 10058 sckTimedout 10060 "
     "sckConnectionRefused 10061 sckNotInitialized 10093 "
     "sckHostNotFound 11001 sckHostNotFoundTryAgain 11002 "
     "sckNonRecoverableError 11003 sckNoData 11004"},
    {"TabWidthStyleConstants", "tabJustified 0 tabNonJustified 1 tabFixed 2"},
    {"TabStyleConstants", "tabTabs 0 tabButtons 1 tabFlatButtons 2"},
    {"PlacementConstants",
     "tabPlacementTop 0 tabPlacementBottom 1 tabPlacementLeft 2 "
     "tabPlacementRight 3"},
    {"TabSelStyleConstants", "tabTabStandard 0 tabTabOpposite 1"},
    {"ButtonStyleConstants",
     "tbrDefault 0 tbrCheck 1 tbrButtonGroup 2 tbrSeparator 3 "
     "tbrPlaceholder 4 tbrDropdown 5"},
    {"ValueConstants", "tbrUnpressed 0 tbrPressed 1"},
    {"ToolbarStyleConstants", "tbrStandard 0 tbrFlat 1"},
    {"ToolbarTextAlignConstants", "tbrTextAlignBottom 0 tbrTextAlignRight 1"},
    {"SbarStyleConstants", "sbrNormal 0 sbrSimple 1"},
    {"PanelAlignmentConstants", "sbrLeft 0 sbrCenter 1 sbrRight 2"},
    {"PanelAutoSizeConstants", "sbrNoAutoSize 0 sbrSpring 1 sbrContents 2"},
    {"PanelBevelConstants", "sbrNoBevel 0 sbrInset 1 sbrRaised 2"},
    {"PanelStyleConstants",
     "sbrText 0 sbrCaps 1 sbrNum 2 sbrIns 3 sbrScrl 4 sbrTime 5 "
     "sbrDate 6 sbrKana 7"},
    {"LabelEditConstants", "tvwAutomatic 0 tvwManual 1"},
    {"TreeLineStyleConstants", "tvwTreeLines 0 tvwRootLines 1"},
    {"TreeStyleConstants",
     "tvwTextOnly 0 tvwPictureText 1 tvwPlusMinusText 2 "
     "tvwPlusPictureText 3 tvwTreelinesText 4 tvwTreelinesPictureText 5 "
     "tvwTreelinesPlusMinusText 6 tvwTreelinesPlusMinusPictureText 7"},
    {"TreeRelationshipConstants",
     "tvwFirst 0 tvwLast 1 tvwNext 2 tvwPrevious 3 tvwChild 4"},
    {"ListTextBackgroundConstants", "lvwTransparent 0 lvwOpaque 1"},
    {"ListArrangeConstants", "lvwNone 0 lvwAutoLeft 1 lvwAutoTop 2"},
    {"ListPictureAlignmentConstants",
     "lvwTopLeft 0 lvwTopRight 1 lvwBottomLeft 2 lvwBottomRight 3 "
     "lvwCenter 4 lvwTile 5"},
    {"ListLabelEditConstants", "lvwAutomatic 0 lvwManual 1"},
    {"ListSortOrderConstants", "lvwAscending 0 lvwDescending 1"},
    {"ListViewConstants", "lvwIcon 0 lvwSmallIcon 1 lvwList 2 lvwReport 3"},
    {"ListColumnAlignmentConstants",
     "lvwColumnLeft 0 lvwColumnRight 1 lvwColumnCenter 2"},
    {"ListFindItemWhereConstants", "lvwText 0 lvwSubItem 1 lvwTag 2"},
    {"ListFindItemHowConstants", "lvwWhole 0 lvwPartial 1"},
    {"ImageDrawConstants",
     "imlNormal 0 imlTransparent 1 imlSelected 2 imlFocus 3"},
    {"TickStyleConstants",
     "sldBottomRight 0 sldTopLeft 1 sldBoth 2 sldNoTicks 3"},
    {"TextPositionConstants", "sldAboveLeft 0 sldBelowRight 1"},
    {"ImageComboStyleConstants",
     "ImgCboDropdownCombo 0 ImgCboSimpleCombo 1 ImgCboDropdownList 2"},
    {"BackStyleConstants", "cc2BackstyleTransparent 0 cc2BackstyleOpaque 1"},
    {"DayConstants",
     "mvwSunday 1 mvwMonday 2 mvwTuesday 3 mvwWednesday 4 mvwThursday 5 "
     "mvwFriday 6 mvwSaturday 7"},
    {"MonthConstants",
     "mvwJanuary 1 mvwFebruary 2 mvwMarch 3 mvwApril 4 mvwMay 5 "
     "mvwJune 6 mvwJuly 7 mvwAugust 8 mvwSeptember 9 mvwOctober 10 "
     "mvwNovember 11 mvwDecember 12"},
    {"MonthViewHitTestAreas",
     "mvwCalendarBack 0 mvwCalendarDate 1 mvwCalendarDateNext 2 "
     "mvwCalendarDatePrev 3 mvwCalendarDay 4 mvwCalendarWeekNum 5 "
     "mvwNoWhere 6 mvwTitleBack 7 mvwTitleBtnNext 8 mvwTitleBtnPrev 9 "
     "mvwTitleMonth 10 mvwTitleYear 11 mvwTodayLink 12"},
    {"FormatConstants", "dtpLongDate 0 dtpShortDate 1 dtpTime 2 dtpCustom 3"},
    {"FlatScrollBarAppearanceConstants", "fsb3D 0 fsbFlat 1 fsbTrack3D 2"},
    {"ArrowsConstants", "cc2Both 0 cc2LeftUp 1 cc2RightDown 2"},
    {"PrinterConstants",
     "cdlPDAllPages 0 cdlPDCollate 16 cdlPDDisablePrintToFile 524288 "
     "cdlPDHidePrintToFile 1048576 cdlPDNoPageNums 8 cdlPDNoSelection 4 "
     "cdlPDNoWarning 128 cdlPDPageNums 2 cdlPDPrintSetup 64 "
     "cdlPDPrintToFile 32 cdlPDReturnDC 256 cdlPDReturnDefault 1024 "
     "cdlPDReturnIC 512 cdlPDSelection 1 cdlPDHelpButton 2048 "
     "cdlPDUseDevModeCopies 262144"},
    {"FileOpenConstants",
     "cdlOFNReadOnly 1 cdlOFNOverwritePrompt 2 cdlOFNHideReadOnly 4 "
     "cdlOFNNoChangeDir 8 cdlOFNHelpButton 16 cdlOFNNoValidate 256 "
     "cdlOFNAllowMultiselect 512 cdlOFNExtensionDifferent 1024 "
     "cdlOFNPathMustExist 2048 cdlOFNFileMustExist 4096 "
     "cdlOFNCreatePrompt 8192 cdlOFNShareAware 16384 "
     "cdlOFNNoReadOnlyReturn 32768 cdlOFNNoLongNames 262144 "
     "cdlOFNExplorer 524288 cdlOFNNoDereferenceLinks 1048576 "
     "cdlOFNLongNames 2097152"},
    {"FontsConstants",
     "cdlCFScreenFonts 1 cdlCFPrinterFonts 2 cdlCFBoth 3 "
     "cdlCFHelpButton 4 cdlCFEffects 256 cdlCFApply 512 "
     "cdlCFANSIOnly 1024 cdlCFNoVectorFonts 2048 "
     "cdlCFNoSimulations 4096 cdlCFLimitSize 8192 "
     "cdlCFFixedPitchOnly 16384 cdlCFWYSIWYG 32768 "
     "cdlCFForceFontExist 65536 cdlCFScalableOnly 131072 "
     "cdlCFTTOnly 262144 cdlCFNoFaceSel 524288 cdlCFNoStyleSel 1048576 "
     "cdlCFNoSizeSel 2097152"},
    {"HelpConstants",
     "cdlHelpContext 1 cdlHelpQuit 2 cdlHelpIndex 3 cdlHelpContents 3 "
     "cdlHelpHelpOnHelp 4 cdlHelpSetIndex 5 cdlHelpSetContents 5 "
     "cdlHelpContextPopup 8 cdlHelpForceFile 9 cdlHelpKey 257 "
     "cdlHelpCommandHelp 258 cdlHelpPartialKey 261"},
    {"PrinterOrientationConstants", "cdlPortrait 1 cdlLandscape 2"},
    {"ProtocolConstants", "sckTCPProtocol 0 sckUDPProtocol 1"},
    {"StateConstants",
     "sckClosed 0 sckOpen 1 sckListening 2 sckConnectionPending 3 "
     "sckResolvingHost 4 sckHostResolved 5 sckConnecting 6 "
     "sckConnected 7 sckClosing 8 sckError 9"},
};

using Constants = std::unordered_map<std::string, std::int32_t>;

[[nodiscard]] std::string lower(const std::string_view text) {
    std::string result(text);
    for (char& letter : result) {
        if (letter >= 'A' && letter <= 'Z') {
            letter = static_cast<char>(letter - 'A' + 'a');
        }
    }
    return result;
}

struct Tables {
    Constants constants;                                 // by name
    std::unordered_map<std::string, Constants> members;  // by enumeration

    Tables() {
        for (const auto& [name, text] : kEnumerations) {
            Constants& own = members[lower(name)];
            std::string_view rest = text;
            while (!rest.empty()) {
                const auto space = rest.find(' ');
                const std::string constant = lower(rest.substr(0, space));
                rest.remove_prefix(space + 1U);
                std::int32_t value = 0;
                const auto end = std::from_chars(
                    rest.data(), rest.data() + rest.size(), value);
                rest.remove_prefix(
                    static_cast<std::size_t>(end.ptr - rest.data()));
                if (!rest.empty()) {
                    rest.remove_prefix(1U);
                }
                own.emplace(constant, value);
                constants.emplace(constant, value);
            }
        }
    }
};

[[nodiscard]] const Tables& tables() {
    static const Tables all;
    return all;
}

[[nodiscard]] std::optional<std::int32_t> find_in(const Constants& constants,
                                                  const std::string_view name) {
    const auto found = constants.find(std::string(name));
    return found == constants.end() ? std::nullopt
                                    : std::optional(found->second);
}

}  // namespace

std::optional<std::int32_t> library_constant(const std::string_view name) {
    return find_in(tables().constants, name);
}

bool is_library_enumeration(const std::string_view name) {
    return tables().members.contains(std::string(name));
}

std::optional<std::int32_t> enumeration_constant(
    const std::string_view enumeration, const std::string_view name) {
    const auto& members = tables().members;
    const auto found = members.find(std::string(enumeration));
    return found == members.end() ? std::nullopt : find_in(found->second, name);
}

bool is_constants_library(const std::string_view name) noexcept {
    return name == "vba" || name == "vbrun" || name == "stdole" ||
           name == "mscomctllib" || name == "mscomctl2" || name == "mscomdlg" ||
           name == "mswinsocklib";
}

}  // namespace wfc::detail
