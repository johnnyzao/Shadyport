#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportMotorGears.h"
extern "C" int __cdecl puts(const char*);
int main()
{
    for(int m=7;m<19;m++) for(int fps=30;fps<=120;fps*=2)
    {
        FShadyportMotorGears box;
        const auto p=box.Profile(m);
        const float dt=1.f/fps;
        int up=0,down=0;
        float maxCut=0;
        for(int i=0;i<fps*18;i++)
        {
            const float v=i/(18.f*fps);
            int before=box.Gear;
            box.Update(m,v,1,false,dt);
            if(before && before!=box.Gear){
                if(box.Gear!=before+1) return 1;
                up++;
            }
            if(box.Cut>maxCut)maxCut=box.Cut;
        }
        if(up!=p.Count-1 || maxCut<.72f)return 2;
        for(int i=0;i<fps*12;i++){
            int before=box.Gear;
            box.Update(m,1-i/(12.f*fps),0,false,dt);
            if(before!=box.Gear)down++;
        }
        if(down!=up || box.Gear!=1)return 3;
        for(int i=0;i<fps*5;i++){
            box.Update(m,.8f,1,true,dt);
            if(box.Gear!=1 || box.Cut!=0)return 4;
        }
        for(int j=0;j<p.Count-1;j++){
            box={};
            for(int i=0;i<fps*5;i++){
                box.Update(m,p.Limits[j]+(i%2?.003f:-.003f),1,false,dt);
                if(i && box.Gear!=j+2)return 5;
            }
        }
    }
    puts("PASS 12 vehicles x 30/60/120 fps: up, down, reverse, hysteresis, torque dip");
}
