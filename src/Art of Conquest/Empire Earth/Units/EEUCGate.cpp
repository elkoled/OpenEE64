// Art of Conquest's functions of Empire Earth/Units/EEUCGate.cpp (tools/game_switch.py): The gate's unit class as Art
// of Conquest has it: a gate is built only where it fits, with the space gate's energy wall
#include <windows.h>
#include <stdio.h>
#include <typeinfo>
#include <algorithm>
#include <functional>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DPolygon.h"
#include "lle/GESurface.h"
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
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/Input System.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"

#include "ee/EmpireEarth.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEUIManager.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"

long EETurnGatePart(GETransformation& ioTransformation, long inDirection, long inIndex);
void EEGetWallGateTiles(const U2DPoint<long>& inTile, long inDirection, std::vector<U2DPoint<long> >& outTiles);
bool EEDoesWallGateFit(const EETileCoordinate& inTile, long inDirection, unsigned long inUnitType,
                std::vector<EEUnit*>& outUnits);
bool EEAreTilesLevel(std::vector<U2DPoint<long> >& inTiles);
// 0x24c433: the units on inTiles (EECPWallManager.cpp declares it the same way)
long EEGetUnitsOn(std::vector<U2DPoint<long> >& inTiles, std::vector<EEUnit*>& outUnits);
// 0x24f8f9: after a gate is built for the current player (the new gate's piece 2) (provisional name)
void EECreateSpaceGateEnergyWall(EEComplexUnit* inGate);

// FUNCTION: EXE 0x61080d
// Turns the five wall pieces across a tile into a closed gate of the technology's class for a player (EEMBuildGate's
// work): weakest wall's health, posts on the lower ground; adds the energy wall once space gates are available
// port: theRatio, theZ are doubles: the original keeps them on the x87 stack, unrounded
void EEBuildGate(EETileCoordinate& inTile, long inPlayer, long inTechnology, long inDirection)
{
    std::vector<U2DPoint<long> > theTiles;
    std::vector<EEUnit*> theUnits;
    std::vector<EEUnit*> theWalls;
    std::vector<EEUnit*> theGate;
    GE3DPoint thePost4;
    U2DPoint<long> theTile;
    EEPlayer* thePlayer = ::gWorld.mPlayers[inPlayer];
    GE3DPoint thePost0;
    float theHealth = 1.0f;
    EEUnitClass* theClass = gUnitClassTable[thePlayer->mTechnologies->Get(inTechnology)->mData->mUnitClass];
    theTile.mX = inTile.mX;
    theTile.mY = inTile.mY;
    EEGetWallGateTiles(theTile, inDirection, theTiles);
    EEGetUnitsOn(theTiles, theUnits);
    for (unsigned long i = 0; i < theUnits.size(); i++) {
        if (theUnits[i]->GetUnitClass()->mIsWall)
            theWalls.push_back(theUnits[i]);
    }
    std::vector<EEUnit*> theSide;
    if (theWalls.size() < 5 || !EEDoesWallGateFit(inTile, inDirection, theWalls[0]->GetUnitClass()->GetUnitType(), theSide))
        return;
    long j;
    std::vector<EEUnit*>::iterator it;
    for (j = 0, it = theWalls.begin(); j <= 4; j++, it++) {
        if (it == theWalls.end())
            break;
        double theRatio = (float)(*it)->mHitPoints / (*it)->mStats->mMaxHitPoints;
        if (theHealth >= theRatio)
            theHealth = theRatio;
        long thePlayerID = thePlayer->GetPlayerID();
        EEComplexUnit* thePiece = EEReplaceUnit((EEComplexUnit*)*it, thePlayerID, theClass);
        GETransformation theTransformation(false);
        theTransformation = thePiece->mPhysicalModel.GetLocation();
        long theAction = EETurnGatePart(theTransformation, inDirection, j);
        thePiece->SetTransformation(theTransformation, true);
        thePiece->SetAnimation(theAction, -1, 0);
        thePiece->SetGateDirection(inDirection);
        theGate.push_back(thePiece);
    }
    if (theGate.size() < 5)
        return;
    theGate[4]->mComplexUnit->GetPosition(thePost4);
    theGate[0]->GetComplexUnit()->GetPosition(thePost0);
    double theZ = min(::gWorld.GetMap()->mTerrainMesh.GetMeshZ(thePost4.GetX(), thePost4.GetY()),
                     ::gWorld.GetMap()->mTerrainMesh.GetMeshZ(thePost0.GetX(), thePost0.GetY()));
    thePost4.SetZ(theZ);
    thePost0.SetZ(theZ);
    theGate[4]->GetComplexUnit()->SetLocation(thePost4, true);
    theGate[0]->GetComplexUnit()->SetLocation(thePost0, true);
    theGate[4]->GetComplexUnit()->LinkPart(theGate[0]->GetComplexUnit());
    theGate[0]->GetComplexUnit()->LinkPart(theGate[3]->GetComplexUnit());
    theGate[3]->GetComplexUnit()->LinkPart(theGate[1]->GetComplexUnit());
    theGate[1]->GetComplexUnit()->LinkPart(theGate[2]->GetComplexUnit());
    theGate[4]->GetComplexUnit()->StartAction(kActionIdle);
    theGate[0]->GetComplexUnit()->StartAction(kActionIdle);
    theGate[3]->GetComplexUnit()->StartAction(kActionClosed);
    theGate[1]->GetComplexUnit()->StartAction(kActionClosed);
    theGate[2]->mComplexUnit->StartAction(kActionClosed);
    theGate[2]->SetHitPoints(UMFloatToLong(theGate[2]->GetStats()->mMaxHitPoints * theHealth));
    if (gUIManager->mInScenarioEditor && !gGameScreenActive) {
        ::gWorld.FlushQueuedPlacements();
        thePlayer->AddPendingUnits(0, true);
        thePlayer->RemoveKilledUnits();
    }
    if (thePlayer->mTechnologies->Get(kTechGateSpace)->GetIsAvailable() && theClass->GetUnitType() != kUnitTypeGatePalisades)
        EECreateSpaceGateEnergyWall(dynamic_cast<EEComplexUnit*>(theGate[2]));
}
