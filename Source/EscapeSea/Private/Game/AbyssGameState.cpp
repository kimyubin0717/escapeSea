


#include "Game/AbyssGameMode.h"

void AAbyssGameMode::SetActivity(EAbyssActivity NewActivity,int32 Site,int32 Step)
{
    ActivityState=NewActivity; ActivitySiteIndex=Site; EscapeStepIndex=Step;
}

void AAbyssGameMode::SetHasStarted(bool bStarted)
{
    if(!bStarted) RunState=EAbyssRun::NotStarted;
    else if(RunState==EAbyssRun::NotStarted) RunState=EAbyssRun::Active;
}

void AAbyssGameMode::SetEnded(bool bEndedNow)
{
    if(bEndedNow) RunState=EAbyssRun::Ended;
    else if(RunState==EAbyssRun::Ended) RunState=EAbyssRun::Active;
}

void AAbyssGameMode::SetMenuOpen(bool bOpen)
{
    if(bOpen) { if(ScreenState!=EAbyssScreen::PauseMenu) ScreenState=EAbyssScreen::Menu; }
    else if(IsMenuOpen()) ScreenState=EAbyssScreen::Game;
}

void AAbyssGameMode::SetPauseMenu(bool bPause)
{
    if(bPause) ScreenState=EAbyssScreen::PauseMenu;
    else if(ScreenState==EAbyssScreen::PauseMenu) ScreenState=EAbyssScreen::Menu;
}

void AAbyssGameMode::SetInventoryOpen(bool bOpen)
{
    if(bOpen) { if(!IsMenuOpen()) ScreenState=EAbyssScreen::Inventory; }
    else if(ScreenState==EAbyssScreen::Inventory) ScreenState=EAbyssScreen::Game;
}

void AAbyssGameMode::SetDiverHidden(bool bHide)
{
    if(bHide) { if(ActivityState!=EAbyssActivity::Escaping) SetActivity(EAbyssActivity::Hidden); }
    else if(ActivityState==EAbyssActivity::Hidden) SetActivity(EAbyssActivity::Free);
}

void AAbyssGameMode::SetSalvageSite(int32 Site)
{
    if(Site==INDEX_NONE) { if(ActivityState==EAbyssActivity::Salvaging) SetActivity(EAbyssActivity::Free); }
    else if(ActivityState!=EAbyssActivity::Escaping) SetActivity(EAbyssActivity::Salvaging,Site);
}

void AAbyssGameMode::SetRepairSite(int32 Site)
{
    if(Site==INDEX_NONE) { if(ActivityState==EAbyssActivity::Repairing) SetActivity(EAbyssActivity::Free); }
    else if(ActivityState!=EAbyssActivity::Escaping) SetActivity(EAbyssActivity::Repairing,Site);
}

void AAbyssGameMode::SetEscapePhase(int32 Phase)
{
    if(Phase<=0) { if(ActivityState==EAbyssActivity::Escaping) SetActivity(EAbyssActivity::Free); }
    else SetActivity(EAbyssActivity::Escaping,INDEX_NONE,Phase);
}
