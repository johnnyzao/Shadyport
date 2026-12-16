#pragma once

// Centimetres in the chassis frame. Local +X is forward. No Unreal dependencies.
namespace ShadyportCatch
{
    struct V
    {
        double x,y,z;
        V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
        V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
        V operator*(double k) const { return {x*k,y*k,z*k}; }
    };
    inline double Abs(double a) { return a<0 ? -a : a; }
    struct Pose
    {
        V origin;
        double c,s; // cos and sin of yaw
        V Local(V p) const
        {
            const V d=p-origin;
            return {c*d.x+s*d.y,c*d.y-s*d.x,d.z};
        }
        V WorldVector(V d) const { return {c*d.x-s*d.y,s*d.x+c*d.y,d.z}; }
    };

    enum Kind { None, Receive, Metal, Lid, World };
    struct Event
    {
        double time=2;
        Kind kind=None;
        int id=-1;
        V normal={0,0,0};
        void Consider(Event e)
        {
            if (e.kind==None) return;
            // A solid contact wins an exact tie. Car ids are spawn slots, never team affinity.
            if (e.time<time || (e.time==time && (e.kind>kind || (kind==e.kind && e.id<id))))
                *this=e;
        }
    };

    // Slabs of the Minkowski sum. Ignore separating contacts on a face.
    inline Event Box(V a,V b,V low,V high,Kind kind,int id)
    {
        double enter=0, leave=1;
        V normal={0,0,0};
        bool touching=false;
        auto slab=[&](double p,double d,double lo,double hi,V axis)
        {
            if (Abs(d)<1.e-10) return p>=lo && p<=hi;
            const double nearT=((d>0 ? lo : hi)-p)/d;
            const double farT=((d>0 ? hi : lo)-p)/d;
            if (nearT>=enter)
            {
                enter=nearT;
                normal=axis*(d>0 ? -1 : 1);
                touching=true;
            }
            if (farT<leave) leave=farT;
            return enter<=leave;
        };
        const V d=b-a;
        if (!slab(a.x,d.x,low.x,high.x,{1,0,0}) || !slab(a.y,d.y,low.y,high.y,{0,1,0}) ||
            !slab(a.z,d.z,low.z,high.z,{0,0,1}) || !touching) return {};
        return {enter,kind,id,normal};
    }

    constexpr double Rim=48, Tolerance=3;
    constexpr V Bag={16,34,23};
    // Project the 32 x 68 cm footprint onto both local axes, including in turns.
    inline V Footprint(double c,double s)
    {
        return {Abs(c)*Bag.x+Abs(s)*Bag.y,Abs(s)*Bag.x+Abs(c)*Bag.y,Bag.z};
    }

    // One short chord in the moving frame. The drive hull is deliberately not queried.
    inline Event Sweep(V a,V b,V half,double lidCos,double lidSin,bool open,int id)
    {
        const V front={248,107,23};
        Event hit=Box(a,b,V{-223,-107,-59}-half,V{70,107,Rim}+half,Metal,id);
        if (hit.kind==Metal && hit.normal.z>0 && a.z>Rim+half.z)
        {
            const V p=a+(b-a)*hit.time;
            // Closed lid centre -149 - 26, half depth 26.5, width 128.
            if (Abs(p.x+175)+half.x<=26.5+Tolerance && Abs(p.y)+half.y<=64+Tolerance)
                hit.kind=open && lidSin>=.9 ? Receive : Lid;
        }
        hit.Consider(Box(a,b,V{-110,-90,Rim}-half,V{55,90,63}+half,Metal,id));
        hit.Consider(Box(a,b,V{70,-107,-59}-half,front+half,Metal,id));

        // Conservative envelope of the visible hinged panel, 53 x 128 x 4.5.
        const V centre={-149-26*lidCos,0,23+26*lidSin};
        const V extent=V{26.5*lidCos+2.25*lidSin,64,26.5*lidSin+2.25*lidCos}
            +V{half.x-Tolerance,half.y-Tolerance,half.z};
        hit.Consider(Box(a,b,centre-extent,centre+extent,Lid,id));
        return hit;
    }
}
