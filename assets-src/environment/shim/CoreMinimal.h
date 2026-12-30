// Stand-in for a few engine types, to test pure maths without Unreal.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#define BCENVIRONMENT_API
#define TEXT(x) x
#define check(x)
typedef uint32_t uint32; typedef int32_t int32; typedef uint8_t uint8; typedef uint64_t uint64; typedef int64_t int64;
#define INDEX_NONE -1
struct FVector { double X,Y,Z; FVector():X(0),Y(0),Z(0){} FVector(double a,double b,double c):X(a),Y(b),Z(c){} FVector operator-()const{return FVector(-X,-Y,-Z);} static const FVector UpVector,DownVector,ZeroVector,ForwardVector; };
inline const FVector FVector::UpVector(0,0,1); inline const FVector FVector::DownVector(0,0,-1); inline const FVector FVector::ZeroVector(0,0,0); inline const FVector FVector::ForwardVector(1,0,0);
struct FVector2D { double X=0,Y=0; FVector2D(){} FVector2D(double a,double b):X(a),Y(b){} };
struct FMath { static double Sin(double a){return std::sin(a);} static double Cos(double a){return std::cos(a);} static double Tan(double a){return std::tan(a);} static double Asin(double a){return std::asin(a);} static double Acos(double a){return std::acos(a);} static double Atan2(double a,double b){return std::atan2(a,b);} static double Fmod(double a,double b){return std::fmod(a,b);} static double Sqrt(double a){return std::sqrt(a);} static double Exp(double a){return std::exp(a);} static double Pow(double a,double b){return std::pow(a,b);} static double DegreesToRadians(double a){return a*M_PI/180;} static double RadiansToDegrees(double a){return a*180/M_PI;} static double FloorToDouble(double a){return std::floor(a);} static int32 FloorToInt32(double a){return (int32)std::floor(a);} static int32 CeilToInt32(double a){return (int32)std::ceil(a);}
 template<class T> static T Clamp(T v,T a,T b){return v<a?a:v>b?b:v;} template<class T> static T Max(T a,T b){return a>b?a:b;} template<class T> static T Min(T a,T b){return a<b?a:b;} template<class T> static T Abs(T a){return a<0?-a:a;} template<class T,class U> static T Lerp(T a,T b,U t){return (T)(a+(b-a)*t);} static double Square(double a){return a*a;} };
#define UE_DOUBLE_TWO_PI 6.283185307179586
struct FTimespan { double D; double GetTotalDays()const{return D;} };
struct FDateTime { double D; int Y,Mo; FDateTime(int y,int m,int d,int h=0,int mi=0,int s=0):Y(y),Mo(m){ int a=(14-m)/12; int64 yy=y+4800-a, mm=m+12*a-3; D=(double)(d+(153*mm+2)/5+365*yy+yy/4-yy/100+yy/400-32045)+(h+mi/60.0+s/3600.0)/24; } FTimespan operator-(const FDateTime&o)const{return {D-o.D};} int GetMonth()const{return Mo;} int GetYear()const{return Y;} };
struct FMatrix { FVector R[4]; FMatrix(FVector a,FVector b,FVector c,FVector d){R[0]=a;R[1]=b;R[2]=c;R[3]=d;} };
struct FQuat { FMatrix M; FQuat(const FMatrix&m):M(m){} FQuat GetNormalized()const{return *this;} };
template<class T> struct TArray { std::vector<T> V; int32 Num()const{return (int32)V.size();} void Reset(){V.clear();} int32 Add(const T&t){V.push_back(t);return Num()-1;} T& AddDefaulted_GetRef(){V.emplace_back();return V.back();} T& operator[](int32 i){return V[i];} const T& operator[](int32 i)const{return V[i];} T* begin(){return V.data();} T* end(){return V.data()+V.size();} const T* begin()const{return V.data();} const T* end()const{return V.data()+V.size();} };
