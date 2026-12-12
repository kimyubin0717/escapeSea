
#include "LegacyActors.h"
#include "Modules/ModuleManager.h"
#include "MoviePlayer.h"
#include "UI/AbyssLoadingScreen.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if WITH_EDITOR
#include "Misc/CoreDelegates.h"
#include "ShaderCompiler.h"
#endif

class FMamaModule : public FDefaultGameModuleImpl
{
    FDelegateHandle LoadingHandle;
    void PrepareLoadingScreen()
    {
        FLoadingScreenAttributes Attributes;
        Attributes.bAutoCompleteWhenLoadingCompletes= true;
        Attributes.bMoviesAreSkippable = false;
        Attributes.MinimumLoadingScreenDisplayTime = 0;
        Attributes.WidgetLoadingScreen=AbyssLoading::MakeScreen(FText::FromString(TEXT("침수 도시를 불러오는 중입니다")));
        GetMoviePlayer()->SetupLoadingScreen(Attributes);
    }
#if WITH_EDITOR
    FDelegateHandle ExitHandle;
#endif

    void StartupModule() override
    {
        if(!IsRunningCommandlet() && !IsRunningDedicatedServer() && !FParse::Param(FCommandLine::Get(),TEXT("nullrhi")) && IsMoviePlayerEnabled())
            LoadingHandle=GetMoviePlayer()->OnPrepareLoadingScreen().AddRaw(this,&FMamaModule::PrepareLoadingScreen);
#if WITH_EDITOR
        ExitHandle = FCoreDelegates::OnEnginePreExit.AddLambda([]
        {

            if (GShaderCompilingManager)
                GShaderCompilingManager->FinishAllCompilation();
        });
#endif
    }

    void ShutdownModule() override
    {
        if(LoadingHandle.IsValid() && GetMoviePlayer())GetMoviePlayer()->OnPrepareLoadingScreen().Remove(LoadingHandle);
#if WITH_EDITOR
        FCoreDelegates::OnEnginePreExit.Remove(ExitHandle);
#endif
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMamaModule,mama,"mama");
