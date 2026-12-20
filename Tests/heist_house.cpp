#include "HouseRules.h"
#include <cassert>
using namespace BahiaHeists;
int main(){
 HouseCycle h; h.HasSensor=true;
 h.Crime(1,10); h.Crime(2,20);
 assert(!h.NotifyPolice(24) && h.NotifyPolice(25) && !h.NotifyPolice(26));
 assert(!h.CanRefill(619,9000) && !h.CanRefill(620,7999) && h.CanRefill(620,8000));
 int picks=1;
 auto hold=[&](int player,double now,bool valid=true){return h.Locks[2].Hold(Furniture[2],player,now,valid,[&](int kind){assert(kind==100); return picks-->0;});};
 assert(!hold(1,0) && !hold(2,10) && !hold(1,10) && !hold(1,11,false));
 assert(!hold(2,15) && !hold(2,25) && hold(2,26) && hold(1,27) && picks==0);
 Reward r; int n=0; auto pay=[&](int a){n+=a;return true;};
 assert(!r.Pay(200,[](int){return false;}) && r.Pay(200,pay) && !r.Pay(200,pay) && n==200);
}
