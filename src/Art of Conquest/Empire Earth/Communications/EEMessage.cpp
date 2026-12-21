// Art of Conquest's functions of Empire Earth/Communications/EEMessage.cpp (tools/game_switch.py): Art of Conquest's
// messages: the commands and the message kinds the expansion added or changed
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <map>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GERectangle.h"
#include "lle/NEMessage.h"
#include "lle/U2DPoint.h"
#include "lle/UIEvent.h"
#include "lle/UResourceFile.h"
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
#include "lle/FSPath.h"
#include "lle/TMPoll.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DPolygon.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/FSRestorable.h"
#include "lle/FSPersistent.h"
#include "lle/NESynchronousClient.h"
#include "lle/NESynchronousServer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEMouse.h"
#include "ee/EEMiniMap.h"
#include "ee/EECheatCodes.h"
#include "ee/EmpireEarth.h"
#include "ee/EEUserInterface.h"
#include "ee/EEMessage.h"
#include "ee/EEMessageAoC.h"
#include "ee/EECommunications.h"
#include "ee/EEClient.h"
#include "ee/EEServer.h"
#include "ee/EEAction.h"
#include "ee/EEAAddChatMessage.h"
#include "ee/EEUIEProcessTimerExpired.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEFormation.h"
#include "ee/EEPhysics.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGPatrol.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGHealUnit.h"
#include "ee/EEActiveGroup.h"
#include "ee/EEUGExplore.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EEAIArea.h"
#include "ee/EETown.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUCTransport.h"
#include "ee/EECivPowersManager.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEGameSound.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEUIManager.h"
#include "lle/USingleton.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include "ee/EEStringIDs.h"
#include "ee/EESaveLoad.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGLoadTransport.h"
#include "lle/GE3DLine.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEDoppelganger.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEModOverride.h"   // DEVIATION (Age of AI, 2026-12-10): EE_MOD_DECORATED (EEMPathTo::Execute)

// Orders farms for EEMBuildUnit::Execute: built ones first, then paid-for ones, then the nearer to the tile. Inline
// (header-declared); its COMDAT 0x4c995c lands among this unit's sort COMDATs after its first user, the sort
// in EEMBuildUnit::Execute
inline bool EETileDistanceLess::operator()(EEComplexUnit* inFirst, EEComplexUnit* inSecond) const
{
    if (inFirst->mIsBuilt) {
        if (!inSecond->mIsBuilt)
            return true;
        return this->DistanceSquared(inFirst->GetTile()) < this->DistanceSquared(EETileCoordinate(inSecond->mTileX, inSecond->mTileY));
    }
    if (inSecond->mIsBuilt)
        return false;
    if (inFirst->mIsPaidFor) {
        if (!inSecond->mIsPaidFor)
            return true;
        return this->DistanceSquared(inFirst->GetTile()) < this->DistanceSquared(inSecond->GetTile());
    }
    if (inSecond->mIsPaidFor)
        return false;
    return this->DistanceSquared(inFirst->GetTile()) < this->DistanceSquared(EETileCoordinate(inSecond->mTileX, inSecond->mTileY));
}

// FUNCTION: EXE 0x4bbabf
// Returns the Attack Unit message's wire size: 11 bytes, with the convert flag
unsigned long EEMAttackUnit::ExportSize()
{
    return 11;
}

// FUNCTION: EXE 0x4bba1f
// Writes the Attack Unit message (selection id, target, queued and convert flags) to a new network buffer
void EEMAttackUnit::ExportMessage(unsigned char** outPayloadPointer, unsigned long& outMessageSize)
{
    unsigned long theMessageSize = this->ExportSize();
    *outPayloadPointer = new unsigned char[theMessageSize];
    if (*outPayloadPointer != NULL) {
        unsigned long theLocation = this->ExportHeader(*outPayloadPointer);
        memcpy(*outPayloadPointer + theLocation, &this->mFastSelectionID, sizeof(this->mFastSelectionID));
        theLocation += sizeof(this->mFastSelectionID);
        memcpy(*outPayloadPointer + theLocation, &this->mTargetID, sizeof(this->mTargetID));
        theLocation += sizeof(this->mTargetID);
        memcpy(*outPayloadPointer + theLocation, &this->mIsQueued, sizeof(this->mIsQueued));
        theLocation += sizeof(this->mIsQueued);
        memcpy(*outPayloadPointer + theLocation, &this->mIsConvert, sizeof(this->mIsConvert));
        theLocation += sizeof(this->mIsConvert);
        ESVERIFY_AT(theLocation == theMessageSize, 2292);
        outMessageSize = theMessageSize;
    }
}

// FUNCTION: EXE 0x4bbac9
// Reads the Attack Unit message (selection id, target, queued and convert flags) from a network buffer
void EEMAttackUnit::ImportMessage(unsigned char* inPayloadPointer)
{
    ESVERIFY_AT(inPayloadPointer != NULL, 2343);
    unsigned long theLocation = this->ImportHeader(inPayloadPointer);
    memcpy(&this->mFastSelectionID, inPayloadPointer + theLocation, sizeof(this->mFastSelectionID));
    theLocation += sizeof(this->mFastSelectionID);
    memcpy(&this->mTargetID, inPayloadPointer + theLocation, sizeof(this->mTargetID));
    theLocation += sizeof(this->mTargetID);
    memcpy(&this->mIsQueued, inPayloadPointer + theLocation, sizeof(this->mIsQueued));
    theLocation += sizeof(this->mIsQueued);
    memcpy(&this->mIsConvert, inPayloadPointer + theLocation, sizeof(this->mIsConvert));
    theLocation += sizeof(this->mIsConvert);
}

// FUNCTION: EXE 0x4bbcc4
// Places a building for the sender where allowed and orders the selected citizens to build it (queued or at once);
// for a granary, also hands them the free farms nearby, nearest first; plays an acknowledgement
void EEMBuildUnit::Execute()
{
    std::vector<EEComplexUnit*> theNearUnits;
    std::vector<EEUnit*> theMovedUnits;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    long theCount = 1;
    EEActiveGroup* theActiveGroup = NULL;
    EEComplexUnit* theUnit;
    if (theGroup->GetFirstUnit()) {
        theActiveGroup = new EEActiveGroup(thePlayer);
        theActiveGroup->Fill(theGroup, 0, 0);
        thePlayer->mPendingGroups.push_back(theActiveGroup);
        theActiveGroup->KeepCitizens();
        if (theActiveGroup->GetFirstUnit()) {
            long theUnitType = thePlayer->mTechnologies->Get(this->mTechnology)->mData->mUnitClass;
            if (theUnitType != kUnitTypeCapitol || thePlayer->mNumCapitols == 0) {
                if (thePlayer->CanProduce(this->mTechnology, 0x20, 1, true, 3, NULL)) {
                    if (EECanPlaceOnTile(thePlayer, theUnitType, (long)this->mPoint.GetX(), (long)this->mPoint.GetY(), 0, 1)) {
                        EEUnit* theBuilding = EEMakeBuilding(thePlayer, theUnitType, (long)this->mPoint.GetX(), (long)this->mPoint.GetY());
                        if (theUnitType == kUnitTypeGranary || theUnitType == kUnitTypeGranaryImproved) {
                            do {
                                theUnit = EEFindFreeFarm(theBuilding->GetComplexUnit(), 1, &theCount);
                                if (theUnit)
                                    theNearUnits.push_back(theUnit);
                            } while (theUnit);
                            if (theNearUnits.size() > 0)
                                USort(theNearUnits.begin(), theNearUnits.end(),
                                          EETileDistanceLess(theActiveGroup->GetFirstUnit()->GetTile()));
                        }
                        unsigned long i = 0;
                        unsigned long j = 0;
                        for (; i < theActiveGroup->GetNumUnits(); i++, j++) {
                            unsigned long theNumUnits = theActiveGroup->GetNumUnits();
                            EEComplexUnit* theWorker = theActiveGroup->GetUnit(i);
                            if (this->mIsQueued) {
                                theWorker->AddBuildTarget(theBuilding);
                                if (theWorker->mGoalState && theWorker->mGoalState->mKind != kGoalBuildRepair) {
                                    theWorker->StartAction(kActionIdle);
                                    theWorker->mUnitClass->ActionChanged(theWorker);
                                }
                            } else
                                theWorker->OrderRepair(theBuilding);
                            if (theUnitType == kUnitTypeGranary || theUnitType == kUnitTypeGranaryImproved) {
                                if (j < theNearUnits.size())
                                    theWorker->AddBuildTarget(theNearUnits[j]);
                                else if (theNearUnits.size() > 0)
                                    theWorker->AddBuildTarget(theNearUnits[gPhysics->GetRandom(0L, (long)theNearUnits.size() - 1)]);
                            }
                            if (theActiveGroup->GetNumUnits() != theNumUnits) {
                                i--;
                                theMovedUnits.push_back(theWorker);
                            }
                        }
                        for (i = 0; i < theMovedUnits.size(); i++)
                            theActiveGroup->AddMember(theMovedUnits[i]->mComplexUnit, true);
                        if (theActiveGroup->GetNumUnits() > 0)
                            thePlayer->PlayAcknowledgement(theActiveGroup->GetUnit(gPhysics->GetRandom(0L, (long)theActiveGroup->GetNumUnits() - 1)));
                    }
                }
            }
        }
    }
}

// FUNCTION: EXE 0x4bc483
// Starts a calamity or power for the sender's selected casters: one able caster (or all for teleport and
// all-cast powers) gets the cast goal; calamity class 0x12 gives every selected caster a copy of the goal
void EEMCastCalamity::Execute()
{
    unsigned long i; GE3DPoint theLocation;
    EEUnit* theTarget = NULL;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    bool theCast = false;
    EESelectedGroup* theSelection = thePlayer->mActiveGroup;
    EEComplexUnit* theCaster = dynamic_cast<EEComplexUnit*>(gWorld.GetUnit(this->mCasterID));
    if (theCaster == NULL || theCaster->mHitPoints <= 0)
        return;
    EETechTreeNode* theNode = thePlayer->mTechnologies->Get(this->mTechnology);
    if (theNode == NULL)
        return;
    EECalamityClass* theClass =
        EECalamityManager::GetInstance()->GetCalamityClass((EECalamityEnum)theNode->mData->mCalamity);
    if (this->mTargetID != -1)
        theTarget = gWorld.GetUnit(this->mTargetID);
    if (theClass->mClassEnum == 0x12) {
        if (theClass->CanCastAt(theCaster, theLocation, this->mTileX, this->mTileY, true, theTarget) != 0)
            return;
        EEActiveGroup* theGroup = new EEActiveGroup(thePlayer);
        theGroup->Fill(theSelection, 0, 0);
        theGroup->SplitCalamityCasters(theClass, theNode, theTarget);
        if (theGroup->GetNumUnits() > 0) {
            std::vector<EEUnit*> theUnits;
            EEUGCastCalamity* theGoal = new EEUGCastCalamity(theCaster, theTarget, this->mTileX, this->mTileY, this->mTechnology, true);
            for (i = 0; i < theGroup->GetNumUnits(); i++)
                theUnits.push_back(theGroup->GetUnit(i));
            for (std::vector<EEUnit*>::iterator theIterator = theUnits.begin(); theIterator != theUnits.end();
                 theIterator++) {
                EEComplexUnit* theUnit = (*theIterator)->mComplexUnit;
                theGroup->RemoveUnit(theUnit);
                theUnit->ClearGoals(0);
                theUnit->SetGoal(theGoal->Clone(), 0, 0);
                theUnit->StartAction(kActionPrepareToMove);
                theUnit->mUnitClass->ActionChanged(theUnit);
            }
            delete theGoal;
            theGroup->Dereference();
        }
        return;
    }
    EEActiveGroup* theGroup = new EEActiveGroup(theCaster->mPlayer);
    if (this->mTechnology != kTechTeleport && !theClass->mIsCastByAllSelected) {
        unsigned long theCount = theSelection->GetNumUnits();
        for (i = 0; i < theCount && !theCast; i++) {
            EEComplexUnit* theUnit = theSelection->GetUnit(i);
            long theResult = theClass->CanCastAt(theUnit, theLocation, this->mTileX, this->mTileY, true, theTarget);
            if (theUnit->mHitPoints > 0 && theResult == 0 && theNode->Contains(theUnit->mUnitClass->mUnitType)
                && theUnit->mPower >= theClass->GetCost()) {
                theUnit->SetGoal(new EEUGCastCalamity(theUnit, theTarget, this->mTileX, this->mTileY, this->mTechnology, true), 0, 0);
                if (theUnit->mUnitClass->mUnitType == kUnitTypeCapitol || this->mTechnology == kTechConquistadorsSpell) theUnit->StartAction(kActionCalamityPreCast); else theUnit->StartAction(kActionPrepareToMove);
                theUnit->mUnitClass->ActionChanged(theUnit);
                theGroup->AddMember(theUnit, true);
                theCast = true;
            }
        }
    } else {
        for (i = 0; i < theSelection->GetNumUnits(); i++) {
            EEComplexUnit* theUnit = theSelection->GetUnit(i);
            if (theUnit->mHitPoints > 0 && theNode->Contains(theUnit->mUnitClass->mUnitType)
                && theClass->CanCastAt(theUnit, theLocation, this->mTileX, this->mTileY, true, theTarget) == 0) {
                theUnit->SetGoal(new EEUGCastCalamity(theUnit, theTarget, this->mTileX, this->mTileY, this->mTechnology, true), 0, 0);
                theUnit->StartAction(kActionPrepareToMove);
                theUnit->mUnitClass->ActionChanged(theUnit);
                theGroup->AddMember(theUnit, true);
            }
        }
    }
    if (theGroup != NULL)
        thePlayer->mPendingGroups.push_back(theGroup);
}

// FUNCTION: EXE 0x4bd588
// Clears the queued orders of the sender's selected airports, carriers/space docks and navy yards (reopening
// them and emptying their air traffic queue) and the orders of selected aircraft
void EEMClearAirportCommands::Execute()
{
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EEGroup* theGroup = thePlayer->mActiveGroup;
    if (theGroup != NULL) {
        for (unsigned long i = 0; i < theGroup->GetNumUnits(); i++) {
            EEComplexUnit* theUnit = static_cast<EEComplexUnit*>(theGroup->GetUnit(i));
            EEUnitClass* theClass = theUnit->GetUnitClass();
            long theCategory = theClass->mCategory;
            if (theClass->mUnitType == kUnitTypeAirport) {
                theUnit->mGoalQueues[0].Clear();
                theUnit->mGoalQueues[1].Clear();
                theUnit->mGoalQueues[2].Clear();
                theUnit->mGoalQueues[3].Clear();
                theUnit->mGoalQueues[4].Clear();
                theUnit->StartAction(kActionAirportOpen);
                theClass->ActionChanged(theUnit);
                theUnit->GetPlayer()->mAirTraffic[theClass->mAirTrafficType - 1]->ClearAirportQueue(theUnit, 0);
            } else if ((theCategory == kUnitCategoryNavalBuilding || theCategory == kUnitCategorySpaceBuilding) && theClass->mAirTrafficType != 0) {
                (theUnit->mGoalQueues.begin() + 0)->Clear();
                (theUnit->mGoalQueues.begin() + 1)->Clear();
                theUnit->StartAction(kActionAirportOpen);
                theClass->ActionChanged(theUnit);
                theUnit->GetPlayer()->mAirTraffic[theClass->mAirTrafficType - 1]->ClearAirportQueue(theUnit, 0);
            } else if (theClass->mUnitType == kUnitTypeNavyYard) {
                theUnit->mGoalQueues[0].Clear();
                theUnit->mGoalQueues[2].Clear();
                theUnit->StartAction(kActionAirportOpen);
                theClass->ActionChanged(theUnit);
                theUnit->GetPlayer()->mAirTraffic[theClass->mAirTrafficType - 1]->ClearAirportQueue(theUnit, 0);
            } else if (theClass->HasRole(kUnitRoleAirplane)) {   // DEVIATION (AoC as a mod): the role airplane (the original named the categories)
                theUnit->mGoalQueues[1].Clear();
            }
            theUnit->RefreshGoals();
            theUnit->RefreshActiveGoal();
        }
    }
}

// FUNCTION: EXE 0x4bfcfd
// Unloads one cargo unit from a living, enabled transport at once; if that fails, posts the transport class's
// unload-failed event to its owner
void EEMImmediateCargoUnload::Execute()
{
    EEUnit* theTransport = gWorld.GetUnit(this->mTransportID);
    EEUnit* theCargo = gWorld.GetUnit(this->mCargoID);
    long theText = 0;
    if (theTransport && theCargo && theTransport->mHitPoints > 0
        && theTransport->mComplexUnit != NULL && theCargo->mComplexUnit != NULL && !theTransport->mComplexUnit->mIsDisabled
        && theTransport->mComplexUnit->GetNumCargoUnits() > 0 && theTransport->GetComplexUnit()->HasCargo(theCargo->GetComplexUnit())
        && !theTransport->GetComplexUnit()->UnloadCargoNow(theCargo->GetComplexUnit())) {
        if (theTransport->mUnitClass->IsTransport()) {
            EEUCTransport* theTransportClass = dynamic_cast<EEUCTransport*>(theTransport->GetUnitClass());
            if (theTransportClass != NULL)
                theText = theTransportClass->GetUnloadFailedTextID();
        }
        U2DPoint<long> theTile(theTransport->mTileX, theTransport->mTileY);
        EEPlayer* theOwner = theTransport->mPlayer;
        theOwner->mEvents.AddEvent(theTile, 2, theOwner, theText, false);
    }
}

// FUNCTION: EXE 0x4c1b79
// Boards the selected units (or one passenger) onto the transport via its load goal; units it can't carry move to
// the pickup tile; acknowledges with the transport's voice
void EEMLoadTransport::Execute()
{
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theSelection = thePlayer->mActiveGroup;
    EEUnit* theTransportUnit = gWorld.GetUnit(this->mTransportID);
    std::vector<EEComplexUnit*> theUnits;
    std::vector<EEComplexUnit*> theRejected;
    if (theTransportUnit == NULL || theTransportUnit->mTileNode == NULL || theTransportUnit->mHitPoints <= 0)
        return;
    EEComplexUnit* theTransport = theTransportUnit->mComplexUnit;
    EEUnitGoal* theOldGoal = theTransport->GetLoadGoal();
    if (theSelection->GetFirstUnit() == NULL || !theTransport->mUnitClass->IsTransport())
        return;
    if (this->mPassengerID == -1) {
        unsigned long theCount = theSelection->GetNumUnits();
        for (unsigned long i = 0; i < theCount; i++) {
            EEComplexUnit* theUnit = theSelection->GetUnit(i);
            if (theUnit != theTransport && theUnit->mHitPoints > 0)
                theUnits.push_back(theUnit);
        }
    } else {
        // the passenger may be gone by the time the order runs (it used to be read through NULL)
        EEUnit* thePassenger = gWorld.GetUnit(this->mPassengerID);
        EEComplexUnit* theUnit = thePassenger != NULL ? thePassenger->mComplexUnit : NULL;
        if (theUnit != NULL && theUnit->mHitPoints > 0)
            theUnits.push_back(theUnit);
    }
    EEUCTransport* theTransportClass = theTransport->mUnitClass != NULL
        ? dynamic_cast<EEUCTransport*>(theTransport->mUnitClass) : NULL;
    if (theTransportClass == NULL)
        return;
    theTransportClass->FilterLoadable(&theUnits, theTransport, &theRejected);
    long theTileX;
    long theTileY;
    if (theUnits.size() != 0) {
        EEUGLoadTransport* theGoal;
        if (theOldGoal != NULL && theOldGoal->mKind == kGoalLoadTransport) {
            theGoal = dynamic_cast<EEUGLoadTransport*>(theOldGoal);
            theGoal->AddUnits(theUnits);
        } else {
            theGoal = new EEUGLoadTransport(theTransport, theUnits, true);
            theTransport->SetGoal(theGoal, 0, 0);
            theTransport->StartAction(theTransport->mStats->mMaxVelocity > 0.0f ? 8000 : 0x2ee3);
            theTransport->mUnitClass->ActionChanged(theTransport);
        }
        theTileX = theGoal->mUnitTile.GetX();
        theTileY = theGoal->mUnitTile.GetY();
        for (std::vector<EEComplexUnit*>::iterator theIterator = theUnits.begin(); theIterator != theUnits.end();
             theIterator++) {
            EEComplexUnit* theUnit = *theIterator;
            theUnit->SetGoal(theGoal->Clone(), 0, 0);
            theUnit->StartAction(kActionPrepareToMove);
            theUnit->mUnitClass->ActionChanged(theUnit);
        }
    } else {
        theTileX = theTransport->mTileX;
        theTileY = theTransport->mTileY;
    }
    if (theRejected.size() != 0) {
        for (unsigned long i = 1; i < 6; i++) {
            EEActiveGroup* theGroup = new EEActiveGroup(thePlayer);
            for (std::vector<EEComplexUnit*>::iterator theIterator = theRejected.begin();
                 theIterator != theRejected.end(); theIterator++) {
                if (theGroup->IsInFormationSlot(*theIterator, i))
                    theGroup->AddMember(*theIterator, true);
            }
            theGroup->KeepMobileUnits();
            if (theGroup->GetNumUnits() > 0) {
                theGroup->SetGoal(new EEUGLocation(GE2DPoint((float)theTileX, (float)theTileY), true, true, false, 0.0f,
                                                   false, 0), false);
                theGroup->mAction = kActionPrepareToMove;
                thePlayer->mPendingGroups.push_back(theGroup);
                theGroup->Plan();
            } else
                theGroup->Dereference();
        }
    }
    thePlayer->PlayAcknowledgement(theTransport);
}

// FUNCTION: EXE 0x4c49b7
// Queues the research at each built selected building sharing the clicked one's research (five times if asked);
// kinds 0/2/7/8 and hero techs go to one building: one with an empty queue and no research, else the first
void EEMResearchTechnology::Execute()
{
    EECivPower thePower;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    EEUnit* theUnit = gWorld.GetUnit(this->mBuildingID);
    EEComplexUnit* theBest = NULL;
    unsigned long theBestQueue = 10000;
    bool theWonder = false;
    bool thePower2 = false;
    unsigned long theCount = this->mFiveTimes ? 5 : 1;
    if (theUnit && theUnit->mHitPoints > 0) {
        long theType = theUnit->mUnitClass->mUnitType;
        EETechTreeNode* theNode = thePlayer->GetTechTree()->Get(this->mTechnology);
        if (theNode == NULL || theNode->mData == NULL)
            return;
        bool theAll;
        if (theNode->mData->mKind == 0 || theNode->mData->mKind == 2 || theNode->mData->mKind == 7 || theNode->mData->mKind == 8)
            theAll = true;
        else
            theAll = false;
        if (theNode->mData->mUnitClass > 0 && gUnitClassTable[theNode->mData->mUnitClass] && gUnitClassTable[theNode->mData->mUnitClass]->mAIKind == kAIKindHero)
            theWonder = true;
        else if (theNode->mData->mKind == 3 && gCivPowersManager.GetPower(kCivPowerBundeswehr, thePower)
                 && thePower.mTechnology == theNode->mData->GetFirstPrerequisite())
            thePower2 = true;
        unsigned long theNumUnits = theGroup->GetNumUnits();
        for (unsigned long i = 0; i < theNumUnits; i++) {
            EEComplexUnit* theOther = theGroup->GetUnit(i);
            EEComplexUnit* theComplexUnit = theOther->mComplexUnit;
            if (theOther->mHitPoints > 0
                && (theOther->mUnitClass->mUnitType == theType || theOther->mUnitClass->SharesResearch(theType))
                && theComplexUnit && theComplexUnit->mIsBuilt && theCount > 0) {
                for (unsigned long j = 0; j < theCount; j++) {
                    if (theAll || (theWonder && !gWorld.mGameOptions.mIsScenarioGame)) {
                        unsigned long theQueue = theOther->mComplexUnit->GetBuildQueueSize() + theOther->mComplexUnit->mCurrentResearch != 100000;
                        if (theQueue < theBestQueue) {
                            theBestQueue = theQueue;
                            theBest = theOther;
                        }
                    } else {
                        if (thePower2 && theOther->mComplexUnit && theOther->mComplexUnit->mCurrentResearch != kTechNone
                            && theOther->mHitPoints > 0 && !theOther->mComplexUnit->mIsDisabled
                            && thePlayer->GetTechTree()->Get(theOther->mComplexUnit->mCurrentResearch)
                            && thePlayer->mTechnologies->Get(theOther->mComplexUnit->mCurrentResearch)->mData->mMakesUnit) {
                            theOther->mComplexUnit->StartAction(kActionIdle);
                            theOther->mUnitClass->ActionChanged(theOther->mComplexUnit);
                        }
                        theOther->mComplexUnit->QueueResearch(this->mTechnology, (this->mTechnology >= kTechEpochPrehistoric && this->mTechnology < gEpochCount) || thePower2);
                    }
                }
            }
        }
        if (theAll || (theWonder && !gWorld.mGameOptions.mIsScenarioGame)) {
            if (theBest) {
                if (thePower2 && theBest->mComplexUnit && theBest->mComplexUnit->mCurrentResearch != kTechNone && theBest->mHitPoints > 0
                    && !theBest->mComplexUnit->mIsDisabled && thePlayer->GetTechTree()->Get(theBest->mComplexUnit->mCurrentResearch)
                    && thePlayer->GetTechTree()->Get(theBest->mComplexUnit->mCurrentResearch)->mData->mMakesUnit) {
                    theBest->mComplexUnit->StartAction(kActionIdle);
                    theBest->mUnitClass->ActionChanged(theBest->mComplexUnit);
                }
                theBest->mComplexUnit->QueueResearch(this->mTechnology, (this->mTechnology >= kTechEpochPrehistoric && this->mTechnology < gEpochCount) || thePower2);
            }
        }
    }
}

// FUNCTION: EXE 0x4c65d2
// Gives the sender's selected airports an order for their aircraft: attack the target (a seen enemy) or go to
// the point, in the queue(s) the command picks (12-15 add a 60 s timer; 15 shares one attack goal)
void EEMSetAirportCommand::Execute()
{
    EEComplexUnit* theFirstUnit = NULL;
    EEUnitGoal* theGoal = NULL;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    if (thePlayer->mActiveGroup != NULL)
        theFirstUnit = thePlayer->mActiveGroup->GetFirstUnit();
    long theDamageIndex;
    switch (this->mCommand) {
    case 8:
    case 0xe:
        theDamageIndex = 0xc;
        break;
    default:
        theDamageIndex = 0;
        break;
    }
    bool theAttack = false;
    if (this->mTargetID != -1) {
        EEUnit* theTarget = gWorld.GetUnit(this->mTargetID);
        if (theTarget == NULL)
            goto issue;
        if (thePlayer != theTarget->mPlayer && theTarget->mPlayer->mEnemies[thePlayer->mPlayerID] != 0
            && EEIsSeenBy(theTarget, thePlayer, true)) {
            unsigned long theClass = theTarget->mUnitClass->mFamily;
            if ((theTarget->mUnitClass->CanBeAttacked() && gU4E8708[theClass][theDamageIndex] > 0.0f) || this->mCommand == 0xf) {
                theGoal = new EEUGAttackUnit(theFirstUnit != NULL ? theFirstUnit : theTarget->mComplexUnit, theTarget,
                                             true, false);
                theAttack = true;
            }
        }
    }
    if (!theAttack)
        theGoal = new EEUGLocation(this->mPoint, true, true, false, 0.0f, false, 0);
issue:
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    if (theGroup != NULL) {
        for (unsigned long i = 0; i < theGroup->GetNumUnits(); i++) {
            EEComplexUnit* theUnit = theGroup->GetUnit(i);
            if (theUnit->mUnitClass->mUnitType != kUnitTypeAirport || theGoal == NULL)
                continue;
            EEUnitGoal* theCopy = NULL;
            if (dynamic_cast<EEUGAttackUnit*>(theGoal) != NULL)
                theCopy = dynamic_cast<EEUGAttackUnit*>(theGoal->Clone());
            switch (this->mCommand) {
            case 10:
            case 12:
                if (!this->mIsQueued)
                    theUnit->ClearGoalQueue(3);
                theUnit->QueueGoal(theCopy != NULL ? theCopy : theGoal->Clone(), 3);
                if (this->mCommand == 12) {
                    theUnit->mGoalQueues[3].ResetTimer();
                    theUnit->mGoalQueues[3].AddTime(60000);
                }
                break;
            case 9:
            case 13:
                if (!this->mIsQueued)
                    theUnit->ClearGoalQueue(2);
                theUnit->QueueGoal(theCopy != NULL ? theCopy : theGoal->Clone(), 2);
                if (this->mCommand == 13) {
                    theUnit->mGoalQueues[2].ResetTimer();
                    theUnit->mGoalQueues[2].AddTime(60000);
                }
                break;
            case 8:
            case 14:
                if (!this->mIsQueued)
                    theUnit->ClearGoalQueue(1);
                theUnit->QueueGoal(theCopy != NULL ? theCopy : theGoal->Clone(), 1);
                if (this->mCommand == 14) {
                    theUnit->mGoalQueues[1].ResetTimer();
                    theUnit->mGoalQueues[1].AddTime(60000);
                }
                break;
            case 15:
                if (!this->mIsQueued)
                    theUnit->ClearAllGoalQueues();
                theUnit->QueueGoal(theCopy != NULL ? theCopy : theGoal->Clone(), 3);
                theUnit->QueueGoal(theCopy != NULL ? theCopy : theGoal->Clone(), 2);
                theUnit->QueueGoal(theCopy != NULL ? theCopy : theGoal->Clone(), 1);
                theUnit->QueueGoal(theCopy != NULL ? theCopy : theGoal->Clone(), 4);
                theUnit->mGoalQueues[4].ResetTimer();
                theUnit->mGoalQueues[4].AddTime(60000);
                theUnit->mGoalQueues[3].ResetTimer();
                theUnit->mGoalQueues[3].AddTime(60000);
                theUnit->mGoalQueues[2].ResetTimer();
                theUnit->mGoalQueues[2].AddTime(60000);
                theUnit->mGoalQueues[1].ResetTimer();
                theUnit->mGoalQueues[1].AddTime(60000);
                break;
            case 20:
                if (!this->mIsQueued)
                    theUnit->ClearGoalQueue(4);
                theUnit->QueueGoal(new EEUGLocation(this->mPoint, true, true, false, 0.0f, false, 0), 4);
                break;
            }
        }
    }
    delete theGoal;
}

// FUNCTION: EXE 0x4c6dca
// Sets the rally goal of the sender's selected buildings of this type: gather, attack, repair, patrol, garrison,
// clear (target is the building) or move; airports, docks and aircraft fill their own queues
void EEMSetRallyGoal::Execute()
{
    std::vector<EEComplexUnit*> theGarrisonUnits;
    std::vector<EEUnitGoal*> theGoals;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    unsigned long thePlayerID = gWorld.GetPlayerBySlot(this->GetOriginatingSlot())->mPlayerID;
    EEUnitGoal* theGoal = NULL;
    EEUnit* theCommandTarget = NULL;
    long theCommand = 0;
    bool theClear = false;
    EEUnit* theBuildingUnit = gWorld.GetUnit(this->mBuildingID);
    if (theBuildingUnit == NULL || theBuildingUnit->mComplexUnit == NULL)
        return;
    EEComplexUnit* theBuilding = theBuildingUnit->mComplexUnit;
    if (this->mTargetID != -1) {
        EEUnit* theTarget = gWorld.GetUnit(this->mTargetID);
        if (theTarget == NULL)
            goto issue;
        if (theTarget->mResourceAmount > 0
            && !((theTarget->mUnitClass->mCategory == kUnitCategoryLandCitizen || theTarget->mUnitClass->mCategory == kUnitCategoryNavalCitizen)
                 && theTarget->mHitPoints > 0)
            && (theTarget->mUnitClass->mFamily == kUnitFamilyFish || theTarget->mTileNode == NULL
                || (theTarget->mComplexUnit->mIsBuilt && theTarget->mPlayer == theBuilding->mPlayer))) {
            theGoal = new EEUGGather(theTarget, NULL, true);
            theGoals.push_back(theGoal);
            theCommand = 0xba;
            theCommandTarget = theTarget;
            goto issue;
        }
        EEPlayer* theOwner = theBuilding->mPlayer;
        if (theTarget->mPlayer != theOwner) {
            if (theTarget->mPlayer->mEnemies[theOwner->mPlayerID] != 0) {
                bool theVisible = EEIsSeenBy(theTarget, theOwner, true);
                if (!theVisible) {
                    EETile* theTile = static_cast<EETile*>(theTarget->mTile);
                    if (theTile != NULL) {
                        for (unsigned long i = 0; i < theTile->GetNumDoppelgangers() && !theVisible; i++)
                            theVisible = theTile->mDoppelgangers[i]->mUnit == theTarget;
                    }
                }
                if (theVisible && EEUUGetIsUnitClassTargetable(NULL, theTarget->mUnitClass)
                    && (!theBuilding->mUnitClass->HasRole(kUnitRoleAirplane)   // DEVIATION (AoC as a mod): the role airplane (the original named the categories)
                        || theBuilding->CanAttackClass(theTarget->mUnitClass))) {
                    theGoal = new EEUGAttackUnit(theBuilding, theTarget, true, false);
                    theGoals.push_back(theGoal);
                    theCommand = 0xb9;
                    theCommandTarget = theTarget;
                    goto issue;
                }
                theGoal = new EEUGLocation(this->mPoint, true, true, false, 0.0f, false, 0);
                theGoals.push_back(theGoal);
                theCommand = 0xb8;
                goto issue;
            }
        } else {
            if (theTarget->mUnitClass->mUnitType == kUnitTypeFarm
                || (theTarget->mUnitClass->IsLandBuilding() && theTarget->mHitPoints < theTarget->mStats->mMaxHitPoints)) {
                theGoal = new EEUGBuildRepair(theTarget->mPlayer, theTarget, true);
            } else if (theTarget->mUnitClass->mUnitType == kUnitTypePathPoint) {
                if (theTarget->mComplexUnit == NULL || theTarget->mComplexUnit->mPatrolGroup == NULL)
                    goto location;
                theGoal = new EEUGPatrol(theTarget->mComplexUnit->mPatrolGroup, theTarget->mComplexUnit, true);
            } else if (theTarget->mUnitClass->mGarrisonCapacity > 0 && theTarget->mTileNode != NULL && theTarget->mHitPoints > 0) {
                EEComplexUnit* theGarrison = theTarget->mComplexUnit;
                if (theGarrison == NULL)
                    goto location;
                if (theGarrison->mGoalState != NULL && theGarrison->mGoalState->mKind == kGoalLoadGarrison) {
                    theGoal = theGarrison->mGoalState->Clone();
                } else {
                    theGarrisonUnits.clear();
                    EEUGLoadGarrison* theLoad = new EEUGLoadGarrison(theGarrison, theGarrisonUnits, true);
                    if (theLoad->mIsValid) {
                        theGarrison->SetGoal(theLoad, 0, 0);
                        if (theGarrison->mStats->mMaxVelocity > 0.0f) theGarrison->StartAction(kActionPrepareToMove); else theGarrison->StartAction(kActionPickedUpLoadableUnits);
                        theGarrison->mUnitClass->ActionChanged(theGarrison);
                        theGoal = theLoad->Clone();
                        theGoals.push_back(theGoal);
                        theCommand = 0xba;
                        theCommandTarget = theTarget;
                    } else {
                        delete theLoad;
                        theGoal = NULL;
                    }
                    goto issue;
                }
            } else if (theTarget == theBuilding) {
                theGoals.clear();
                theClear = true;
                theCommand = 0xba;
                theCommandTarget = theTarget;
                goto issue;
            } else
                goto location;
            theGoals.push_back(theGoal);
            theCommand = 0xba;
            theCommandTarget = theTarget;
            goto issue;
        }
    }
location:
    theGoal = new EEUGLocation(this->mPoint, true, true, false, 0.0f, false, 0);
    theGoals.push_back(theGoal);
    theCommand = 0xb8;
issue:
    if (theGoals.size() == 0 && !theClear)
        return;
    {
        unsigned long theType = theBuilding->mUnitClass->mUnitType;
        EESelectedGroup* theSelection = theBuilding->mPlayer->mActiveGroup;
        if (theSelection != NULL) {
            for (unsigned long i = 0; i < theSelection->GetNumUnits(); i++) {
                EEComplexUnit* theUnit = theSelection->GetUnit(i);
                if (theUnit->mUnitClass->mUnitType != theType && !theUnit->mUnitClass->SharesRallyPoint(theType))
                    continue;
                std::vector<EEUnitGoal*>::iterator theIterator;
                if (theType == kUnitTypeAirport) {
                    if (!this->mIsQueued)
                        theUnit->ClearAllGoalQueues();
                    for (theIterator = theGoals.begin(); theIterator != theGoals.end(); theIterator++) {
                        theUnit->QueueGoal((*theIterator)->Clone(), 3);
                        theUnit->QueueGoal((*theIterator)->Clone(), 2);
                        theUnit->QueueGoal((*theIterator)->Clone(), 1);
                        theUnit->QueueGoal((*theIterator)->Clone(), 4);
                    }
                } else if (theType == kUnitTypeNavyYard) {
                    if (!this->mIsQueued)
                        theUnit->ClearAllGoalQueues();
                    for (theIterator = theGoals.begin(); theIterator != theGoals.end(); theIterator++) {
                        theUnit->QueueGoal((*theIterator)->Clone(), 1);
                        theUnit->QueueGoal((*theIterator)->Clone(), 0);
                        theUnit->QueueGoal((*theIterator)->Clone(), 2);
                    }
                } else if (theUnit->mUnitClass->HasRole(kUnitRoleAirplane)) {   // DEVIATION (AoC as a mod): the role airplane (the original named the categories)
                    if (!this->mIsQueued) {
                        theUnit->ClearGoalQueue(0);
                        theUnit->ClearGoalQueue(1);
                    }
                    for (theIterator = theGoals.begin(); theIterator != theGoals.end(); theIterator++) {
                        EEUnitGoal* theRally = *theIterator;
                        theUnit->QueueGoal(theRally->Clone(), 0);
                        theUnit->QueueGoal(theRally->Clone(), 1);
                    }
                    if (theGoals.size() > 0) {
                        if (theUnit->GetCommandType() == kActionIdle) theUnit->StartAction(kActionTakeoff); else theUnit->StartAction(kActionPrepareToMove);
                        theUnit->mUnitClass->ActionChanged(theUnit);
                    }
                } else {
                    // A unit with a single goal queue (a ship that can set a rally point, e.g. a carrier) has no
                    // rally queue: queue 1 would be past the end of its queues
                    if (theUnit->GetNumGoalQueues() < 2)
                        continue;
                    if (!this->mIsQueued || theClear)
                        theUnit->ClearGoalQueue(1);
                    for (theIterator = theGoals.begin(); theIterator != theGoals.end(); theIterator++)
                        theUnit->QueueGoal((*theIterator)->Clone(), 1);
                }
            }
            if (theCommand != 0) {
                EESendGroupCommand(theSelection, theCommandTarget, thePlayerID, theCommand, 1);
                thePlayer->PlayAcknowledgement(theSelection->GetFirstUnit());
            }
        }
    }
    delete theGoal;
}

// FUNCTION: EXE 0x4bae4b
// Adds a patrol point for the sender's selection: inserts it into a selected path point's route, extends the
// first unit's patrol, or starts a new patrol per unit category; with nothing selected, creates a lone patrol group
void EEMAddPatrolPoint::Execute()
{
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    EEComplexUnit* theUnit = theGroup->GetFirstUnit();
    if (theUnit) {
        if (theUnit->mUnitClass->mUnitType == kUnitTypePathPoint)
            theUnit->mPatrolGroup->InsertPatrolPointAt(this->mPoint, thePlayer->mPlayerID, theUnit);
        else {
            EEUGPatrol* theGoal = dynamic_cast<EEUGPatrol*>(theUnit->GetGoal());
            if (theGoal)
                theGoal->mPatrolGroup->AddPoint(this->mPoint, thePlayer->mPlayerID);
            else {
                for (unsigned long i = 1; i < 6; i++) {
                    EEActiveGroup* theActiveGroup = new EEActiveGroup(thePlayer);
                    theActiveGroup->Fill(theGroup, 0, i);
                    if (theActiveGroup->GetNumUnits() > 0) {
                        thePlayer->mPendingGroups.push_back(theActiveGroup);
                        theActiveGroup->KeepMobileUnits();
                        theActiveGroup->KeepNonCitizens();
                        EEUGPatrol* theNewGoal = new EEUGPatrol(true);
                        theNewGoal->mPatrolGroup->AddPoint(this->mPoint, thePlayer->mPlayerID);
                        thePlayer->AddPatrolGroup(theNewGoal->mPatrolGroup);
                        theActiveGroup->ClearGoal();
                        theActiveGroup->SetGoal(theNewGoal, false);
                        theActiveGroup->mAction = kActionMoveToNextPatrolPoint;
                        theActiveGroup->Plan();
                        if (theActiveGroup->GetNumUnits() > 0)
                            thePlayer->PlayAcknowledgement(theActiveGroup->GetUnit(gPhysics->GetRandom(0L, (long)theActiveGroup->GetNumUnits() - 1)));
                    } else
                        theActiveGroup->Dereference();
                }
            }
        }
    } else {
        EEPPatrolGroup* thePatrolGroup = new EEPPatrolGroup();
        thePatrolGroup->AddPoint(this->mPoint, thePlayer->mPlayerID);
        thePlayer->AddPatrolGroup(thePatrolGroup);
        thePatrolGroup->Dereference();
    }
}

// FUNCTION: EXE 0x4bb4be
// Orders the sender's ground attackers, split by unit category, to attack a map location; sends each group's
// command and plays an acknowledgement
void EEMAttackGround::Execute()
{
    GE3DPoint theTarget;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    EEComplexUnit* theUnit = theGroup->GetFirstUnit();
    unsigned long thePlayerID = gWorld.GetPlayerBySlot(this->GetOriginatingSlot())->mPlayerID;
    if (theUnit) {
        theTarget.SetX(this->mX);
        theTarget.SetY(this->mY);
        theTarget.SetZ(gWorld.GetMap()->GetHeight(theTarget));
        if (theTarget.GetZ() < 0.0f)
            theTarget.SetZ(0.0f);
        for (unsigned long i = 1; i < 6; i++) {
            EEActiveGroup* theActiveGroup = new EEActiveGroup(thePlayer);
            theActiveGroup->Fill(theGroup, 0, i);
            if (theActiveGroup->GetNumUnits() > 0) {
                thePlayer->mPendingGroups.push_back(theActiveGroup);
                theActiveGroup->KeepGroundAttackers();
                if (theActiveGroup->GetNumUnits() > 0)
                    theUnit = theActiveGroup->GetUnit(gPhysics->GetRandom(0L, (long)theActiveGroup->GetNumUnits() - 1));
                else
                    theUnit = NULL;
                if (theUnit) {
                    theActiveGroup->ClearGoal();
                    theActiveGroup->SetGoal(new EEUGAttackGround(theTarget, true), false);
                    theActiveGroup->mAction = kActionAttackLocation;
                    theActiveGroup->Plan();
                    EESendGroupCommand(theActiveGroup, NULL, thePlayerID, 0xb9, 0);
                    thePlayer->PlayAcknowledgement(theUnit);
                }
            } else
                theActiveGroup->Dereference();
        }
    }
}

// FUNCTION: EXE 0x4be5b6
// Sends the sender's mobile selected units, split by unit category, to explore unexplored areas
void EEMExplore::Execute()
{
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    for (unsigned long i = 1; i < 6; i++) {
        EEActiveGroup* theActiveGroup = new EEActiveGroup(thePlayer);
        theActiveGroup->Fill(theGroup, 1, i);
        if (theActiveGroup->GetNumUnits() > 0) {
            thePlayer->mPendingGroups.push_back(theActiveGroup);
            theActiveGroup->KeepMobileUnits();
            theActiveGroup->ClearGoal();
            theActiveGroup->SetGoal(new EEUGExplore(false), false);
            theActiveGroup->mAction = kActionFindUnexploredArea;
            theActiveGroup->Plan();
            EEComplexUnit* theUnit;
            if (theActiveGroup->GetNumUnits() > 0)
                theUnit = theActiveGroup->GetUnit(gPhysics->GetRandom(0L, (long)theActiveGroup->GetNumUnits() - 1));
            else
                theUnit = NULL;
            if (theUnit)
                thePlayer->PlayAcknowledgement(theUnit);
        } else
            theActiveGroup->Dereference();
    }
}

// FUNCTION: EXE 0x4bf9df
// Orders the sender's selected healers, one group per formation slot, to heal the target unit; acknowledges by voice
void EEMHealUnit::Execute()
{
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    EEUnit* theTarget = gWorld.GetUnit(this->mTargetID);
    if (theTarget) {
        EEComplexUnit* theComplexUnit = theTarget->GetComplexUnit();
        if (theComplexUnit == NULL)
            return;
        for (unsigned long i = 1; i < 6; i++) {
            EEActiveGroup* theActiveGroup = new EEActiveGroup(thePlayer);
            theActiveGroup->Fill(theGroup, 1, i);
            if (theActiveGroup->GetNumUnits() > 0) {
                thePlayer->mPendingGroups.push_back(theActiveGroup);
                theActiveGroup->ClearGoal();
                theActiveGroup->SetGoal(new EEUGHealUnit(theComplexUnit, true), false);
                theActiveGroup->mAction = kActionHealUnit;
                theActiveGroup->Plan();
                if (theActiveGroup->GetNumUnits() > 0)
                    thePlayer->PlayAcknowledgement(theActiveGroup->GetUnit(gPhysics->GetRandom(0L, (long)theActiveGroup->GetNumUnits() - 1)));
            } else
                theActiveGroup->Dereference();
        }
    }
}

// FUNCTION: EXE 0x4c1722
// Sends the sender's selected units that can garrison into the target building (joining its load goal or starting
// one); the others move next to it; posts an event if the goal is invalid
void EEMLoadGarrison::Execute()
{
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theSelection = thePlayer->mActiveGroup;
    EEUnit* theGarrisonUnit = gWorld.GetUnit(this->mGarrisonID);
    std::vector<EEComplexUnit*> theUnits;
    std::vector<EEComplexUnit*> theRejected;
    if (theGarrisonUnit == NULL || theGarrisonUnit->mTileNode == NULL || theGarrisonUnit->mHitPoints <= 0)
        return;
    EEComplexUnit* theGarrison = theGarrisonUnit->mComplexUnit;
    EEUnitGoal* theOldGoal = theGarrison->mGoalState;
    if (theSelection->GetFirstUnit() == NULL || theGarrison->mUnitClass->mGarrisonCapacity <= 0)
        return;
    unsigned long theCount = theSelection->GetNumUnits();
    for (unsigned long i = 0; i < theCount; i++) {
        EEComplexUnit* theUnit = theSelection->GetUnit(i);
        if (theUnit != theGarrison && theUnit->mHitPoints > 0)
            (theUnit->mUnitClass->mCanGarrison ? theUnits : theRejected).push_back(theUnit);
    }
    if (theUnits.size() > 0) {
        EEUGLoadGarrison* theGoal;
        if (theOldGoal != NULL && theOldGoal->mKind == kGoalLoadGarrison) {
            theGoal = dynamic_cast<EEUGLoadGarrison*>(theOldGoal);
            theGoal->AddUnits(theUnits);
        } else {
            theGoal = new EEUGLoadGarrison(theGarrison, theUnits, false);
            if (theGoal->mIsValid) {
                theGarrison->SetGoal(theGoal, 0, 0);
                if (theGarrison->mStats->mMaxVelocity > 0.0f) theGarrison->StartAction(kActionPrepareToMove); else theGarrison->StartAction(kActionPickedUpLoadableUnits);
                theGarrison->mUnitClass->ActionChanged(theGarrison);
            }
        }
        if (theGoal->mIsValid) {
            for (std::vector<EEComplexUnit*>::iterator theIterator = theUnits.begin(); theIterator != theUnits.end();
                 theIterator++) {
                EEComplexUnit* theUnit = *theIterator;
                theUnit->SetGoal(theGoal->Clone(), 0, 0);
                theUnit->StartAction(kActionPrepareToMove);
                theUnit->mUnitClass->ActionChanged(theUnit);
            }
        } else {
            U2DPoint<long> theTile(theGarrisonUnit->mTileX, theGarrisonUnit->mTileY);
            thePlayer->mEvents.AddEvent(theTile, 2, thePlayer, 0x7c3a, false);
        }
    }
    if (theRejected.size() > 0) {
        for (unsigned long i = 1; i < 6; i++) {
            EEActiveGroup* theGroup = new EEActiveGroup(thePlayer);
            for (std::vector<EEComplexUnit*>::iterator theIterator = theRejected.begin();
                 theIterator != theRejected.end(); theIterator++) {
                if (theGroup->IsInFormationSlot(*theIterator, i))
                    theGroup->AddMember(*theIterator, true);
            }
            theGroup->KeepMobileUnits();
            if (theGroup->GetNumUnits() > 0) {
                theGroup->SetGoal(new EEUGLocation(GE2DPoint((float)theGarrison->mTileX, (float)theGarrison->mTileY),
                                                   true, true, false, 0.0f, false, 0), false);
                theGroup->mAction = kActionPrepareToMove;
                thePlayer->mPendingGroups.push_back(theGroup);
                theGroup->Plan();
            } else
                theGroup->Dereference();
        }
    }
}

#ifdef EE_MOD_NATIVE
// The function underneath Art of Conquest's text (ee/EEModOverride.h: F$next): the game's text, or a mod's override
// laid over it
extern "C" void (*EEMPathToExecuteNext)(EEMPathTo* inThis)
    __asm__(EE_MOD_DECORATED("?Execute@EEMPathTo@@UEAAXXZ$next", "_ZN9EEMPathTo7ExecuteEv$next"));
#endif

// FUNCTION: EXE 0x4c281c
// Moves the sender's selection to the target point (snapped onto the map and off blocking large units), one
// group per formation slot, with facing, forced, queued and group-movement options; acknowledges by voice
void EEMPathTo::Execute()
{
#ifdef EE_MOD_NATIVE
    // DEVIATION (Age of AI, 2026-12-10): the four kinds of group Empire Earth's text moves are the function's
    // underneath (F$next: the game's text, or a mod's override laid over it), so that an override of another mod
    // stacks in either load order; this text moves its fifth kind after them, as its loop did. The point is the one
    // the text underneath snapped into mX, mY (an override there leaves them on a tile of the map); its tile's height
    // is the height that text took.
    GE3DPoint theLocation;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theSelection = thePlayer->mActiveGroup;
    unsigned long thePlayerID = gWorld.GetPlayerBySlot(this->GetOriginatingSlot())->mPlayerID;
    if (theSelection->GetFirstUnit() == NULL)
        return;
    EEMPathToExecuteNext(this);
    EETile* theTile = gWorld.GetMap()->GetTile((long)this->mX, (long)this->mY);
    theLocation.SetX(this->mX);
    theLocation.SetY(this->mY);
    theLocation.SetZ(theTile->mHeight >= 0.0f ? theTile->mHeight : 0.0f);
    for (unsigned long i = 5; i < 6; i++) {   // (the fifth kind alone: the loop's body below is the original's)
#else
    GE3DLine theLine;
    GE3DPoint theLocation;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theSelection = thePlayer->mActiveGroup;
    unsigned long thePlayerID = gWorld.GetPlayerBySlot(this->GetOriginatingSlot())->mPlayerID;
    long theX = (long)this->mX;
    long theY = (long)this->mY;
    EEComplexUnit* theFirstUnit = theSelection->GetFirstUnit();
    if (theFirstUnit == NULL)
        return;
    EETile* theTile = gWorld.GetMap()->GetTile(theX, theY);
    if (theTile == NULL) {
        GE3DPoint thePoint((float)theX + 0.5f, (float)theY + 0.5f, 0.0f);
        theTile = gWorld.GetMap()->GetClosestTile(&thePoint, &theX, &theY);
        this->mX = (float)theX + 0.5f;
        this->mY = (float)theY + 0.5f;
    }
    for (RTSTileUnitNode* theNode = theTile->mUnits; theNode != NULL; theNode = theNode->mNext) {
        if (theNode->mUnit->mUnitClass->mTileSize > 1 && !theNode->mUnit->IsPassableBy(theFirstUnit->GetComplexUnit())) {
            theFirstUnit->GetNearestFootprintTile(theNode->mUnit, &theX, &theY);
            theTile = gWorld.GetMap()->GetTile(theX, theY);
            if (theTile != NULL) {
                this->mX = (float)theX + 0.5f;
                this->mY = (float)theY + 0.5f;
                break;
            }
            theX = (long)this->mX;
            theY = (long)this->mY;
            theTile = gWorld.GetMap()->GetTile(theX, theY);
        }
    }
    theLocation.SetX(this->mX);
    theLocation.SetY(this->mY);
    theLocation.SetZ(theTile->mHeight >= 0.0f ? theTile->mHeight : 0.0f);
    for (unsigned long i = 1; i < 6; i++) {
#endif
        EEActiveGroup* theGroup = new EEActiveGroup(thePlayer);
        theGroup->Fill(theSelection, 0, i);
        if (theGroup->GetNumUnits() > 0) {
            thePlayer->mPendingGroups.push_back(theGroup);
            theGroup->KeepMobileUnits();
            EEUGLocation* theGoal = new EEUGLocation(&theLocation, true, this->mIsForcedMove, this->mIsRotating, this->mFacing, false, 0);
            theGoal->mUseGroupMovement = this->mUseGroupMovement;
            theGroup->ResetUnitsPaths();
            theGroup->ClearGoal();
            theGroup->SetGoal(theGoal, this->mIsQueued);
            theGroup->mAction = kActionPrepareToMove;
            theGroup->Plan();
            if (theGroup->GetNumUnits() > 0)
                thePlayer->PlayAcknowledgement(theGroup->GetUnit(gPhysics->GetRandom(0L, (long)theGroup->GetNumUnits() - 1)));
            EESendGroupCommand(theGroup, NULL, thePlayerID, 0xb8, 0);
        } else
            theGroup->Dereference();
    }
}

// FUNCTION: EXE 0x4c2cf2
// Patrol order: a selected path point gets the target's tile as a new point; other units patrol the target's
// route (target id -1: the nearest town's patrol route); acknowledges by voice
void EEMPatrol::Execute()
{
    GE2DPoint thePoint;
    EEPlayer* thePlayer = gWorld.GetPlayerBySlot(this->GetOriginatingSlot());
    EESelectedGroup* theGroup = thePlayer->mActiveGroup;
    EEComplexUnit* theUnit = theGroup->GetFirstUnit();
    unsigned long theTargetID = this->mTargetID;
    EEComplexUnit* theTarget = dynamic_cast<EEComplexUnit*>(gWorld.GetUnit(theTargetID));
    unsigned long thePlayerID = gWorld.GetPlayerBySlot(this->GetOriginatingSlot())->mPlayerID;
    if (theUnit && this->mTargetID == -1) {
        EETown* theSite = theUnit->FindNearestTown();
        if (theSite && theSite->mPatrolGroup)
            theTarget = theSite->mPatrolGroup->GetNearest(theUnit->GetTileX(), theUnit->GetTileY());
    }
    if (theTarget && theUnit) {
        if (theUnit->mUnitClass->mUnitType == kUnitTypePathPoint) {
            EEPPatrolGroup* theUnitPatrolGroup = theUnit->mPatrolGroup;
            thePoint.SetX((float)theTarget->mTileX);
            thePoint.SetY((float)theTarget->mTileY);
            theUnitPatrolGroup->AddPoint(thePoint, thePlayer->mPlayerID);
        } else {
            EEPPatrolGroup* thePatrolGroup = theTarget->mPatrolGroup;
            for (unsigned long i = 1; i < 6; i++) {
                EEActiveGroup* theActiveGroup = new EEActiveGroup(thePlayer);
                theActiveGroup->Fill(theGroup, 0, i);
                if (theActiveGroup->GetNumUnits() > 0) {
                    thePlayer->mPendingGroups.push_back(theActiveGroup);
                    theActiveGroup->KeepMobileUnits();
                    EEUGPatrol* theGoal = new EEUGPatrol(thePatrolGroup, theTarget, true);
                    theActiveGroup->ClearGoal();
                    theActiveGroup->SetGoal(theGoal, false);
                    theActiveGroup->mAction = kActionMoveToNextPatrolPoint;
                    theActiveGroup->Plan();
                    EESendGroupCommand(theActiveGroup, NULL, thePlayerID, 0xba, 0);
                    if (theActiveGroup->GetNumUnits() > 0)
                        thePlayer->PlayAcknowledgement(theActiveGroup->GetUnit(gPhysics->GetRandom(0L, (long)theActiveGroup->GetNumUnits() - 1)));
                } else
                    theActiveGroup->Dereference();
            }
        }
    }
}
