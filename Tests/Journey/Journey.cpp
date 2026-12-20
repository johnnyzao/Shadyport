#include "ShadyportProfile.h"
#include "ShadyportRoles.h"
#ifndef CONTRACT_ONLY
#include "Duty.h"
#include "Modes/Home/ShadyportStorage.h"
#include "ShadyportFpsRules.h"
#endif
#include "ShadyportShops.h"
#include "ShadyportTravel.h"
#include "ShadyportTradeRules.h"
#include "ShadyportEstaleiro.h"
#include <cstdio>
#include <fstream>
#include <map>

using namespace ShadyportFieldGrid;
using namespace ShadyportProfile;
using namespace ShadyportShops;
namespace T=ShadyportTrade;
using Item=FShadyportFieldItem;
using Items=TArray<Item>;
int failures=0;
void Check(bool passed,const char* function,int line,const char* expression)
{
    if(passed) return;
    ++failures;
    std::printf("FAIL %s:%d %s\n",function,line,expression);
}
#define CHECK(test) Check(bool(test),__func__,__LINE__,#test)

Item Make(int id,int kind,int cell,int count=1)
{
    Item item;
    item.Id=id;
    item.Kind=uint8(kind);
    item.Cell=uint8(cell);
    item.Count=count;
    item.Rarity=Describe(item.Kind).Rarity;
    return item;
}

void Profile()
{
    auto entry=Fresh();
    CHECK(entry.Credits==10000 && !entry.bHouse && !entry.bArrivalSeen && !entry.bInBay);
    CHECK(!entry.Reputation && !entry.DutySeconds);
    CHECK(entry.Pack.IsEmpty() && entry.Pouch.IsEmpty() && entry.Stash.IsEmpty());
    CHECK(entry.Equipment.Num()==1 && entry.Equipment[0].Kind==PouchBase+1 &&
          entry.Equipment[0].Cell==PouchMount && entry.Equipment[0].Id>0);
    entry.bInBay=entry.bHouse=entry.bArrivalSeen=true;
#ifndef CONTRACT_ONLY
    entry.bBica=true;
#endif
#ifdef JOURNEY_TABLE_CASH
    entry.TableCash=2659;
#endif
    entry.Stash.Add(Make(2,T::Pills,0));
    entry.Pack.Add(Make(3,T::Conserva,0));
    auto now=entry;
    // The visit snapshot cannot clear private house state or replay the arrival.
    now.Stash.Reset();
    now.bHouse=now.bArrivalSeen=false;
#ifndef CONTRACT_ONLY
    now.bBica=false;
#endif
#ifdef JOURNEY_TABLE_CASH
    now.TableCash=0;
#endif
    now.Credits=10741;
    now.Reputation=-5;
    now.DutySeconds=1799;
    now.Pouch.Add(Make(4,T::Cocaine,0,10));
    now.Pack={Make(5,T::Plate,0,3),Make(6,Cash,1,123),Make(7,Silk,2),Make(8,AmmoBase,3,33),
              Make(9,UtilityBase,4),Make(10,T::Syringe,5)};
    now.Pack[0].bPersonal=true;
    now.Equipment.Add(Make(11,WeaponBase,0));
    now.Equipment.Add(Make(12,T::Barra,2));
    for(auto end:{EEnd::Death,EEnd::Quit,EEnd::Arrest,EEnd::Dock,EEnd::Failure})
    {
        const auto result=Settle(entry,now,end);
        const auto& expected=end==EEnd::Failure ? entry : now;
        CHECK(!result.bInBay && result.bHouse && result.bArrivalSeen);
#ifndef CONTRACT_ONLY
        CHECK(result.bBica);
#endif
#ifdef JOURNEY_TABLE_CASH
        CHECK(result.TableCash==entry.TableCash);
#endif
        CHECK(result.Stash==entry.Stash && result.Pouch==expected.Pouch);
        CHECK(result.Credits==expected.Credits && result.Reputation==expected.Reputation &&
              result.DutySeconds==expected.DutySeconds);
        if(end==EEnd::Failure) CHECK(result.Pack==entry.Pack && result.Equipment==entry.Equipment);
        if(end==EEnd::Death || end==EEnd::Quit)
            CHECK(result.Pack.IsEmpty() && result.Equipment==entry.Equipment);
        if(end==EEnd::Arrest)
        {
            CHECK(result.Pack.Num()==1 && Units(result.Pack,T::Plate)==3);
            CHECK(result.Equipment.Num()==2 && Units(result.Equipment,T::Barra)==1 &&
                  Units(result.Equipment,PouchBase+1)==1);
        }
    }
    now.Equipment[2]=Make(12,T::Ribeira,2);
    CHECK(Units(Settle(entry,now,EEnd::Arrest).Equipment,T::Ribeira)==0);
    now.Pack={Make(13,T::RepairKit,0),Make(14,AmmoBase,2,50)};
    auto dock=Settle(entry,now,EEnd::Dock);
    CHECK(dock.Pack==now.Pack && dock.Equipment==now.Equipment);
    now.Pack.Add(Make(15,Cash,4,753));
    now.Pack.Add(Make(16,Watch,5));
    CHECK(Settle(entry,now,EEnd::Dock).Pack==dock.Pack);
    now.Equipment.Add(Make(17,T::Calafate,4));
    now.Pack={Make(18,T::MedicKit,6,2),Make(19,T::Plate,8),Make(20,T::Pills,9)};
    auto pockets=Settle(entry,now,EEnd::Arrest);
    CHECK(pockets.Pack.Num()==1 && Units(pockets.Pack,T::MedicKit)==2 && pockets.Pack[0].Cell==0);
    CHECK(!Units(pockets.Equipment,T::Calafate));
    now.Equipment.back()=Make(17,T::Giro,4);
    CHECK(Settle(entry,now,EEnd::Arrest).Pack==now.Pack);
    CHECK(Units(Settle(entry,now,EEnd::Arrest).Equipment,T::Giro)==1);
}

void Shops()
{
    using enum EShop;
    constexpr int normal[]={0,1200,5000,9000,15000,40000,4000,7500,10000,15000,40000,
                            2700,12000,750,50,0,125,350,180,180,25000,150};
    constexpr uint8 grades[]={0,1,1,2,3,5,1,1,2,3,5,2,5,2,1,0,1,2,3,1,5,1};
    static_assert(std::size(normal)==T::Count && std::size(grades)==T::Count);
    const std::map<FString,std::vector<int>> weapons={
        {"PX9-S",{1500,3000,6000,12000,24000}},{"Desert Hawk",{2000,4000,8000,16000,32000}},
        {"MX7",{3500,7000,14000,28000,56000}},{"VX-9",{3500,7000,14000,28000,56000}},
        {"R-880",{4000,8000,16000,32000,64000}},{"GR-12",{4000,8000,16000,32000,64000}},
        {"MK4-A",{0,0,18000,36000,72000}},{"KA-47",{0,0,18000,36000,72000}},
        {"AWX",{0,0,0,50000,100000}}};
    for(auto shop:{Legal,BlackMarket})
    {
        auto offers=Catalogue(shop);
        int expected=0;
        auto check=[&](uint8 kind,uint8 rarity,int cost){
            int found=0;
            CHECK(Price(shop,kind,rarity)==cost);
            for(auto offer:offers) if(offer.Kind==kind && offer.Rarity==rarity)
            {
                ++found;
                CHECK(offer.Price==cost && offer.Units==(IsAmmo(kind)?StackLimit(kind):1));
            }
            CHECK(found==int(cost>0));
            expected+=int(cost>0);
        };
        bool legal=shop==Legal;
        for(int i=0;i<Estaleiro::Count;++i)
        {
            auto& costs=weapons.at(Estaleiro::Designs[i].Name);
            for(uint8 r=Uncommon;r<=Legendary;++r)
            {
                CHECK(AllowsRarity(i,r)==(costs[r-Uncommon]>0));
                check(uint8(WeaponBase+i),r,legal==(r<=Rare)?costs[r-Uncommon]:0);
            }
        }
        for(uint8 k=T::Bica;k<T::Count;++k)
        {
            uint8 r=grades[k];
            int price=normal[k];
            CHECK(Describe(k).Rarity==r && T::Price[k]==price);
            if(T::Wear(k)) price=legal==(r<=Rare)?price:0;
            else if(k==T::Plate || k==T::MedicKit || k==T::RepairKit || k==T::Pills)
                price=legal?price:price*70/100;
            else if(legal==(k==T::Cocaine || k==T::Syringe || k==T::Norteiro)) price=0;
            check(k,r,price);
        }
        for(uint8 k=AmmoBase;k<AmmoBase+AmmoCount;++k) check(k,Uncommon,legal?200:0);
        for(uint8 k=UtilityBase;k<AmmoBase;++k)
            if(IsUtility(k)) check(k,Describe(k).Rarity,legal?0:1500);
        for(uint8 k=PouchBase;IsPouch(k);++k) check(k,Describe(k).Rarity,!legal && k==PouchBase+2?25000:0);
        CHECK(offers.Num()==expected);
        for(const auto& offer:offers)
        {
            auto buyer=Fresh();
            buyer.bHouse=!legal;
            buyer.Credits=offer.Price;
            CHECK(Buy(buyer,shop,offer)==EResult::Ok && buyer.Credits==0);
            CHECK(buyer.Pack.Num()==1 && buyer.Pack[0].Kind==offer.Kind &&
                  buyer.Pack[0].Count==offer.Units && buyer.Pack[0].Rarity==offer.Rarity &&
                  buyer.Pack[0].Id!=buyer.Equipment[0].Id);
#ifndef CONTRACT_ONLY
            FShadyportProfile reopened;
            const auto purchase=Encode(buyer);
            CHECK(Decode(purchase,reopened) && Encode(reopened)==purchase);
#endif
        }
    }
    CHECK(Price(Legal,T::MedicKit,Rare)==350 && Price(BlackMarket,T::MedicKit,Rare)==245);
    CHECK(Worth(Make(1,Cash,0,1234))==1234 && Worth(Make(2,Silk,0))==450 && Worth(Make(3,Watch,0))==950);
    CHECK(Worth(Make(4,T::MedicKit,0,2))==700 && Worth(Make(5,AmmoBase,0,60))==200);
    auto p=Fresh();
    FOffer kit{T::MedicKit,Rare,1,350};
    p.Credits=349;
    CHECK(Buy(p,Legal,kit)==EResult::NoCredits && p.Credits==349 && p.Pack.IsEmpty());
    p.Credits=350;
    for(int i=0;i<Capacity;++i) p.Pack.Add(Make(i+2,T::Conserva,i));
    auto full=p.Pack;
    CHECK(Buy(p,Legal,kit)==EResult::NoSpace && p.Credits==350 && p.Pack==full);
    p.Pack.Reset();
    CHECK(Buy(p,Legal,kit)==EResult::Ok && !p.Credits && Units(p.Pack,T::MedicKit)==1);
    p=Fresh();
    p.Credits=25000;
    FOffer gold{PouchBase+2,Legendary,1,25000};
    CHECK(Buy(p,BlackMarket,gold)==EResult::NotSold);
    CHECK(Buy(p,Legal,kit,true)==EResult::NotSold);
    p.bHouse=true;
    for(auto invalid:{FOffer{T::MedicKit,Rare,1,1},FOffer{T::MedicKit,Rare,2,350},FOffer{T::MedicKit,Epic,1,350}})
        CHECK(Buy(p,Legal,invalid)==EResult::NotSold);
    p.bInBay=true;
    CHECK(Buy(p,Legal,kit)==EResult::NotSold);
    p.bInBay=false;
    CHECK(p.Credits==25000 && p.Pack.IsEmpty() && p.Stash.IsEmpty());
    CHECK(Buy(p,BlackMarket,gold,true)==EResult::Ok && p.Credits==0 && Units(p.Stash,PouchBase+2)==1);
    p=Fresh();
    for(uint8 k=AmmoBase;k<AmmoBase+AmmoCount;++k)
    {
        p.Pack.Reset();
        int before=p.Credits;
        CHECK(Buy(p,Legal,{k,Uncommon,StackLimit(k),200})==EResult::Ok);
        CHECK(Units(p.Pack,k)==StackLimit(k) && p.Credits==before-200);
        CHECK(TakeUnits(p.Pack,k,7)==7 && Units(p.Pack,k)==StackLimit(k)-7);
        CHECK(TakeUnits(p.Pack,k,500)==StackLimit(k)-7 && p.Pack.IsEmpty());
    }
}

void Roles()
{
    using namespace ShadyportRoles;
#ifdef ORIGINAL_POLICE
    constexpr int salary=5000;
    for(int n=1;n<=24;++n) CHECK(PoliceSlots(n)==n);
    CHECK(ArrestReward(0)==450 && ArrestReward(950)==450);
#else
    constexpr int salary=10000;
    for(int n=1;n<=24;++n) CHECK(PoliceSlots(n)==std::max(1,n/4));
    CHECK(ArrestReward(0)==0 && ArrestReward(4)==0 && ArrestReward(5)==1 && ArrestReward(950)==190);
    CHECK(ArrestReward(2000000000)==400000000);
#endif
    CHECK(MaskSeconds==2 && HarmPenalty==5 && KillPenalty==25 && HarmCooldown==60);
    CHECK(SalaryPay==salary && SalarySeconds==1800 && IdleSeconds==300);
    CHECK(ShadyportTravel::HousePrice==100000);
#ifndef CONTRACT_ONLY
    CHECK(ReputationLoss(false,59.999)==0 && ReputationLoss(false,60)==5 && ReputationLoss(true,0)==25);
    using ShadyportCity::AdvanceDuty;
    double idle=0, fraction=0;
    int duty=0;
    CHECK(AdvanceDuty(1799.5,true,idle,fraction,duty)==0 && duty==1799);
    CHECK(AdvanceDuty(.5,true,idle,fraction,duty)==salary && duty==0);
    CHECK(AdvanceDuty(0,true,idle,fraction,duty)==0);
    CHECK(AdvanceDuty(3600,true,idle,fraction,duty)==2*salary && duty==0);
    CHECK(AdvanceDuty(400,false,idle,fraction,duty)==0 && duty==300);
    CHECK(AdvanceDuty(1800,false,idle,fraction,duty)==0 && duty==300);
    CHECK(AdvanceDuty(1500,true,idle,fraction,duty)==salary && duty==0);
#endif
}

void Pouches()
{
    for(uint8 k=0;k<PouchBase+PouchCount;++k)
    {
        bool basic=k==T::Pills || k==T::Plate || k==T::Fonte || k==T::Conserva || IsAmmo(k);
        bool blue=k==T::MedicKit || k==T::RepairKit;
        CHECK(FitsPouch(k)==(basic || blue || k==T::Cocaine || k==T::Syringe));
        if(basic || blue) CHECK(Describe(k).Rarity==(basic?Uncommon:Rare));
    }
    for(int grade=0;grade<3;++grade)
    {
        int spaces=PouchSpaces(uint8(PouchBase+grade));
        CHECK(spaces==2+2*grade);
        Items bag={Make(1,T::Pills,0),Make(2,AmmoBase,1,60)};
        CHECK(CanPouch(bag,spaces,Make(3,T::Plate,2),2)==(spaces>2));
        CHECK(CanPouch(bag,spaces,Make(3,T::Pills,0),0));
        CHECK(!CanPouch(bag,spaces,Make(3,AmmoBase,1),1));
        for(auto kind:{T::MedicKit,T::RepairKit,T::Syringe})
        {
            CHECK(Describe(kind).Width*Describe(kind).Height==2);
            Items full;
            for(int i=0;i<spaces;i+=2)
            {
                auto item=Make(3+i,kind,i,StackLimit(kind));
                CHECK(CanPouch(full,spaces,item,i+1));
                full.Add(item);
                CHECK(!CanPouch(full,spaces,Make(50,T::Plate,i+1),i+1));
            }
            CHECK(FitsPouchLimits(full,spaces));
            CHECK(!FitsPouchLimits(full,spaces-2));
        }
    }
#ifndef CONTRACT_ONLY
    Items split={Make(1,T::Pills,0),Make(2,T::Plate,2)};
    CHECK(PlaceInPouch(split,4,Make(3,T::Syringe,0),INDEX_NONE));
    CHECK(split[2].Cell==0 && split[0].Cell==2 && split[1].Cell==3);
    CHECK(!CanPouch({},6,Make(1,T::Cocaine,0,11),0));
    CHECK(!CanPouch({},6,Make(1,T::Pills,0,0),0));
#endif
}

#ifndef CONTRACT_ONLY
// Isolate the persistence boundary. The decision, charge and rollback run in ShadyportTravel.cpp.
static bool writable=true;
FShadyportProfile& ShadyportProfile::Local()
{
    static auto local=Fresh();
    return local;
}
bool ShadyportProfile::Save(){return writable;}

void Travel()
{
    using namespace ShadyportTravel;
    auto& p=Local();
    p=Fresh();
    FString reason;
    CHECK(Start()==EPlace::Lobby && Allowed(EPlace::Lobby) && Allowed(EPlace::Bay));
    CHECK(!Allowed(EPlace::House,&reason) && !reason.empty());
    p.Credits=HousePrice-1;
    CHECK(!BuyHouse() && !p.bHouse && p.Credits==HousePrice-1);
    p.Credits=HousePrice;
    p.bInBay=true;
    CHECK(!BuyHouse() && !p.bHouse && p.Credits==HousePrice);
    p.bInBay=false;
    writable=false;
    CHECK(!BuyHouse() && !p.bHouse && p.Credits==HousePrice);
    writable=true;
    CHECK(BuyHouse() && p.bHouse && !p.Credits && Start()==EPlace::House);
    CHECK(Allowed(EPlace::House,&reason) && reason.empty());
    p.Credits=HousePrice;
    CHECK(!BuyHouse() && p.Credits==HousePrice);
}

void Codec()
{
    auto p=Fresh();
    p.Credits=7341;
    p.Reputation=-30;
    p.DutySeconds=1799;
    p.bHouse=p.bInBay=p.bBica=p.bArrivalSeen=true;
    p.Pack.Add(Make(2,AmmoBase,7,33));
    p.Equipment.Add(Make(3,WeaponBase+4,0));
    p.Equipment.back().Loaded=17;
    p.Equipment.Add(Make(4,T::Turno,2));
    p.Equipment.back().StoredArmor=42;
    p.Pouch.Add(Make(5,T::Cocaine,3,10));
    p.Stash.Add(Make(6,T::Pills,59,5));
    p.Shortcuts={3,0};
    FShadyportProfile decoded;
    const auto data=Encode(p);
    CHECK(Decode(data,decoded) && Encode(decoded)==data);
    auto reject=[&](const FString& bad){
        decoded=p;
        CHECK(!Decode(bad,decoded) && Encode(decoded)==data);
    };
    for(auto invalid:{"","1200,1,0,0","1,-1","1,2147483648","1,0,0,0,0,0,0,999","1,10000,0,0,0,0,0,0,1,1,86,3"})
        reject(invalid);
    auto bad=data;
    bad[0]='2';
    reject(bad);
    bad=data;
    bad.AppendChar(',');
    reject(bad);
    auto corrupt=p;
    corrupt.Pack[0].Id=1;
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.Pouch.Add(Make(7,T::Plate,3));
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.Pouch[0]=Make(5,Cash,0,1234);
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.Pouch[0]=Make(5,T::Syringe,0);
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.bHouse=false;
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.Stash[0]=Make(6,T::Barra,24);
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.Equipment[1].Loaded=31;
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.Shortcuts[0]=999;
    reject(Encode(corrupt));
    corrupt=p;
    corrupt.Equipment[1].Rarity=0;
    CHECK(Decode(Encode(corrupt),decoded) && decoded.Equipment[1].Rarity==Epic);
}

void Storage()
{
    using namespace ShadyportStorage;
    int frequencies[6]={};
    for(int roll=0;roll<10000;++roll)
    {
        int grade=LootRarity(roll);
        CHECK(grade>=1 && grade<=5);
        if(grade>=1 && grade<=5) ++frequencies[grade];
    }
    CHECK(frequencies[1]==7500 && frequencies[2]==1900 && frequencies[3]==550 &&
          frequencies[4]==45 && frequencies[5]==5);
    auto p=Fresh();
    p.Pack.Add(Make(2,T::MedicKit,0));
    p.Shortcuts={0,0,2};
    CHECK(!Transfer(p,2,true));
    p.bHouse=true;
    for(int i=0;i<29;++i) p.Stash.Add(Make(3+i,T::Conserva,i));
    CHECK(Transfer(p,2,true) && p.Stash.back().Cell==30 && p.Shortcuts[2]==0);
    CHECK(!Transfer(p,2,true) && Transfer(p,2,false) && !Transfer(p,2,false));
    for(int i=29;i<60;++i) p.Stash.Add(Make(3+i,T::Conserva,i));
    auto full=p.Stash;
    CHECK(!Transfer(p,2,true) && p.Stash==full && Units(p.Pack,T::MedicKit)==1);
    CHECK(Buy(p,EShop::BlackMarket,{T::MedicKit,Rare,1,245},true)==EResult::NoSpace);
    CHECK(p.Credits==10000 && p.Stash==full);
    for(int i=0;i<Estaleiro::Count;++i)
    {
        const std::map<FString,int> calibres={{"PX9-S",PistolAmmo},{"Desert Hawk",PistolAmmo},
            {"MX7",SMGAmmo},{"VX-9",SMGAmmo},{"KA-47",RifleAmmo},{"MK4-A",RifleAmmo},
            {"R-880",ShotgunShells},{"GR-12",ShotgunShells},{"AWX",SniperAmmo}};
        CHECK(AmmoOf(i)==AmmoBase+calibres.at(Estaleiro::Designs[i].Name));
        int size=ShadyportFps::Magazine(i);
        CHECK(ShadyportFps::ReloadAmount(size,size,9)==0);
        CHECK(ShadyportFps::ReloadAmount(size-1,size,9)==1);
        CHECK(ShadyportFps::ReloadAmount(0,size,0)==0);
        CHECK(ShadyportFps::ReloadAmount(0,size,size+1)==size);
        CHECK(ShadyportFps::ReloadAmount(0,size,1)==1);
    }
}
#endif

int main(int argc,char** argv)
{
    auto test=[](const char* name,void (*run)()){
        int before=failures;
        run();
        std::printf("%s %s\n",before==failures?"PASS":"FAIL",name);
    };
    test("Profile and Settle",Profile);
    test("Shops and purchases",Shops);
    test("Roles and pay",Roles);
    test("Pouches",Pouches);
#ifndef CONTRACT_ONLY
    test("Travel permissions and house purchase",Travel);
    test("Profile codec",Codec);
    test("Storage, ammunition and loot",Storage);
    for(int i=1;i<argc;++i)
    {
        std::ifstream file(argv[i]);
        FString data;
        file>>data;
        FShadyportProfile p;
        CHECK(!data.empty() && Decode(data,p) && Encode(p)==data);
    }
    std::printf("Network profiles checked: %d\n",argc-1);
#endif
    std::printf("Journey rules: %d failures\n",failures);
    return failures!=0;
}
