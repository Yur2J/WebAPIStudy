// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Http.h"
#include "RankingSubsystem.generated.h"


// 세덩이로 나눠서 헤더를 만들거다
// 1. 모델 (구조체)
USTRUCT(BlueprintType)
struct FGameResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    int32 Id = 0;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    FString    UserID;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    FString    UserName;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    FString    UserEmail;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    int32 Score = 0;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    FString Date;
};

// 2. 콜백 (델리게이트) HTTP-> 요청 -> 응답 델리게이트 -> 함수 => 델리게이트 (함수, 함수, 함수)
// ADD/UPDATE/DELETE 결과용 델리게이트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActionSuccessSignature, bool, bSuccess);
// 전체 랭킹 조회 결과용 델리게이트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGetRankingSignature, const TArray<FGameResult>&, RankingList);
// 단일 랭킹 조회 결과용 델리게이트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGetSingleRankingSignature, bool, bSuccess, const FGameResult&, SingleRanking);

// 3. 클래스 구현
UCLASS()
class WEBAPISTUDY_API URankingSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    // POST 
    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void AddGameResult(FGameResult NewResult);

    // GET
    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void GetGameResults();

    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void GetGameResult(int32 targetId);

    // PUT
    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void UpdateGameResult(FGameResult TargetResult);

    // DELETE
    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void DeleteGameResult(int32 targetId);

public:
    // ADD 사용할 델리게이트
    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnActionSuccessSignature OnAddCompleted;
    // UPDATE 사용할 델리게이트
    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnActionSuccessSignature OnUpdateCompleted;
    // DELETE 사용할 델리게이트
    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnActionSuccessSignature OnDeleteCompleted;
    // 전체 조회 사용할 델리게이트
    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnGetRankingSignature OnGetRankingCompleted;
    // 단일 조회 사용할 델리게이트
    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnGetSingleRankingSignature OnGetSingleRankingCompleted;

private:
    // ASP.NET WebAPI 주소
    FString BaseUrl = TEXT("http://localhost:9999/api/ranking");

private:
    // FHttpRequestPtr => 우리가 요청을 보낸 정보
    // FHttpResponsePtr => 응답에 대한 결과값
    // bool => 서버랑 연결 성공여부, 얘는 말그대로 연결이 됬는지 안됬는지 그 여부만 알려줌

    // POST 응답 처리
    void OnAddGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

    // GET 전체조회 응답 처리
    void OnGetGameResultsResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

    // GET 딘일조회 응답 처리
    void OnGetSingleGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

    // PUT 응답 처리
    void OnUpdateGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

    // DELETE 응답 처리
    void OnDeleteGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

    // 진짜 진짜 간소회된 내용
    // 에러메시지처리, 파싱헬퍼, URL헬퍼, 모델 분리
    // 플러그인 까보는것 권장
};