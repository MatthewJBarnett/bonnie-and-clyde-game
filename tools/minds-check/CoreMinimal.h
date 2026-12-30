// The few engine types BCMindCore uses, just enough to run it without Unreal. Not a model of the engine: only for tools/minds-check.sh.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <strings.h>
#include <unordered_map>
#include <vector>
using int32 = int32_t; using uint32 = uint32_t; using uint8 = uint8_t; using int64 = int64_t; using TCHAR = char;
#define TEXT(X) X
#define BCAI_API
#define MAX_int32 0x7fffffff
#define INDEX_NONE (-1)
template <class T> std::remove_reference_t<T>&& MoveTemp(T&& X) { return static_cast<std::remove_reference_t<T>&&>(X); }
namespace ESearchCase { enum Type { CaseSensitive, IgnoreCase }; }
template <class T> using TFunction = std::function<T>;
template <class T> struct TUniquePtr : std::unique_ptr<T> { using std::unique_ptr<T>::unique_ptr; T* Get() const { return this->get(); } };
template <class T> TUniquePtr<T> MakeUnique() { return TUniquePtr<T>(new T()); }
template <class T> struct TArray
{
	std::vector<T> V;
	TArray() = default;
	TArray(std::initializer_list<T> L) : V(L) {}
	int32 Num() const { return static_cast<int32>(V.size()); }
	T& operator[](int32 I) { if (I < 0 || I >= Num()) { std::fprintf(stderr, "index %d of %d\n", I, Num()); std::abort(); } return V[I]; }
	const T& operator[](int32 I) const { return const_cast<TArray*>(this)->operator[](I); }
	bool IsValidIndex(int32 I) const { return I >= 0 && I < Num(); }
	int32 Add(const T& X) { V.push_back(X); return Num() - 1; }
	int32 Add(T&& X) { V.push_back(std::move(X)); return Num() - 1; }
	T& Add_GetRef(T&& X) { V.push_back(std::move(X)); return V.back(); }
	T& AddDefaulted_GetRef() { V.emplace_back(); return V.back(); }
	void Append(const TArray& O) { V.insert(V.end(), O.V.begin(), O.V.end()); }
	void Insert(const T& X, int32 I) { V.insert(V.begin() + I, X); }
	void RemoveAt(int32 I) { (*this)[I]; V.erase(V.begin() + I); }
	template <class P> int32 RemoveAll(P Pred) { const size_t N = V.size(); V.erase(std::remove_if(V.begin(), V.end(), Pred), V.end()); return static_cast<int32>(N - V.size()); }
	int32 Remove(const T& X) { return RemoveAll([&X](const T& Y) { return Y == X; }); }
	bool Contains(const T& X) const { return std::find(V.begin(), V.end(), X) != V.end(); }
	template <class P> T* FindByPredicate(P Pred) { for (T& X : V) if (Pred(X)) return &X; return nullptr; }
	template <class P> const T* FindByPredicate(P Pred) const { for (const T& X : V) if (Pred(X)) return &X; return nullptr; }
	template <class P> bool ContainsByPredicate(P Pred) const { return FindByPredicate(Pred) != nullptr; }
	template <class P> int32 IndexOfByPredicate(P Pred) const { for (int32 I = 0; I < Num(); ++I) if (Pred(V[I])) return I; return -1; }
	void Reset() { V.clear(); }
	void SetNum(int32 N) { V.resize(N); }
	void Init(const T& X, int32 N) { V.assign(N, X); }
	T& Last() { return V.back(); }
	const T& Last() const { return V.back(); }
	auto begin() { return V.begin(); } auto end() { return V.end(); } auto begin() const { return V.begin(); } auto end() const { return V.end(); }
};
struct FString
{
	std::string S;
	FString() = default;
	FString(const char* X) : S(X) {}
	const char* operator*() const { return S.c_str(); }
	bool StartsWith(const char* X) const { return strncasecmp(S.c_str(), X, std::strlen(X)) == 0; }
	int32 Len() const { return static_cast<int32>(S.size()); }
	bool IsEmpty() const { return S.empty(); }
	char operator[](int32 I) const { return S[I]; }
	FString Mid(int32 A, int32 N = MAX_int32) const { FString R; if (A < Len()) R.S = S.substr(A, N); return R; }
	FString Left(int32 N) const { return Mid(0, N); }
	FString ToLower() const { FString R = *this; for (char& C : R.S) C = static_cast<char>(tolower(C)); return R; }
	FString ToUpper() const { FString R = *this; for (char& C : R.S) C = static_cast<char>(toupper(C)); return R; }
	bool IsNumeric() const { if (S.empty()) return false; for (const char C : S) if (!isdigit(C) && C != '-' && C != '.') return false; return true; }
	FString Replace(const char* From, const char* To, ESearchCase::Type Case = ESearchCase::IgnoreCase) const
	{
		FString R; const size_t N = std::strlen(From);
		for (size_t I = 0; I < S.size();) { if (S.size() - I >= N && (Case == ESearchCase::IgnoreCase ? strncasecmp(&S[I], From, N) : strncmp(&S[I], From, N)) == 0) { R.S += To; I += N; } else R.S += S[I++]; }
		return R;
	}
	int32 ParseIntoArray(TArray<FString>& Out, const char* By, bool bCull = true) const
	{
		Out.Reset(); size_t A = 0; const size_t N = std::strlen(By);
		for (;;) { const size_t B = S.find(By, A); FString X; X.S = S.substr(A, B == std::string::npos ? B : B - A); if (!bCull || !X.IsEmpty()) Out.Add(X); if (B == std::string::npos) break; A = B + N; }
		return Out.Num();
	}
	static FString Printf(const char* F, ...) { char B[4096]; va_list L; va_start(L, F); std::vsnprintf(B, sizeof B, F, L); va_end(L); return FString(B); }
	static FString FromInt(int32 X) { return Printf("%d", X); }
	FString& operator+=(const FString& O) { S += O.S; return *this; }
	friend FString operator+(FString A, const FString& B) { A.S += B.S; return A; }
	friend FString operator+(FString A, const char* B) { A.S += B; return A; }
	friend FString operator+(const char* A, const FString& B) { return FString(A) + B; }
	friend bool operator==(const FString& A, const char* B) { return strcasecmp(*A, B) == 0; }
	friend bool operator==(const FString& A, const FString& B) { return strcasecmp(*A, *B) == 0; }
};
struct FName
{
	int32 I = 0;
	static std::vector<std::string>& Pool() { static std::vector<std::string> P{""}; return P; }
	FName() = default;
	FName(const char* X) { static std::unordered_map<std::string, int32> M; if (!*X || !strcasecmp(X, "None")) return; std::string L(X); for (char& C : L) C = static_cast<char>(tolower(C)); auto F = M.find(L); if (F == M.end()) { Pool().push_back(X); F = M.emplace(L, static_cast<int32>(Pool().size()) - 1).first; } I = F->second; }
	bool IsNone() const { return I == 0; }
	FString ToString() const { return I ? FString(Pool()[I].c_str()) : FString("None"); }
	friend bool operator==(FName A, FName B) { return A.I == B.I; }
	friend bool operator!=(FName A, FName B) { return A.I != B.I; }
	friend bool operator==(FName A, const char* B) { return !strcasecmp(Pool()[A.I].c_str(), B); }
	friend bool operator!=(FName A, const char* B) { return !(A == B); }
};
constexpr int NAME_None_ = 0;
#define NAME_None FName()
template <class K, class T> struct TMap
{
	std::vector<std::pair<K, T>> V;
	T* Find(const K& X) { for (auto& P : V) if (P.first == X) return &P.second; return nullptr; }
	const T* Find(const K& X) const { return const_cast<TMap*>(this)->Find(X); }
	T& Add(const K& X, const T& Y) { if (T* F = Find(X)) { *F = Y; return *F; } V.emplace_back(X, Y); return V.back().second; }
	T& FindOrAdd(const K& X) { if (T* F = Find(X)) return *F; V.emplace_back(X, T()); return V.back().second; }
	void Reset() { V.clear(); }
};
struct FMath
{
	template <class T> static T Min(T A, T B) { return A < B ? A : B; }
	template <class T> static T Max(T A, T B) { return A > B ? A : B; }
	template <class T> static T Abs(T A) { return A < 0 ? -A : A; }
	static double Sqrt(double X) { return std::sqrt(X); }
	static double FloorToDouble(double X) { return std::floor(X); }
	static double CeilToDouble(double X) { return std::ceil(X); }
};
struct FCString { static int32 Strcmp(const char* A, const char* B) { return std::strcmp(A, B); } static int32 Atoi(const char* X) { return std::atoi(X); } static double Atod(const char* X) { return std::atof(X); } static int64 Strtoi64(const char* X, char** E, int32 B) { return std::strtoll(X, E, B); } };
