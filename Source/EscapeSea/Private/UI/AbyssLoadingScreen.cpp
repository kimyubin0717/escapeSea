// AI 시작
// 역할 — 언리얼 시작 시 로딩 화면을 만든다.

#include "UI/AbyssLoadingScreen.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SThrobber.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> AbyssLoading::MakeScreen(const FText& Status)
{
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.006f,.025f,.035f,1))
        .HAlign(HAlign_Center).VAlign(VAlign_Center)
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,24,24)
            [SNew(STextBlock).Text(FText::FromString(TEXT("Escape Sea"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",36)).ColorAndOpacity(FLinearColor(.6f,.9f,.86f))]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,24)
            [SNew(SCircularThrobber)]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [SNew(STextBlock).Text(Status).Font(FCoreStyle::GetDefaultFontStyle("Regular",20)).ColorAndOpacity(FLinearColor(.72f,.84f,.85f))]
        ];
}
// AI 끝

