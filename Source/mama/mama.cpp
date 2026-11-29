#include "mama.h"
#include "Modules/ModuleManager.h"
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
#include "MoviePlayer.h"
#include "UI/AbyssLoadingScreen.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
// [AI] 끝

#if WITH_EDITOR
#include "Misc/CoreDelegates.h"
#include "ShaderCompiler.h"
#endif

class FMamaModule : public FDefaultGameModuleImpl
{
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    FDelegateHandle LoadingHandle;
    void PrepareLoadingScreen()
    {
        FLoadingScreenAttributes Attributes;
        Attributes.bAutoCompleteWhenLoadingCompletes=true;
        Attributes.bMoviesAreSkippable=false;
        Attributes.MinimumLoadingScreenDisplayTime=0;
        Attributes.WidgetLoadingScreen=AbyssLoading::MakeScreen(FText::FromString(TEXT("침수 도시를 불러오는 중입니다")));
        GetMoviePlayer()->SetupLoadingScreen(Attributes);
    }
// [AI] 끝
#if WITH_EDITOR
    FDelegateHandle ExitHandle;
#endif

    void StartupModule() override
    {
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
        if(!IsRunningCommandlet() && !IsRunningDedicatedServer() && !FParse::Param(FCommandLine::Get(),TEXT("nullrhi")) && IsMoviePlayerEnabled())
            LoadingHandle=GetMoviePlayer()->OnPrepareLoadingScreen().AddRaw(this,&FMamaModule::PrepareLoadingScreen);
// [AI] 끝
#if WITH_EDITOR
        ExitHandle = FCoreDelegates::OnEnginePreExit.AddLambda([]
        {
            // Editor and standalone preview share the shader compiler until engine teardown.
            if (GShaderCompilingManager)
                GShaderCompilingManager->FinishAllCompilation();
        });
#endif
    }

    void ShutdownModule() override
    {
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
        if(LoadingHandle.IsValid() && GetMoviePlayer())GetMoviePlayer()->OnPrepareLoadingScreen().Remove(LoadingHandle);
// [AI] 끝
#if WITH_EDITOR
        FCoreDelegates::OnEnginePreExit.Remove(ExitHandle);
#endif
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMamaModule, mama, "mama");
