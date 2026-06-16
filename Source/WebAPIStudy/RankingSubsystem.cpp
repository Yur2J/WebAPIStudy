// Fill out your copyright notice in the Description page of Project Settings.


#include "RankingSubsystem.h"
#include "Dom/JsonObject.h" // JSON 객체를 사용
#include "Dom/JsonValue.h" // JSON 배열 값을 사용
#include "Serialization/JsonReader.h" // JSON 문자열 읽기
#include "Serialization/JsonSerializer.h" // JSON 직렬화 역직렬화
#include "Serialization/JsonWriter.h" // JSON 문자열 쓰기

// 제이슨을 데이터 헬퍼함수 전역
static void JsonObjectToGameResult(const TSharedPtr<FJsonObject>& JsonObject, OUT FGameResult& OutResult)
{
	if (!JsonObject.IsValid())
		return;

	double IdVlaue = -1.0f;
	// { "Id" : "3" } / { "id" : "3" }
	// JsonObject 에서 숫자를 가져올떄는 무조건 더블 임
	if (JsonObject->TryGetNumberField(TEXT("Id"), IdVlaue) || JsonObject->TryGetNumberField(TEXT("id"), IdVlaue))// 키값을 넣고 뽑아준 벨류 값을 숫자값을 가져오길 시도
		OutResult.Id = static_cast<int32>(IdVlaue);

	if (!JsonObject->TryGetStringField(TEXT("UserId"), OutResult.UserID))
		JsonObject->TryGetStringField(TEXT("userId"), OutResult.UserID);

	if (!JsonObject->TryGetStringField(TEXT("UserName"), OutResult.UserName))
		JsonObject->TryGetStringField(TEXT("userName"), OutResult.UserName);

	if (!JsonObject->TryGetStringField(TEXT("UserEmail"), OutResult.UserEmail))
		JsonObject->TryGetStringField(TEXT("userEmail"), OutResult.UserEmail);

	double ScoreVlaue = -1.0f;

	if (!JsonObject->TryGetNumberField(TEXT("Score"), ScoreVlaue) || JsonObject->TryGetNumberField(TEXT("score"), ScoreVlaue))
		OutResult.Score = static_cast<int32>(ScoreVlaue);

	if (!JsonObject->TryGetStringField(TEXT("Date"), OutResult.Date))
		JsonObject->TryGetStringField(TEXT("date"), OutResult.Date);
}

// FGameResult 구조체를 JSON 문자열로 변환하는 함수
static FString MakeJsonFromGameResult(const FGameResult& Result)
{
	// 제이슨 오브젝트 생성 (데이터)
	TSharedPtr<FJsonObject> JsonObject = MakeShareable(new FJsonObject);

	// 데이터에 값 쓰기
	JsonObject->SetNumberField(TEXT("id"), Result.Id); // Json 키넣고 벨류값 넣어주기
	JsonObject->SetStringField(TEXT("useId"), Result.UserID);
	JsonObject->SetStringField(TEXT("useName"), Result.UserName);
	JsonObject->SetStringField(TEXT("useEmail"), Result.UserEmail);
	JsonObject->SetNumberField(TEXT("score"), Result.Score);
	JsonObject->SetStringField(TEXT("date"), Result.Date);

	// 제이슨 오브젝트를 제이슨 문자열로 치환
	FString JsonString; // 완성된 제이슨 문자열 저장

	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString); // FString에 Json을 쓰는 Writer 객체 생성

	FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer); // JSon 객체를 문자열로 치환

	return JsonString;
}

void URankingSubsystem::AddGameResult(FGameResult NewResult)
{
	if (NewResult.Date.IsEmpty())
		NewResult.Date = FDateTime::UtcNow().ToIso8601(); // 국제 표준시로 시간 기록하기 (2026-06-12T10:00:00Z 형식) 

	FString JsonBody = MakeJsonFromGameResult(NewResult);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest(); // HTTP 요청 객체를 생성하는것

	// HTTP 요청 객체 설정
	Request->SetURL(BaseUrl); // 연결할 엔드포인트 
	Request->SetVerb(TEXT("POST")); // 어떤 방식의 요청인지
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json")); // 서버에 제이슨 형태로 데이터를 보낼꺼라는 힌트
	Request->SetContentAsString(JsonBody); // 바디에 JSON문자열 넣기

	// HTTP 요청 실행후 완료시 실행할 콜백(바인딩) 설정
	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnAddGameResultResponse); // HTTP 응답에 대한 콜백

	// HTTP 요청 실행
	Request->ProcessRequest(); // HTTP 요청 샌드
}

void URankingSubsystem::GetGameResults()
{
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();

	Request->SetURL(BaseUrl); // 연결할 엔드포인트 
	Request->SetVerb(TEXT("GET")); // 어떤 방식의 요청인지
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json")); // 서버에 제이슨 형태로 데이터를 보낼꺼라는 힌트

	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnGetGameResultsResponse); // HTTP 응답에 대한 콜백

	Request->ProcessRequest();
}

void URankingSubsystem::GetGameResult(int32 TargetId)
{
	FString Url = BaseUrl + TEXT("/") + FString::FromInt(TargetId);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();

	Request->SetURL(Url); // 연결할 엔드포인트 
	Request->SetVerb(TEXT("GET")); // 어떤 방식의 요청인지
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json")); // 서버에 제이슨 형태로 데이터를 보낼꺼라는 힌트

	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnGetSingleGameResultResponse); // HTTP 응답에 대한 콜백

	Request->ProcessRequest();
}

void URankingSubsystem::UpdateGameResult(FGameResult TargetResult)
{
	if (TargetResult.Date.IsEmpty())
		TargetResult.Date = FDateTime::UtcNow().ToIso8601(); // 국제 표준시로 시간 기록하기 (2026-06-12T10:00:00Z 형식) 

	FString JsonBody = MakeJsonFromGameResult(TargetResult);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest(); // HTTP 요청 객체를 생성하는것

	// HTTP 요청 객체 설정
	Request->SetURL(BaseUrl); // 연결할 엔드포인트 
	Request->SetVerb(TEXT("PUT")); // 어떤 방식의 요청인지
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json")); // 서버에 제이슨 형태로 데이터를 보낼꺼라는 힌트
	Request->SetContentAsString(JsonBody); // 바디에 JSON문자열 넣기

	// HTTP 요청 실행후 완료시 실행할 콜백(바인딩) 설정
	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnUpdateGameResultResponse); // HTTP 응답에 대한 콜백

	// HTTP 요청 실행
	Request->ProcessRequest(); // HTTP 요청 샌드
}

void URankingSubsystem::DeleteGameResult(int32 TargetId)
{
	FString Url = BaseUrl + TEXT("/") + FString::FromInt(TargetId);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();

	Request->SetURL(Url); // 연결할 엔드포인트 
	Request->SetVerb(TEXT("DELETE")); // 어떤 방식의 요청인지
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json")); // 서버에 제이슨 형태로 데이터를 보낼꺼라는 힌트

	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnDeleteGameResultResponse); // HTTP 응답에 대한 콜백

	Request->ProcessRequest();
}

// Http 응답이 끝난 이후 실행되는 함수
void URankingSubsystem::OnAddGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnActionCompleted.Broadcast(false); // HTTP 통신이 실패했어
		return;
	}

	FString ResponseString = Response->GetContentAsString(); // 서버 응답 문자열 가져오기

	bool bSuccess = ResponseString.Equals(TEXT("true"), ESearchCase::IgnoreCase); // 서버에 응답이 true 인지 확인합니다.

	OnActionCompleted.Broadcast(true); // HTTP 통신 성공
}

void URankingSubsystem::OnGetGameResultsResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	TArray<FGameResult> RankingList; // JSON을 데이터로 저장할 변수

	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnGetRankingCompleted.Broadcast(RankingList); // HTTP 통신이 실패했어
		return;
	}

	FString ResponseString = Response->GetContentAsString();

	TArray<TSharedPtr<FJsonValue>> JsonArray; // JSON 배열을 저장할 변수
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseString); // 제이슨 문자열 읽는 객체 생성

	bool bParseSuccess = FJsonSerializer::Deserialize(Reader, JsonArray); // JSON 배열로 파씽하기

	if (!bParseSuccess)
	{
		OnGetRankingCompleted.Broadcast(RankingList); // 실패했으면 빈 배열 넣기
		return;
	}

	for (TSharedPtr<FJsonValue> JsonValue : JsonArray) // JSON 배열에서 아이템 하나씩 꺼내오기
	{
		TSharedPtr<FJsonObject> JsonObject = JsonValue->AsObject(); // JSON 배열내 아이템을 JSON 객체로 변환

		FGameResult Result;

		JsonObjectToGameResult(JsonObject, Result);

		RankingList.Add(Result);
	}

	OnGetRankingCompleted.Broadcast(RankingList);
}

void URankingSubsystem::OnGetSingleGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	FGameResult Result;

	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnGetSingleRankingCompleted.Broadcast(false, Result); // HTTP 통신이 실패했어
		return;
	}


	FString ResponseString = Response->GetContentAsString();

	if (ResponseString.IsEmpty() || ResponseString.Equals(TEXT("null"), ESearchCase::IgnoreCase)) // 응답이 비엇거나 null 이 반환될경우
	{
		OnGetSingleRankingCompleted.Broadcast(false, Result);
		return;
	}

	TSharedPtr<FJsonObject> JsonObject;

	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseString); // 제이슨 문자열 읽는 객체 생성

	bool bParseSuccess = FJsonSerializer::Deserialize(Reader, JsonObject); // JSON 배열로 파씽하기

	if (!bParseSuccess)
	{
		OnGetSingleRankingCompleted.Broadcast(false, Result); // 실패했으면 빈 배열 넣기
		return;
	}

	JsonObjectToGameResult(JsonObject, Result);

	OnGetSingleRankingCompleted.Broadcast(true, Result);
}

void URankingSubsystem::OnUpdateGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnActionCompleted.Broadcast(false); // HTTP 통신이 실패했어
		return;
	}

	FString ResponseString = Response->GetContentAsString(); // 서버 응답 문자열 가져오기

	bool bSuccess = ResponseString.Equals(TEXT("true"), ESearchCase::IgnoreCase); // 서버에 응답이 true 인지 확인합니다.

	OnActionCompleted.Broadcast(true); // HTTP 통신 성공
}

void URankingSubsystem::OnDeleteGameResultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnActionCompleted.Broadcast(false); // HTTP 통신이 실패했어
		return;
	}

	FString ResponseString = Response->GetContentAsString(); // 서버 응답 문자열 가져오기

	bool bSuccess = ResponseString.Equals(TEXT("true"), ESearchCase::IgnoreCase); // 서버에 응답이 true 인지 확인합니다.

	OnActionCompleted.Broadcast(true); // HTTP 통신 성공
}