// C:\EEX\Empire Earth\User Interface Thread\EEUICUnitIconBar.cpp (file name inferred: no __FILE__; RTTI class
// EEUICUnitIconBar). The main game form's selected-units icon bar: 0x259f7f..0x25b2ce (ctor, ??_G, dtor, the members,
// the message ctors after their first users, vector<EEButtonObject*>::push_back last; EEUICSelectUnits ends at
// 0x259f7f, EEUICWonNet* follows). Unit flags: the exe module set.
#include <windows.h>
#include <mbstring.h>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/FSFileSpec.h"
#include "lle/FSArchive.h"
#include "lle/TMPoll.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIButton.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "lle/UResourceFile.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UIScrollBar.h"
#include "lle/UITextLabel.h"
#include "lle/UIEditBox.h"
#include "ee/EmpireEarth.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEGameSound.h"
#include "ee/EEButtonObject.h"
#include "ee/EEUnitVectorItem.h"
#include "lle/GELine.h"
#include "lle/UIControlsTable.h"
#include "ee/EEUICUnitIconBar.h"
#include "lle/UIAnchor.h"
#include "ee/EEUIAnchorRules.h"   // DEVIATION: the control group buttons' ids
#include "ee/EEModEvents.h"   // DEVIATION: the mods' cards (Update)
#include "ee/EEUIFMGStatusButton.h"   // DEVIATION: the cards' numbers' font and colour (Update, CopyData)

unsigned long sIconBarUpSound;                  // 0x56458c (sound 0x208)
unsigned long sIconBarDownSound;                // 0x564590 (sound 0x207)

// FUNCTION: EXE 0x659f7f
// Creates the selected-units icon bar with its icon frame bitmap and click sounds
EEUICUnitIconBar::EEUICUnitIconBar(UIControlsTable& inTable, const GERectangle& inRectangle, UIForm* inForm)
    : UIControl(kControlTypeCustom, inTable.GetID(), inRectangle, inForm, inTable.GetFormIndex(), 0), mIcon(new GEBitmap)
{
    this->mButtons.clear();
    this->mCopiedButtons.clear();
    this->mHealth.clear();
    this->mCopiedHealth.clear();
    this->mLayoutWidth = this->GetRectangle().GetWidth();   // DEVIATION: ours (SetIconRectangle)
    this->SetIconRectangle();   // DEVIATION: the icon's arithmetic moved there, for SetRectangle (live window resize)
    this->mBackground = inTable.CreateNormalBitmap(inForm->GetManager(), this->mIconRectangle);
    this->mBackgroundTextureRectangle = inTable.GetNormalTextureRect();   // DEVIATION: kept for SetRectangle
    EESoundObject* theSound = EESoundObject::Get(kSoundButton1);
    if (theSound) {
        theSound->LoadMedia();
        sIconBarDownSound = theSound->GetSampleID();
    }
    theSound = EESoundObject::Get(kSoundButton2);
    if (theSound) {
        theSound->LoadMedia();
        sIconBarUpSound = theSound->GetSampleID();
    }
    this->mShowCargo = false;
    this->mSelecting = false;
    this->mSpacing = 0.0f;
    this->mCopiedSpacing = 0.0f;
    this->mIsFolded = false;   // DEVIATION: ours (the cards)
}

// DEVIATION: not in the original (live window resize). Sizes one icon for the bar's rectangle: the constructor's
// arithmetic, moved here so that SetRectangle sizes it the same way
void EEUICUnitIconBar::SetIconRectangle()
{
    this->mIconRectangle.SetLeft(0.0f);
    // DEVIATION: the width the layout gave the bar (was the rectangle's, which ExtendToGroupButtons makes wider)
    this->mIconRectangle.SetRight((this->mLayoutWidth - 25.0f + 1.0f) * 0.04f);
    this->mIconRectangle.SetTop(0.0f);
    this->mIconRectangle.SetBottom(this->GetRectangle().GetHeight());
}

// DEVIATION: not in the original (live window resize). Gives the bar a new rectangle, sizes one icon for it as the
// constructor does and stretches the icons' frame over the icon again (as UIControlsTable::CreateBitmap stretched
// it). The original keeps the icon's size and the frame of the rectangle the bar was made with. The icons' spacing
// follows at the next Update
void EEUICUnitIconBar::SetRectangle(const GERectangle& inRectangle)
{
    UIControl::SetRectangle(inRectangle);
    this->mLayoutWidth = inRectangle.GetWidth();
    this->SetIconRectangle();
    this->mBackground->ComputeStretchedCoordsAndScale(this->mIconRectangle, this->mIconRectangle,
                                                this->mBackgroundTextureRectangle, this->GetScreenIndex());
}

// DEVIATION: not in the original (DEVIATIONS.md, "The icon bar shows every selected unit"). The layout gives the bar
// the width of 25 icons, and the bottom strip is empty from there to the control group buttons
// (kMainGameGroupButtonFirstID to kMainGameGroupButtonLastID, ee/EEUIAnchorRules.h), which a wide window holds at
// its right edge. The bar's rectangle is made to end a quarter of an icon before the leftmost of them, so the icons
// are drawn and clicked across the whole strip; the icon keeps the size the layout's width gives it. A strip narrower
// than the layout's bar (the buttons not found, or left of its end) leaves the bar as the layout made it
void EEUICUnitIconBar::ExtendToGroupButtons()
{
    float theRight = this->GetRectangle().GetLeft() + this->mLayoutWidth;
    float theButtonsLeft = 0.0f;
    bool theFound = false;
    for (unsigned long theID = kMainGameGroupButtonFirstID; theID <= kMainGameGroupButtonLastID; theID++) {
        UIControl* theButton = this->mForm->GetControlById(theID);
        if (theButton != NULL && (!theFound || theButton->GetRectangle().GetLeft() < theButtonsLeft)) {
            theButtonsLeft = theButton->GetRectangle().GetLeft();
            theFound = true;
        }
    }
    const float theGap = this->mIconRectangle.GetWidth() * 0.25f;
    if (theFound && theButtonsLeft - theGap > theRight)
        theRight = (float)UMFloor(theButtonsLeft - theGap);
    if (theRight != this->GetRectangle().GetRight()) {
        GERectangle theRectangle = this->GetRectangle();
        theRectangle.SetRight(theRight);
        UIControl::SetRectangle(theRectangle);
    }
}

// DEVIATION: not in the original (DEVIATIONS.md, "The icon bar's cards"). The icons' spacing for inCount icons:
// Update's lines (DEVIATIONS.md, "The icon bar shows every selected unit"), moved here so that the cards are spaced as
// the icons are
void EEUICUnitIconBar::SetSpacing(unsigned long inCount)
{
    this->mSpacing = 1.0f;
    if (inCount > 1) {
        float theStep = (this->GetRectangle().GetWidth() - this->mIconRectangle.GetWidth()) / (inCount - 1.0f);
        this->mSpacing = max(0.0f, min(1.0f, (theStep - 1.0f) / this->mIconRectangle.GetWidth()));
    }
}

// DEVIATION: not in the original (DEVIATIONS.md, "The icon bar's cards"). Asks each unit entering the selection which
// card it shares (selection_card; a unit's answer is kept while it stays selected, the others' dropped) and puts the
// units whose same handler gave the same card on the card of the first of them, which shows that unit's picture and
// the plain average of the units' health. When some card holds two units or more, the icons become the cards
// (mIsFolded) and outFirsts gets each card's first unit; else the icons stay the units' own
void EEUICUnitIconBar::FoldCards(EESelectedGroup* inGroup, std::vector<EEComplexUnit*>& outFirsts)
{
    std::map<long, EEUICCardKey> theKeys;
    std::map<EEUICCardKey, unsigned long> theShared;    // a card by its key
    std::vector<std::vector<long> > theCards;
    std::vector<float> theHealth;                       // the card's units' health, added up
    for (unsigned long i = 0; i < inGroup->GetNumUnits(); i++) {
        EEComplexUnit* theUnit = inGroup->GetUnit(i);
        long theID = theUnit->GetUnitID();
        EEUICCardKey theKey;
        std::map<long, EEUICCardKey>::iterator theKept = this->mCardKeys.find(theID);
        if (theKept != this->mCardKeys.end())
            theKey = theKept->second;
        else {
            EEUnitClass* theClass = theUnit->GetUnitClass();
            theKey.mKey = EEModAskSelectionCard(theUnit, (long)theClass->mUnitType, (long)theClass->mFamily,
                                                (long)theClass->GetCategory(), theKey.mHandlerPlace);
        }
        theKeys[theID] = theKey;
        unsigned long theCard = theCards.size();
        if (theKey.mKey >= 0) {
            std::map<EEUICCardKey, unsigned long>::iterator theFound = theShared.find(theKey);
            if (theFound != theShared.end())
                theCard = theFound->second;
            else
                theShared[theKey] = theCard;
        }
        if (theCard == theCards.size()) {
            theCards.push_back(std::vector<long>());
            theHealth.push_back(0.0f);
            outFirsts.push_back(theUnit);
        }
        theCards[theCard].push_back(theID);
        theHealth[theCard] += (float)theUnit->GetHitPoints() / (float)theUnit->mStats->mMaxHitPoints;
    }
    this->mCardKeys.swap(theKeys);
    if (theCards.size() == inGroup->GetNumUnits()) {
        outFirsts.clear();
        return;
    }
    this->mButtons.clear();
    this->mHealth.clear();
    for (unsigned long i = 0; i < theCards.size(); i++) {
        this->mButtons.push_back(outFirsts[i]->mStats->mButton);
        this->mHealth.push_back(theHealth[i] / theCards[i].size());
    }
    this->mCardUnits.swap(theCards);
    this->mIsFolded = true;
}

// DEVIATION: not in the original (DEVIATIONS.md, "The icon bar's cards"). The selected unit of an id, NULL for none
EEComplexUnit* EEUICUnitIconBar::GetSelectedUnit(long inID)
{
    EESelectedGroup* theGroup = gWorld.GetCurrentPlayer()->mSelectedGroup;
    for (unsigned long i = 0; i < theGroup->GetNumUnits(); i++) {
        if ((long)theGroup->GetUnit(i)->GetUnitID() == inID)
            return theGroup->GetUnit(i);
    }
    return NULL;
}

// DEVIATION: not in the original (DEVIATIONS.md, "The icon bar's cards"). Adds the ids of a card's units that are
// still selected
void EEUICUnitIconBar::GetCardIDs(unsigned long inCard, std::vector<long>& outIDs)
{
    for (unsigned long i = 0; i < this->mCardUnits[inCard].size(); i++) {
        if (this->GetSelectedUnit(this->mCardUnits[inCard][i]) != NULL)
            outIDs.push_back(this->mCardUnits[inCard][i]);
    }
}

// SYNTHETIC: EXE 0x65a178
// (the scalar deleting destructor, emitted with the vtable; slot EEUICUnitIconBar+0x0)

// FUNCTION: EXE 0x65a194
// Destroys the icon bar, unloading its sounds and releasing its bitmaps and buttons
EEUICUnitIconBar::~EEUICUnitIconBar()
{
    EESoundObject* theSound = EESoundObject::Get(kSoundButton1);
    if (theSound)
        theSound->UnloadMedia();
    theSound = EESoundObject::Get(kSoundButton2);
    if (theSound)
        theSound->UnloadMedia();
    this->mIcon->Dereference();
    this->mBackground->Dereference();
    for (std::vector<EEButtonObject*>::iterator theIterator = this->mCopiedButtons.begin();
         theIterator != this->mCopiedButtons.end(); theIterator++)
        (*theIterator)->Release();
    for (unsigned long i = 0; i < this->mNumberTexts.size(); i++)   // DEVIATION: ours (the cards' numbers)
        delete this->mNumberTexts[i];
}

// FUNCTION: EXE 0x65a258
// Snapshots the icons, health values, multi-select marks and spacing for drawing
long EEUICUnitIconBar::CopyData()
{
    std::vector<EEButtonObject*>::iterator theIterator;
    for (theIterator = this->mCopiedButtons.begin(); theIterator != this->mCopiedButtons.end(); theIterator++)
        (*theIterator)->Release();
    this->mCopiedButtons.clear();
    this->mCopiedHealth.clear();
    this->mCopiedSelectIcons.clear();
    for (theIterator = this->mButtons.begin(); theIterator != this->mButtons.end(); theIterator++) {
        this->mCopiedButtons.push_back(*theIterator);
        (*theIterator)->Acquire();
    }
    for (std::vector<float>::iterator theHealth = this->mHealth.begin(); theHealth != this->mHealth.end(); theHealth++)
        this->mCopiedHealth.push_back(*theHealth);
    for (std::vector<long>::iterator theIcon = this->mSelectIcons.begin(); theIcon != this->mSelectIcons.end(); theIcon++)
        this->mCopiedSelectIcons.push_back(*theIcon);
    this->mCopiedSpacing = this->mSpacing;
    this->mCopiedIconRectangle = this->mIconRectangle;
    // DEVIATION: the cards' numbers (DEVIATIONS.md, "The icon bar's cards"), each in a text of its own (Update made
    // them), in the first production button's queue count's font and colour, copied each time: the bar's record has
    // no font, and the count's follows the window size (EEUIFMGStatusButton::ChangeFont)
    this->mCopiedNumbers = this->mNumbers;
    EEUIFMGStatusButton* theButton = static_cast<EEUIFMGStatusButton*>(this->GetForm()->GetControl(0x6e));
    for (unsigned long i = 0; i < this->mCopiedNumbers.size(); i++) {
        if (this->mCopiedNumbers[i] < 0)
            continue;
        UWideString theString;
        sprintf(theString, "%ld", this->mCopiedNumbers[i]);
        *this->mNumberTexts[i] = *theButton->mBuildQueue;
        this->mNumberTexts[i]->SetText(theString);
    }
    return UIControl::CopyData();
}

// FUNCTION: EXE 0x65a32f
// Draws the unit icons, each with a health bar (green over red) and a red outline when marked
// DEVIATION: every icon (was the first 35)
// NEAR: inline budget (the original calls _Ptrit::operator+ and vector<long>::begin/end out of line and expands GEBitmap::SetLocation) and the frame layout of the seven locals
long EEUICUnitIconBar::DrawPolygons()
{
    GERectangle theIconRectangle;
    GERectangle theRedBar;
    GERectangle theGreenBar;
    GERectangle theBlackBar;
    GE2DPoint theLocation;
    GERhombus theRhombus;
    GELine theLine;
    long theResult = UIControl::DrawPolygons();
    float theOffset = this->GetCopiedDrawRectangle().GetHeight() * 0.1f;
    float theStep = this->mCopiedIconRectangle.GetWidth() * this->mCopiedSpacing;
    theLocation.SetX(this->GetCopiedDrawRectangle().GetLeft());
    theLocation.SetY(this->GetCopiedDrawRectangle().GetTop());
    GE2DPoint theIconLocation(theLocation.GetX(),
                              this->GetCopiedDrawRectangle().GetHeight() * 0.18f + theLocation.GetY() + theOffset);
    theIconRectangle.SetLeft(0.0f);
    theIconRectangle.SetTop(theIconLocation.GetY());
    theIconRectangle.SetRight(this->mCopiedIconRectangle.GetWidth());
    theIconRectangle.SetBottom(this->mCopiedIconRectangle.GetHeight() + theIconRectangle.GetTop() -
                               (this->GetCopiedDrawRectangle().GetHeight() * 0.18f + theOffset));
    theBlackBar.SetLeft(theLocation.GetX());
    theBlackBar.SetTop(theLocation.GetY());
    theBlackBar.SetRight(this->mCopiedIconRectangle.GetWidth() + theBlackBar.GetLeft());
    theBlackBar.SetBottom(this->GetCopiedDrawRectangle().GetHeight() * 0.18f + theBlackBar.GetTop() + theOffset);
    theRedBar.SetTop(this->GetCopiedDrawRectangle().GetHeight() * 0.09f + theLocation.GetY());
    theRedBar.SetBottom(theRedBar.GetTop() + theOffset);
    theGreenBar.SetTop(this->GetCopiedDrawRectangle().GetHeight() * 0.09f + theLocation.GetY());
    theGreenBar.SetBottom(theGreenBar.GetTop() + theOffset);
    // DEVIATION: the pieces are drawn kind by kind, the icons, then the bars, then the frames, each kind in the
    // icons' order, and together where they follow one another with one texture (Begin2DBatch): a selection of a
    // hundred was five hundred draws, and the scaled interface draws the bar at every frame. What is seen is the
    // original's: an icon and its bars are covered by the next icon's as before, the bars lie above the icons'
    // pictures and meet nothing of them, and a frame, which the next icon and bars covered from where they begin, is
    // cut there instead (it would lie over them, drawn after them). While shift collects a selection the icons'
    // red lines are drawn too, and the pieces go icon by icon as in the original
    const GE2DPoint theFirstLocation = theLocation;
    const GE2DPoint theFirstIconLocation = theIconLocation;
    unsigned long theCount = this->mCopiedButtons.size();
    bool theInOrder = !this->mCopiedSelectIcons.empty();
    GETextureCoordinate theFrameUV[4];
    GETextureCoordinate theCutUV[4];
    float theFrameXScale = this->mBackground->GetXScale();
    float theFrameYScale = this->mBackground->GetYScale();
    float theCut = 1.0f;                            // the part of a frame's width that the next icon leaves
    if (!theInOrder && this->mBackground->GetWidth() > 0.0f)
        theCut = (theStep + 1.0f) / this->mBackground->GetWidth();
    for (unsigned long k = 0; k < 4; k++) {
        this->mBackground->GetVertexArray()->GetTextureCoordinate(theFrameUV[k], k);
        theCutUV[k] = theFrameUV[k];
    }
    // the vertices: top left, top right, bottom left, bottom right (GEBitmap::SetTextureCoordinates)
    theCutUV[1].SetU(theFrameUV[0].GetU() + (theFrameUV[1].GetU() - theFrameUV[0].GetU()) * theCut);
    theCutUV[3].SetU(theFrameUV[2].GetU() + (theFrameUV[3].GetU() - theFrameUV[2].GetU()) * theCut);
    this->GetRasterizer()->Begin2DBatch(this->GetScreenIndex());
    for (unsigned long thePass = 0; thePass < (theInOrder ? 1ul : 3ul); thePass++) {
        theLocation = theFirstLocation;
        theIconLocation = theFirstIconLocation;
        if (thePass == 2 && theCut < 1.0f && theCount > 1) {
            this->mBackground->SetTextureCoordinates(theCutUV[0], theCutUV[1], theCutUV[2], theCutUV[3]);
            this->mBackground->SetXYScale(theFrameXScale * theCut, theFrameYScale);
        }
        for (unsigned long i = 0; i < theCount; i++) {
            if (thePass == 0) {
                this->mIcon->SetTexture(this->mCopiedButtons[i]->GetTexture(), this->GetScreenIndex());
                this->mCopiedButtons[i]->SetFaceBitmap(this->mIcon, theIconRectangle, gScreenIndex);
                this->mIcon->SetLocation(theIconLocation);
                this->GetRasterizer()->Draw(this->mIcon, this->GetScreenIndex());
            }
            if (theInOrder || thePass == 1) {
                theBlackBar.SetLeft(theLocation.GetX());
                theBlackBar.SetRight(this->mCopiedIconRectangle.GetWidth() + theBlackBar.GetLeft());
                float theLeft = this->mCopiedIconRectangle.GetWidth() * 0.1f + theLocation.GetX();
                theGreenBar.SetLeft(theLeft);
                theGreenBar.SetRight(this->mCopiedIconRectangle.GetWidth() * 0.8f * this->mCopiedHealth[i] + theLeft);
                theRedBar.SetLeft(theGreenBar.GetRight());
                theRedBar.SetRight(this->mCopiedIconRectangle.GetWidth() * 0.9f + theLocation.GetX());
                theRhombus.SetColor(GEColor(0.0f, 0.0f, 0.0f));
                theRhombus.SetRectangle(theBlackBar);
                this->GetRasterizer()->Draw(&theRhombus, this->GetScreenIndex());
                theRhombus.SetColor(GEColor(1.0f, 0.0f, 0.0f));
                theRhombus.SetRectangle(theRedBar);
                this->GetRasterizer()->Draw(&theRhombus, this->GetScreenIndex());
                theRhombus.SetColor(GEColor(0.0f, 1.0f, 0.0f));
                theRhombus.SetRectangle(theGreenBar);
                this->GetRasterizer()->Draw(&theRhombus, this->GetScreenIndex());
            }
            if (theInOrder || thePass == 2) {
                if (thePass == 2 && i + 1 == theCount) {    // the last icon's frame is whole
                    this->mBackground->SetTextureCoordinates(theFrameUV[0], theFrameUV[1], theFrameUV[2], theFrameUV[3]);
                    this->mBackground->SetXYScale(theFrameXScale, theFrameYScale);
                }
                this->mBackground->SetLocation(theLocation);
                theResult = this->GetRasterizer()->Draw(this->mBackground, this->GetScreenIndex());
            }
            if (theInOrder &&
                std::find(this->mCopiedSelectIcons.begin(), this->mCopiedSelectIcons.end(), i) != this->mCopiedSelectIcons.end()) {
                theLine.SetStartPoint(theLocation);
                theLine.SetEndPoint(GE2DPoint(this->mCopiedIconRectangle.GetWidth() + theLocation.GetX(), theLocation.GetY()));
                theLine.SetColor(GEColor(1.0f, 0.0f, 0.0f));
                gRasterizer->Draw(&theLine, 1, this->GetScreenIndex());
                theLine.SetEndPoint(GE2DPoint(theLocation.GetX(), this->mCopiedIconRectangle.GetHeight() + theLocation.GetY()));
                gRasterizer->Draw(&theLine, 1, this->GetScreenIndex());
                theLine.SetStartPoint(GE2DPoint(this->mCopiedIconRectangle.GetWidth() + theLocation.GetX(),
                                                this->mCopiedIconRectangle.GetHeight() + theLocation.GetY()));
                gRasterizer->Draw(&theLine, 1, this->GetScreenIndex());
                theLine.SetEndPoint(GE2DPoint(this->mCopiedIconRectangle.GetWidth() + theLocation.GetX(), theLocation.GetY()));
                theResult = gRasterizer->Draw(&theLine, 1, this->GetScreenIndex());
            }
            theLocation.SetXY(theLocation.GetX() + theStep + 1.0f, theLocation.GetY());
            theIconLocation = GE2DPoint(theLocation.GetX(),
                                        this->GetCopiedDrawRectangle().GetHeight() * 0.18f + theLocation.GetY() + theOffset);
        }
    }
    this->GetRasterizer()->End2DBatch(this->GetScreenIndex());
    return theResult;
}

// DEVIATION: not in the original (DEVIATIONS.md, "The icon bar's cards"). Draws each card's number, when it has one,
// at the card's top left as a command button draws its queue count (EEUIFMGStatusButton::DrawTextA), clipped to the
// part of the card the next one leaves
long EEUICUnitIconBar::DrawTextA()
{
    float theStep = this->mCopiedIconRectangle.GetWidth() * this->mCopiedSpacing + 1.0f;
    GERectangle theCard = this->GetCopiedDrawRectangle();
    theCard.SetBottom(theCard.GetTop() + this->mCopiedIconRectangle.GetHeight());
    for (unsigned long i = 0; i < this->mCopiedNumbers.size(); i++) {
        if (this->mCopiedNumbers[i] < 0)
            continue;
        float theLeft = this->GetCopiedDrawRectangle().GetLeft() + theStep * i;
        theCard.SetLeft(theLeft);
        if (i + 1 < this->mCopiedNumbers.size())
            theCard.SetRight(theLeft + min(theStep, this->mCopiedIconRectangle.GetWidth()));
        else
            theCard.SetRight(theLeft + this->mCopiedIconRectangle.GetWidth());
        this->mNumberTexts[i]->SetLocation(theLeft + 3.0f, theCard.GetTop() + 1.0f);
        this->GetForm()->DrawClippedText(theCard, this->mNumberTexts[i], this);
    }
    return UIControl::DrawTextA();
}

// FUNCTION: EXE 0x65a954
// Returns the unit of an icon: a cargo unit of the selected transport, or a selected unit; NULL for kNoIcon
EEComplexUnit* EEUICUnitIconBar::GetUnit(unsigned long inIndex)
{
    EEComplexUnit* theResult = NULL;
    EEPlayer* thePlayer = gWorld.GetCurrentPlayer();
    EESelectedGroup* theGroup = thePlayer->mSelectedGroup;
    // DEVIATION: a card of the mods' (DEVIATIONS.md, "The icon bar's cards"): its first unit still selected
    if (this->mIsFolded) {
        std::vector<long> theIDs;
        if (inIndex < this->mCardUnits.size())
            this->GetCardIDs(inIndex, theIDs);
        return theIDs.empty() ? NULL : this->GetSelectedUnit(theIDs[0]);
    }
    if (inIndex != (unsigned long)kNoIcon && theGroup && theGroup->GetNumUnits() > 0) {
        EEComplexUnit* theFirst = theGroup->GetUnit(0);
        if (this->mShowCargo && inIndex < theFirst->GetNumCargoUnits())
            theResult = theFirst->GetCargo(inIndex);
        else if (inIndex < theGroup->GetNumUnits())
            theResult = thePlayer->mSelectedGroup->GetUnit(inIndex);
    }
    return theResult;
}

// FUNCTION: EXE 0x65a9e2
// Returns the index of the icon under the mouse, or kNoIcon when the bar is empty
// the mouse offset from the bar, x over the icon pitch
long EEUICUnitIconBar::GetIconIndex()
{
    long theResult = kNoIcon;
    if (this->mButtons.size() > 0) {
        GE2DPoint theOffset = this->GetMouseLocation();
        theOffset.SetX(theOffset.GetX() - this->GetRectangle().GetLeft());
        theOffset.SetY(this->GetMouseLocation().GetY() - this->GetRectangle().GetTop());
        float theStep = this->mIconRectangle.GetWidth() * this->mSpacing + 1.0f;
        theResult = theOffset.GetX() / theStep;
        // DEVIATION: the last icon lies whole on top of the squeezed ones; the pitch alone gave the icons after it,
        // which there are none of, for all of it but its first strip
        long theLast = (long)this->mButtons.size() - 1;
        if (theResult > theLast && theOffset.GetX() < theStep * theLast + this->mIconRectangle.GetWidth())
            theResult = theLast;
    }
    return theResult;
}

// FUNCTION: EXE 0x65aa43
// Collects the ids of the listed units of a type
void EEUICUnitIconBar::GetUnitIDs(unsigned long inType, std::vector<long>& outIDs)
{
    // DEVIATION: on the mods' cards (DEVIATIONS.md, "The icon bar's cards") each unit of every card is tested, not
    // each card's first: a mod may put units of several types on one card
    if (this->mIsFolded) {
        for (unsigned long i = 0; i < this->mCardUnits.size(); i++) {
            for (unsigned long k = 0; k < this->mCardUnits[i].size(); k++) {
                EEComplexUnit* theUnit = this->GetSelectedUnit(this->mCardUnits[i][k]);
                if (theUnit && theUnit->GetUnitClass()->mUnitType == inType)
                    outIDs.push_back(theUnit->GetUnitID());
            }
        }
        return;
    }
    for (unsigned long i = 0; i < this->mButtons.size(); i++) {
        EEComplexUnit* theUnit = this->GetUnit(i);
        if (theUnit && theUnit->GetUnitClass()->mUnitType == inType)
            outIDs.push_back(theUnit->GetUnitID());
    }
}

// DEVIATION: not in the original (DEVIATIONS.md, "The icon bar's large selections"). Selects the listed units, with the
// messages a box's selection makes (EEALasso::Virtual4): 63 units in each. The original's EEMSelectTheseUnits reads
// every listed unit unchecked: one that died between the click and the message's tick stopped every original client in
// the game. It is kept for units of another player, which a box's message cannot name, and for an empty list
static void SendTheseUnits(std::vector<long>& inIDs)
{
    unsigned long thePlayerID = gWorld.GetCurrentPlayer()->mPlayerID;
    bool theBox = !inIDs.empty();
    for (unsigned long i = 0; i < inIDs.size(); i++) {
        if (((unsigned long)inIDs[i] >> 24 & 0xff) != thePlayerID)
            theBox = false;
    }
    if (!theBox) {
        gCommunications->ProcessLocalUserInput(new EEMSelectTheseUnits(inIDs), kSlotNone);
        return;
    }
    std::vector<unsigned long> theIDs(inIDs.begin(), inIDs.end());
    EEMSelectUnits* theNext = new EEMSelectUnits(theIDs, thePlayerID, kMessageSelectUnits);
    theNext->mContinuesSelection = false;
    bool theSent = true;
    while (theNext != NULL) {
        EEMSelectUnits* theMessage = theNext;
        theNext = theSent ? theMessage->CreateContinuation() : NULL;   // before it is sent: sending releases it
        if (theSent)
            theSent = gCommunications->ProcessLocalUserInput(theMessage, kSlotNone) == kErrorOK;
        else
            theMessage->Dereference();
    }
}

// FUNCTION: EXE 0x65aa9b
// On a click on an icon: selects that unit (Ctrl: all of its type, Shift: marks it for a multi-select), or
// unloads a cargo unit, or scrambles an idle aircraft from an airbase
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x6443eb)
// NEAR: inline budget (the original expands EEMSelectUnit/EEMImmediateCargoUnload with EEMessage's ctor refused; ours refuses EEMSelectUnit) and a 4-byte smaller frame
long EEUICUnitIconBar::MouseLButtonUp()
{
    std::vector<long> theIDs;
    EEPlayer* thePlayer = gWorld.GetCurrentPlayer();
    if (this->GetRectangle().Contains(this->GetMouseLocation())) {
        EESelectedGroup* theGroup = thePlayer->mSelectedGroup;
        long theIndex = this->GetIconIndex();
        EEComplexUnit* theUnit = this->GetUnit(theIndex);
        if (theUnit) {
            EEComplexUnit* theFirst = theGroup->GetFirstUnit();
            EEMessage* theMessage;
            if (!this->mShowCargo) {
                if (UIControl::ControlKeyPressed()) {
                    this->GetUnitIDs(theUnit->GetUnitClass()->mUnitType, theIDs);
                    gSoundManager->Play(sIconBarDownSound, 1.0f, 0.0f, 1.0f, false, NULL);
                    SendTheseUnits(theIDs);
                } else if (!this->mSelecting && !UIControl::ShiftKeyPressed()) {
                    // DEVIATION: a card of the mods' (DEVIATIONS.md, "The icon bar's cards") selects its units still
                    // selected, as the Ctrl click's message does
                    gSoundManager->Play(sIconBarDownSound, 1.0f, 0.0f, 1.0f, false, NULL);
                    if (this->mIsFolded) {
                        this->GetCardIDs(theIndex, theIDs);
                        SendTheseUnits(theIDs);
                    } else
                        gCommunications->ProcessLocalUserInput(new EEMSelectUnit(theUnit->GetUnitID()), kSlotNone);
                } else {
                    this->mSelecting = true;
                    // DEVIATION: a card of the mods' (DEVIATIONS.md, "The icon bar's cards") collects its units still
                    // selected
                    if (this->mIsFolded)
                        this->GetCardIDs(theIndex, this->mSelectIDs);
                    else
                        this->mSelectIDs.push_back(theUnit->GetUnitID());
                    this->mSelectIcons.push_back(theIndex);
                    gSoundManager->Play(sIconBarUpSound, 1.0f, 0.0f, 1.0f, false, NULL);
                    this->SetDirty(true);
                }
            } else if (theFirst != NULL && theFirst->GetUnitClass()->IsTransport()) {
                theMessage = new EEMImmediateCargoUnload(theFirst->GetUnitID(), theUnit->GetUnitID(), false);
                gSoundManager->Play(sIconBarDownSound, 1.0f, 0.0f, 1.0f, false, NULL);
                gCommunications->ProcessLocalUserInput(theMessage, kSlotNone);
            } else if (theFirst != NULL && theFirst->GetUnitClass()->IsAirBase()) {   // DEVIATION (AoC as a mod): an air base (the original named the units)
                EEUnitClass* theClass = theUnit->GetUnitClass();
                EEUnitGoal* theGoal = NULL;
                // DEVIATION (AoC as a mod): Art of Conquest's families (no unit of Empire Earth is a space fighter)
                // and its paratrooper flag (false on every class of Empire Earth)
                if (theClass->mFamily == kUnitFamilyAircraft || theClass->mFamily == kUnitFamilySpaceFighter)
                    theGoal = theFirst->GetQueuedGoal(1);
                else if (theClass->mFamily == kUnitFamilyBomber) {
                    if (!theClass->mIsParatrooperBomber)
                        theGoal = theFirst->GetQueuedGoal(2);
                } else if (theClass->mFamily == kUnitFamilyAtomicBomber)
                    theGoal = theFirst->GetQueuedGoal(3);
                if (theGoal == NULL &&
                    (theUnit->GetQueueGoals(1).size() == 0 || theUnit->mGoalQueues[1].GetFront() == NULL)) {
                    theMessage = new EEMScrambleAircraft(theUnit->GetUnitID(), theFirst->GetTileX(),
                                                         theFirst->GetTileY());
                    gSoundManager->Play(sIconBarDownSound, 1.0f, 0.0f, 1.0f, false, NULL);
                    gCommunications->ProcessLocalUserInput(theMessage, kSlotNone);
                }
            }
        }
    }
    this->ReleaseCapturedMouse();
    return 0;
}

// FUNCTION: EXE 0x65ad92
// Creates a scramble-aircraft message for a unit and a tile
// (EEMScrambleAircraft::EEMScrambleAircraft(long, long, long), inline in EEMessage.h; emitted after its first user)

// FUNCTION: EXE 0x65adcd
// Creates a select-these-units message from a list of ids
// (EEMSelectTheseUnits::EEMSelectTheseUnits(std::vector<long>&), inline in EEMessage.h; emitted after its first user)

// FUNCTION: EXE 0x65ae3b
// Captures the mouse on a right press (also the left press, ICF-folded)
long EEUICUnitIconBar::MouseRButtonDown()
{
    this->CaptureMouse();
    return 0;
}

long EEUICUnitIconBar::MouseLButtonDown()
{
    this->CaptureMouse();
    return 0;
}

// FUNCTION: EXE 0x65ae44
// On a right click on an icon, removes the unit from the selection, or unloads a cargo unit
long EEUICUnitIconBar::MouseRButtonUp()
{
    if (this->GetRectangle().Contains(this->GetMouseLocation())) {
        long theIndex = this->GetIconIndex();   // DEVIATION: kept for a card (below)
        EEComplexUnit* theUnit = this->GetUnit(theIndex);
        if (theUnit && !this->mShowCargo) {
            // DEVIATION: a card of the mods' (DEVIATIONS.md, "The icon bar's cards") leaves the selection with all its
            // units: the selection without them is selected (EEMRemoveUnitFromSelectedGroup takes one)
            if (this->mIsFolded) {
                EESelectedGroup* theGroup = gWorld.GetCurrentPlayer()->mSelectedGroup;
                const std::vector<long>& theCard = this->mCardUnits[theIndex];
                std::vector<long> theIDs;
                for (unsigned long i = 0; i < theGroup->GetNumUnits(); i++) {
                    long theID = theGroup->GetUnit(i)->GetUnitID();
                    if (std::find(theCard.begin(), theCard.end(), theID) == theCard.end())
                        theIDs.push_back(theID);
                }
                SendTheseUnits(theIDs);
            } else
                gCommunications->ProcessLocalUserInput(new EEMRemoveUnitFromSelectedGroup(theUnit->GetUnitID()),
                                                       kSlotNone);
            gSoundManager->Play(sIconBarDownSound, 1.0f, 0.0f, 1.0f, false, NULL);
        } else if (this->mShowCargo && theUnit) {
            EEComplexUnit* theTransport = gWorld.GetCurrentPlayer()->mSelectedGroup->GetFirstUnit();
            if (theTransport && theTransport->GetUnitClass()->IsTransport()) {
                gCommunications->ProcessLocalUserInput(
                    new EEMImmediateCargoUnload(theTransport->GetUnitID(), theUnit->GetUnitID(), false), kSlotNone);
                gSoundManager->Play(sIconBarDownSound, 1.0f, 0.0f, 1.0f, false, NULL);
            }
        }
    }
    this->ReleaseCapturedMouse();
    return 0;
}

// FUNCTION: EXE 0x65af3d
// Creates an immediate cargo unload message for a transport and a cargo unit
// (EEMImmediateCargoUnload::EEMImmediateCargoUnload(long, long, bool), inline in EEMessage.h; emitted after its first user)

// FUNCTION: EXE 0x65af78
// Creates a remove-from-selection message for a unit
// (EEMRemoveUnitFromSelectedGroup::EEMRemoveUnitFromSelectedGroup(long), inline in EEMessage.h; emitted after its first user)

// FUNCTION: EXE 0x65afa5
// Sends the Shift-marked units as the new selection once Shift is released
long EEUICUnitIconBar::MouseMove(const GE2DPoint& inLocation)
{
    if (!this->mSelecting)
        return 0;
    this->mSelecting = UIControl::ShiftKeyPressed();
    if (this->mSelecting)
        return 0;
    SendTheseUnits(this->mSelectIDs);
    this->mSelectIDs.clear();
    this->mSelectIcons.clear();
    return 0;
}

// FUNCTION: EXE 0x65b010
// Refills the bar from the selection (or the single selected transport's cargo): icons, health and spacing
// NEAR: the original calls mCargo.size() out of line (inline budget) and keeps the group in edi, the first unit in ebx
void EEUICUnitIconBar::Update()
{
    EESelectedGroup* theGroup = gWorld.GetCurrentPlayer()->mSelectedGroup;
    EEComplexUnit* theFirst;
    unsigned long i;
    EEComplexUnit* theUnit;
    unsigned long j;
    EEComplexUnit* theCargo;
    float theHealth;
    theFirst = theGroup->GetNumUnits() > 0 ? theGroup->GetUnit(0) : NULL;
    unsigned long theCount;
    // DEVIATION: every unit has its icon (was 35 at most; "The icon bar shows every selected unit"), in a bar as
    // wide as the strip. The icons lie side by side, a pixel apart, while they fit the bar; more of them are
    // squeezed so that the last one ends at the bar's end, down to a pixel each: more units than the bar has pixels
    // run past its end (the original's spacing left the last icon's width and 24 pixels of the bar unused and
    // counted no pixel between the icons)
    if (theGroup->GetNumUnits() == 1 && theFirst && theFirst->mCargo.size() != 0)
        theCount = theFirst->mCargo.size();
    else
        theCount = theGroup->GetNumUnits();
    this->ExtendToGroupButtons();
    this->SetSpacing(theCount);   // DEVIATION: the spacing's lines, moved there for the cards
    this->mButtons.clear();
    this->mHealth.clear();
    this->mSelectIDs.clear();
    this->mSelectIcons.clear();
    this->mShowCargo = false;
    this->mCardUnits.clear();   // DEVIATION: ours (the cards)
    this->mNumbers.clear();
    this->mIsFolded = false;
    for (i = 0; i < theGroup->GetNumUnits(); i++) {
        theUnit = theGroup->GetUnit(i);
        if (theGroup->GetNumUnits() == 1 && theUnit->GetNumCargoUnits() != 0) {
            for (j = 0; j < theUnit->GetNumCargoUnits(); j++) {
                theCargo = theUnit->mCargo[j];
                this->mButtons.push_back(theCargo->mStats->mButton);
                theHealth = (float)theCargo->GetHitPoints() / theCargo->mStats->mMaxHitPoints;
                this->mHealth.push_back(max(min(theHealth, 1.0f), 0.0f));
                this->mShowCargo = true;
            }
        } else {
            this->mButtons.push_back(theUnit->mStats->mButton);
            this->mHealth.push_back((float)theUnit->GetHitPoints() / (float)theUnit->mStats->mMaxHitPoints);
        }
    }
    // DEVIATION: the hook selection_card (ee/EEModEvents.h): the mods may put the selected units on cards
    // (DEVIATIONS.md, "The icon bar's cards")
    std::vector<EEComplexUnit*> theFirsts;
    if (gModHandlers[kModEventSelectionCard] != NULL && !this->mShowCargo)
        this->FoldCards(theGroup, theFirsts);
    else
        this->mCardKeys.clear();
    if (this->mIsFolded) {
        this->SetSpacing(this->mButtons.size());
        for (i = 0; i < this->mCardUnits.size(); i++) {
            long theUnits = (long)this->mCardUnits[i].size();
            long theNumber = theUnits >= 2 ? theUnits : -1;
            // DEVIATION: the hook selection_card_number (ee/EEModEvents.h)
            if (gModHandlers[kModEventSelectionCardNumber] != NULL)
                theNumber = EEModAskSelectionCardNumber(theFirsts[i], theUnits, theNumber);
            this->mNumbers.push_back(theNumber);
        }
        // (a text for each card's number, made on this thread in a production button's font: CopyData sets them)
        GEText* theCount = static_cast<EEUIFMGStatusButton*>(this->GetForm()->GetControl(0x6e))->mBuildQueue;
        while (this->mNumberTexts.size() < this->mNumbers.size())
            this->mNumberTexts.push_back(new GEText(theCount->GetFont()));
    }
    this->SetDirty(true);
}

// FUNCTION: EXE 0x65b2a2
// Appends a button to a vector (std::vector<EEButtonObject*>::push_back)
// (std::vector<EEButtonObject*>::push_back, a template COMDAT closing the unit)
