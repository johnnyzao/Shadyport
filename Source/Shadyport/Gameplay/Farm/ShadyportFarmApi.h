#pragma once
#include <cstdint>
namespace ShadyportFarm {
using Time = std::int64_t;
inline constexpr int Cutting=150, Blueprint=151, Card=160, Attachment=169, End=178;
static_assert(End<=190 && Attachment+9==End);
struct Pot { int Harvests=0; Time Ready=0; bool Dry=false; };
struct Stock { int Cuttings=0, Bags=0, Plans[9]{}, Cards[9]{}, Parts[9]{}; };
struct State {
 Time Now=0, BagDue=0, PartDue=0;
 Pot Pots[12]{};
 int Leaves=0, Bags=0, Locker[9]{}, Queue[3]{}, Queued=0;
 unsigned Learned=0;
 int Upgrades[6]{};
 Stock Depot{}, Cargo{};
};
struct Report { int Leaves=0, Bags=0, Parts=0; bool LeavesFull=false, ShelfFull=false, LockerFull=false; };
enum class Action { Plant, Harvest, Clear, Process, Upgrade, Learn, Craft, CollectBag, CollectPart, Pack, Unpack };
struct Command { Action Op; int Index=0, Count=1; };
Report Advance(State&,Time);
bool Apply(State&,Command,int& Credits);
struct Receipt { char Id[37]{}; Stock Items{}; };
struct Wallet { virtual bool Read(int&)=0; virtual bool Debit(int Before,int After)=0; virtual ~Wallet()=default; };
struct Store {
 virtual bool Open(Time,Report&)=0;
 virtual const State& View() const=0;
 virtual bool Execute(Time,Command,Wallet&)=0;
 virtual bool Receive(const Receipt&)=0;
 virtual bool Depart(Receipt&)=0;
 virtual bool Resolve(const char* Id,bool Accepted)=0;
 virtual ~Store()=default;
};
bool Mount(int Model,int Part,unsigned char& Kit,int& Replaced);
bool Unmount(int Row,unsigned char& Kit,int& Removed);
}
