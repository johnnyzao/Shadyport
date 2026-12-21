// Standalone Windows persistence regression based on the A1 disk probe.
#include "ShadyportProfile.h"
#undef TEXT
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <cassert>
#undef TEXT
#define TEXT(x) x
#define UE_LOG(...) ((void)0)
#define UE_BUILD_SHIPPING 1
#define PLATFORM_WINDOWS 1
namespace fs=std::filesystem;
FString operator/(const FString& a, const char* b){return (fs::path(*a)/b).string();}
namespace FPaths {
    FString ProjectSavedDir(){return "Saved";}
    FString ConvertRelativePathToFull(const FString& path){return fs::absolute(*path).string();}
    FString GetPath(const FString& path){return fs::path(*path).parent_path().string();}
}
struct IFileManager {
    static IFileManager& Get(){static IFileManager m; return m;}
    bool FileExists(const char* path){return fs::is_regular_file(path);}
    bool MakeDirectory(const char* path,bool){fs::create_directories(path);return fs::is_directory(path);}
    bool Delete(const char* path){return fs::remove(path);}
};
namespace FFileHelper {
    enum class EEncodingOptions {ForceUTF8WithoutBOM};
    bool LoadFileToString(FString& data,const char* path){
        std::ifstream f(path,std::ios::binary);
        if(!f) return false;
        data.assign(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());
        return true;
    }
    bool SaveStringToFile(const FString& data,const char* path,EEncodingOptions){
        std::ofstream f(path,std::ios::binary);
        f<<data; f.close(); return f.good();
    }
}

// The rules adapter uses narrow strings. Keep the wide Windows API and its sharing flags.
#define MoveFileExW(from,to,flags) MoveFileExW(fs::path(from).c_str(),fs::path(to).c_str(),flags)
#define CreateFileW(file,...) CreateFileW(fs::path(file).c_str(),__VA_ARGS__)
#include "ShadyportProfile.cpp"
#undef CreateFileW
#undef MoveFileExW

int main(){
    using namespace ShadyportProfile;
    const auto path=ProfilePath(),legacy=ProfilePath(true);
    // Refuse to touch an existing Saved directory, even if launched outside the runner.
    if(!fs::create_directory("Saved")) return 2;
    fs::create_directory("Saved/SaveGames");
    std::ofstream(*legacy)<<"100,0,0,0";
    std::ofstream("Saved/Street.ini")<<"keep";
    auto disk=[&](){FString data;assert(FFileHelper::LoadFileToString(data,*path));return data;};
    {
        FProfileDisk account;
        assert(account.Current.Credits==10000 && !fs::exists(*legacy) && fs::exists("Saved/Street.ini"));
        account.Current.Credits=7341;account.Current.bHouse=true;
#ifdef JOURNEY_TABLE_CASH
        account.Current.TableCash=2659;
#endif
        account.Current.bInBay=true;
        account.Current.Pack.Add({2,ShadyportTrade::Plate,0,false,0,1,3});
        account.Current.Pouch.Add({3,ShadyportTrade::Pills,0,false,0,1,5});
        assert(account.Write());
        const auto previous=disk();
        assert(previous==Encode(account.Current));
        {FProfileDisk second;assert(!second.Write());assert(previous==disk());}
        auto deny=CreateFileA(*path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        assert(deny!=INVALID_HANDLE_VALUE);
        account.Current.Credits=99;
        assert(!account.Write() && previous==disk());
        CloseHandle(deny);
        assert(previous==disk() && !fs::exists((*path+std::string(".tmp"))));
    }
    {
        FProfileDisk afterCrash;
        const auto& p=afterCrash.Current;
        assert(!p.bInBay && p.Pack.IsEmpty() && p.Credits==7341 && p.bHouse);
#ifdef JOURNEY_TABLE_CASH
        assert(p.TableCash==2659);
#endif
        assert(p.Pouch.Num()==1 && p.Pouch[0].Count==5 && p.Equipment.Num()==1);
        assert(Encode(p)==disk());
        std::ofstream(*path)<<"broken";
        assert(!afterCrash.Write() && disk()=="broken");
    }
    {
        FProfileDisk repaired;
        assert(disk()==Encode(Fresh()));
        repaired.Current.bHouse=false;
        repaired.Current.Stash.Add({2,ShadyportTrade::Plate,0,false,0,1,3});
        assert(!repaired.Write() && disk()==Encode(Fresh()));
    }
    {
        FProfileDisk account;
        account.Current.bInBay=true;
        account.Current.Pack.Add({2,ShadyportTrade::Plate,0,false,0,1,3});
        assert(account.Write());
        const auto locked=disk();
        auto deny=CreateFileA(*path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        assert(deny!=INVALID_HANDLE_VALUE);
        account.Current=Settle(account.Current,account.Current,EEnd::Dock);
        account.Current.Credits=10450;
        assert(!account.Write() && locked==disk());
        assert(fs::exists(*path+std::string(".pending")));
        CloseHandle(deny);
    }
    {
        FProfileDisk recovered;
        assert(recovered.Current.Credits==10450 && !recovered.Current.bInBay);
        assert(recovered.Current.Pack.Num()==1 && recovered.Current.Pack[0].Count==3);
        assert(disk()==Encode(recovered.Current) && !fs::exists(*path+std::string(".pending")));
        auto past=disk();
        recovered.Current.bInBay=true;
        assert(recovered.Write());
        std::ofstream(*path+std::string(".pending"))<<past<<"|"<<past;
    }
    {
        FProfileDisk stale;
        assert(!stale.Current.bInBay && stale.Current.Pack.IsEmpty());
        assert(stale.Current.Credits==10450);
        assert(!fs::exists(*path+std::string(".pending")));
    }
    puts("PASS settlement recovery after failed rename, restart and stale record");
    puts("PASS disk adapter: legacy cleanup, atomic replace failure, competing writer, crash, invalid save");
}
