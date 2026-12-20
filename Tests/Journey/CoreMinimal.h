#pragma once
// Standalone adapter for the value types used by the pure game rules.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#define USTRUCT()
#define GENERATED_BODY()
#define UPROPERTY()
#define UE_ARRAY_COUNT(x) std::size(x)
#define TEXT(x) x
#define MoveTemp(x) std::move(x)
using uint8=uint8_t;
using int32=int32_t;
using int64=int64_t;
using TCHAR=char;
enum class ESearchCase { CaseSensitive };
struct FString:std::string
{
    using std::string::string;
    FString(const std::string& value):std::string(value){}
    const char* operator*() const {return c_str();}
    bool Equals(const FString& other,ESearchCase) const {return *this==other;}
    bool Split(const char* separator,FString* a,FString* b) const
    {
        auto pos=find(separator);
        if(pos==npos) return false;
        *a=substr(0,pos);
        *b=substr(pos+std::strlen(separator));
        return true;
    }
    int Len() const {return int(size());}
    void Reset(){clear();}
    static FString FromInt(int n){return FString(std::to_string(n).c_str());}
    void AppendInt(int n){append(std::to_string(n));}
    void AppendChar(char c){push_back(c);}
};
class UObject;
class UWorld;
constexpr int INDEX_NONE=-1;
namespace FCString { inline auto Strcmp=std::strcmp; }
namespace FMath {
template<class T> T Clamp(T x,T a,T b){return std::clamp(x,a,b);}
template<class T> T Min(T a,T b){return std::min(a,b);}
template<class T> T Max(T a,T b){return std::max(a,b);}
}
template<class T> using TFunctionRef=std::function<T>;
template<class T> struct TArray:std::vector<T>
{
    using std::vector<T>::vector;
    int Num() const {return int(this->size());}
    bool IsEmpty() const {return this->empty();}
    bool IsValidIndex(int i) const {return i>=0 && i<Num();}
    int Add(T item){this->push_back(item);return Num()-1;}
    void RemoveAt(int i){this->erase(this->begin()+i);}
    void Reset(){this->clear();}
    void SetNumZeroed(int n){this->resize(n);}
    template<class P> int IndexOfByPredicate(P p) const {
        for(int i=0;i<Num();++i) if(p((*this)[i])) return i;
        return INDEX_NONE;
    }
    int IndexOfByKey(const T& t) const {return IndexOfByPredicate([&](auto& v){return t==v;});}
    template<class P> bool ContainsByPredicate(P p) const {return IndexOfByPredicate(p)!=INDEX_NONE;}
    template<class P> const T* FindByPredicate(P p) const {
        int i=IndexOfByPredicate(p);
        return i==INDEX_NONE ? nullptr : &(*this)[i];
    }
};
